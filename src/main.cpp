#include "raylib.h"
#include "GameTypes.h"
#include "AudioSystem.h"
#include "LevelData.h"
#include "GameRenderer.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <string>

static void addEnergy(Player& player, int amount) {
    if (amount <= 0) return;
    player.energy = std::min(player.maxEnergy, player.energy + amount);
}

static int addPickupCoins(Player& player) {
    int amount = 1 + player.tierCoinBonus;
    player.coins += amount;
    return amount;
}

// ============================================================================
// [MATERI: Fungsi]
// Memunculkan efek partikel di posisi layar tertentu saat mengambil item
// atau terkena resistor.
// ============================================================================
static void spawnParticles(Particle particles[], int maxCount, float x, float y, Color color, int count) {
    int spawned = 0;
    for (int i = 0; i < maxCount && spawned < count; i++) {
        if (!particles[i].active) {
            particles[i].active = true;
            particles[i].x = x;
            particles[i].y = y;
            particles[i].vx = static_cast<float>((rand() % 160) - 80);
            particles[i].vy = static_cast<float>((rand() % 160) - 80);
            particles[i].maxLife = 0.45f + static_cast<float>(rand() % 25) / 100.0f;
            particles[i].life = particles[i].maxLife;
            particles[i].size = 4.0f + static_cast<float>(rand() % 4);
            particles[i].color = color;
            spawned++;
        }
    }
}

static void updateParticles(Particle particles[], int maxCount, float dt) {
    for (int i = 0; i < maxCount; i++) {
        if (!particles[i].active) continue;
        particles[i].x += particles[i].vx * dt;
        particles[i].y += particles[i].vy * dt;
        particles[i].life -= dt;
        if (particles[i].life <= 0.0f) {
            particles[i].active = false;
        }
    }
}

// [MATERI: Fungsi] Reset timer+akumulator idle drain tanpa mematikan idleActiveStarted
static void resetIdleRuntime(Player& player) {
    player.idleTimer = 0.0f;
    player.idleDrainAcc = 0.0f;
    player.isIdleDraining = false;
    player.idleFloatTimer = 0.0f;
}

// Satu sesi/retry chain hanya boleh menempati 1 slot Top 5 (simpan skor terbaik)
static int sessionHighScore = -1;
static void insertSessionHighScore(int score) {
    if (score <= sessionHighScore) return;
    if (sessionHighScore >= 0) {
        for (int i = 0; i < JUMLAH_HIGHSCORE; i++) {
            if (highScores[i] == sessionHighScore) {
                for (int j = i; j < JUMLAH_HIGHSCORE - 1; j++) highScores[j] = highScores[j + 1];
                highScores[JUMLAH_HIGHSCORE - 1] = 0;
                break;
            }
        }
    }
    sortAndInsertHighScore(score);
    bool inserted = false;
    for (int i = 0; i < JUMLAH_HIGHSCORE; i++) {
        if (highScores[i] == score) { inserted = true; break; }
    }
    sessionHighScore = inserted ? score : -1;
    saveHighScores();
}

// [MATERI: Fungsi] Cek energi habis (dipakai blok gerak & idle drain)
static bool checkEnergyDepleted(Player& player, AudioSystem& audio, Particle particles[], GameState& state,
                                bool allowHighScore, const char* reason, int levelIndex, bool inRandomMode) {
    if (player.energy > 0) return false;
    player.energy = 0;
    player.gameOverReason = reason;
    player.gameOverLevel = levelIndex + 1;
    player.gameOverRandom = inRandomMode;
    playSfxHit(audio);
    float px = static_cast<float>(MAP_OFFSET_X + player.gridX * TILE_SIZE + TILE_SIZE / 2);
    float py = static_cast<float>(MAP_OFFSET_Y + player.gridY * TILE_SIZE + TILE_SIZE / 2);
    spawnParticles(particles, MAX_PARTICLES, px, py, RED, 16);
    if (allowHighScore) {
        insertSessionHighScore(player.score);
        player.gameOverRank = 1;
        for (int i = 0; i < JUMLAH_HIGHSCORE; i++) {
            if (highScores[i] > player.score) player.gameOverRank++;
        }
    } else {
        player.gameOverRank = JUMLAH_HIGHSCORE + 1;
    }
    savePlayerData(player);
    state = GameState::GAME_OVER;
    return true;
}

// ============================================================================
// [MATERI: Fungsi]
// Menyiapkan posisi awal dan status pemain setiap kali level dimulai.
// ============================================================================
static void initPlayerForLevel(Player& player, const GameConfig& cfg, int startX, int startY, bool resetAll) {
    (void)cfg;
    player.gridX = startX;
    player.gridY = startY;
    player.visualX = static_cast<float>(startX);
    player.visualY = static_cast<float>(startY);
    player.gateUnlocked = false;
    player.hitFlashTimer = 0.0f;
    player.godMode = false;
    player.godModeTimer = 0.0f;
    player.magnetTimer = 0.0f;
    // [MATERI: Inisialisasi] Reset penuh state idle drain saat mulai/retry level
    player.idleTimer = 0.0f;
    player.idleDrainAcc = 0.0f;
    player.isIdleDraining = false;
    player.idleActiveStarted = false;
    player.everDrainedThisLevel = false;
    player.idleFloatTimer = 0.0f;
    player.prevR = startY;
    player.prevC = startX;

    if (resetAll) {
        player.score = 0;
        player.steps = 0;
        player.motorStepCounter = 0;
        player.hasOneHitShield = false;
        player.totalPlayTime = 0.0;
    }
    player.skinName = skinNames[player.activeSkinIndex];
}

// ============================================================================
// [MATERI: Fungsi] & [MATERI: Operator dan Identifier]
// Memperbarui fisika gerak halus (interpolasi posisi), gravitasi lompatan,
// serta timer power-up menggunakan operator aritmatika dan penugasan (+=, -=).
// ============================================================================
static void updatePlayerPhysics(Player& player, const GameConfig& cfg, float dt) {
    (void)cfg;
    player.animTimer += dt;
    player.totalPlayTime += static_cast<double>(dt);

    // Interpolasi posisi visual menuju posisi grid
    float lerpSpeed = std::min(1.0f, 14.0f * dt);
    player.visualX += (static_cast<float>(player.gridX) - player.visualX) * lerpSpeed;
    player.visualY += (static_cast<float>(player.gridY) - player.visualY) * lerpSpeed;

    if (player.idleFloatTimer > 0.0f) {
        player.idleFloatTimer -= dt;
        if (player.idleFloatTimer < 0.0f) player.idleFloatTimer = 0.0f;
    }

    if (player.hitFlashTimer > 0.0f) {
        player.hitFlashTimer -= dt;
    }

    if (player.godMode) {
        player.godModeTimer -= dt;
        if (player.godModeTimer <= 0.0f) {
            player.godMode = false;
            player.godModeTimer = 0.0f;
        }
    }
    if (player.magnetTimer > 0.0f) {
        player.magnetTimer -= dt;
        if (player.magnetTimer < 0.0f) player.magnetTimer = 0.0f;
    }
}

int main() {
    srand(static_cast<unsigned int>(time(nullptr)));

    // ========================================================================
    // [MATERI: Tipe Data (Primitif & Bentukan)]
    // Inisialisasi konfigurasi game menggunakan struct GameConfig.
    // ========================================================================
    GameConfig config = {
        0.13f,  // moveCooldown
        120,    // startEnergy (mV)
        35,     // capacitorGain
        8       // resistorDamage
    };

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);  // izinkan resize
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Maze-Volt");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    AudioSystem audio;
    initAudioSystem(audio);

    RendererAssets assets;
    initRendererAssets(assets);

    computeChapterStats();
    loadHighScores();
    GameState storeReturnState = GameState::MENU;

    Player player = {};
    loadPlayerData(player);
    player.skinName = skinNames[player.activeSkinIndex];
    // ← TAMBAH: virtual canvas untuk scaling
    RenderTexture2D virtualCanvas = LoadRenderTexture(SCREEN_WIDTH, SCREEN_HEIGHT);

    Particle particles[MAX_PARTICLES] = {};
    GameState state = GameState::MENU;

    int currentLevel = 0;
    bool isRandomMode = false;
    bool& randomModeIdleDrain = player.randomModeIdleDrain;
    auto isIdleDrainEnabled = [&]() { return !isRandomMode || randomModeIdleDrain; };
    float moveDelayTimer = 0.0f;
    float moveRepeatTimer = 0.0f;
    float storyTypeTimer = 0.0f;
    int storyVisibleChars = 0;
    std::string statusMessage = "";
    float statusTimer = 0.0f;
    std::string lastStatusMessage = "";
    std::string storeSearchQuery = "";
    bool isSearchFocused = false;
    bool storeJustOpened = false;
    int menuSelection = 0;
    bool showRandomModePopup = false;
    int popupFocusIdx = randomModeIdleDrain ? 1 : 0;
    StoreSortMode storeSortMode = StoreSortMode::DEFAULT;

    bool exitGame = false; // Tambahan: variabel untuk keluar game dengan aman

    while (!WindowShouldClose() && !exitGame) {
        float dt = GetFrameTime();
        float timeSec = static_cast<float>(GetTime());
        updateAudioSystem(audio);
        updateParticles(particles, MAX_PARTICLES, dt);

        int activeChapter = isRandomMode ? 1 : getChapterForLevel(currentLevel);
        ThemePalette theme = getThemeForChapter(activeChapter);

        bool escHandled = false;
        // ====================================================================
        // HITUNG SCALE & SINKRONISASI MOUSE (Harus di atas sebelum render)
        // ====================================================================
        float winW = (float)GetScreenWidth();
        float winH = (float)GetScreenHeight();
        if (winW < 1.0f) winW = 1.0f;
        if (winH < 1.0f) winH = 1.0f;
        float scaleX = winW / SCREEN_WIDTH;
        float scaleY = winH / SCREEN_HEIGHT;
        float scale = (scaleX < scaleY) ? scaleX : scaleY;
        if (scale <= 0.0f) scale = 1.0f;
        float offsetX = (winW - SCREEN_WIDTH * scale) / 2.0f;
        float offsetY = (winH - SCREEN_HEIGHT * scale) / 2.0f;

        // KUNCI PERBAIKAN: Sinkronisasi Mouse agar klik akurat
        SetMouseScale(1.0f / scale, 1.0f / scale);
        SetMouseOffset(-(int)offsetX, -(int)offsetY);

        if (IsKeyPressed(KEY_F11)) {
                    ToggleFullscreen();
                }

        // ====================================================================
        // LOGIKA UPDATE BERDASARKAN GAMESTATE
        // ====================================================================
        if (state == GameState::STORY_INTRO || state == GameState::CHAPTER_TRANSITION) {
            StoryChapter ch = getStoryChapter(activeChapter);
            storyTypeTimer += dt * 45.0f;
            storyVisibleChars = static_cast<int>(storyTypeTimer);
            if (storyVisibleChars > static_cast<int>(ch.dialogText.size())) {
                storyVisibleChars = static_cast<int>(ch.dialogText.size());
            }
        } else if (state == GameState::PLAYING) {
            updatePlayerPhysics(player, config, dt);

            // Pause dengan tombol P atau Escape
            if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
                playSfxMenu(audio);
                state = GameState::PAUSED;
                escHandled = true;
            }

            // [MATERI: Ekonomi Game (Consumable Buffs)]
            // Aktivasi item consumable saat bermain dengan tombol 1, 2, 3
            if (IsKeyPressed(KEY_ONE) && player.stockBattery > 0) {
                if (player.energy >= player.maxEnergy) {
                    statusMessage = "Energi sudah penuh! Baterai tidak dipakai.";
                    playSfxHit(audio);
                } else {
                    player.stockBattery--;
                    addEnergy(player, 35);
                    resetIdleRuntime(player);
                    savePlayerData(player);
                    playSfxCoin(audio);
                    statusMessage = "Battery Recharge dipakai! +35 mV!";
                }
            }
            if (IsKeyPressed(KEY_TWO) && player.stockShield > 0 && !player.hasOneHitShield) {
                player.stockShield--;
                player.hasOneHitShield = true;
                savePlayerData(player);
                playSfxLevelUp(audio);
                statusMessage = "Overclock Shield aktif (Kebal 1x tabrakan)!";
            }
            if (IsKeyPressed(KEY_THREE) && player.stockMagnet > 0) {
                if (player.magnetTimer > 0.0f) {
                    statusMessage = "Volt Magnet masih aktif! Stok tidak dipakai.";
                    playSfxHit(audio);
                } else {
                    player.stockMagnet--;
                    player.magnetTimer = 8.0f;
                    savePlayerData(player);
                    playSfxLevelUp(audio);
                    statusMessage = "Volt Magnet aktif 8 detik!";
                }
            }

            // Efek Volt Magnet: tarik koin otomatis dalam radius 3 tile
            if (player.magnetTimer > 0.0f) {
                for (int r = player.gridY - 3; r <= player.gridY + 3; r++) {
                    for (int c = player.gridX - 3; c <= player.gridX + 3; c++) {
                        if (r >= 0 && r < BARIS && c >= 0 && c < KOLOM && petaAktif[r][c] == '$') {
                            petaAktif[r][c] = ' ';
                            addPickupCoins(player);
                            player.score += 50;
                            playSfxCoin(audio);
                            float mx = static_cast<float>(MAP_OFFSET_X + c * TILE_SIZE + TILE_SIZE / 2);
                            float my = static_cast<float>(MAP_OFFSET_Y + r * TILE_SIZE + TILE_SIZE / 2);
                            spawnParticles(particles, MAX_PARTICLES, mx, my, GOLD, 10);
                        }
                    }
                }
            }

            LevelConfig lvlCfg = getLevelConfig(currentLevel);

            // ================================================================
            // [MATERI: Operator dan Identifier]
            // Sistem Delayed Auto Shift (DAS): Tap = tepat 1 blok, Hold = jalan mulus.
            // ================================================================
            int dx = 0, dy = 0;
            bool upPressed    = IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP);
            bool downPressed  = IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN);
            bool leftPressed  = IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT);
            bool rightPressed = IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT);

            bool upDown    = IsKeyDown(KEY_W) || IsKeyDown(KEY_UP);
            bool downDown  = IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN);
            bool leftDown  = IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT);
            bool rightDown = IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT);

            bool anyPressed = upPressed || downPressed || leftPressed || rightPressed;
            bool anyDown    = upDown || downDown || leftDown || rightDown;

            if (anyPressed) {
                if (upPressed) dy = -1;
                else if (downPressed) dy = 1;
                else if (leftPressed) dx = -1;
                else if (rightPressed) dx = 1;
                moveDelayTimer = 0.20f;
                moveRepeatTimer = 0.0f;
            } else if (anyDown) {
                if (moveDelayTimer > 0.0f) {
                    moveDelayTimer -= dt;
                } else {
                    moveRepeatTimer -= dt;
                    if (moveRepeatTimer <= 0.0f) {
                        if (upDown) dy = -1;
                        else if (downDown) dy = 1;
                        else if (leftDown) dx = -1;
                        else if (rightDown) dx = 1;
                        moveRepeatTimer = 0.09f;
                    }
                }
            } else {
                moveDelayTimer = 0.0f;
                moveRepeatTimer = 0.0f;
            }

            bool playerMovedTile = false;
            bool levelCompletedThisFrame = false;
            const char* depletionCause = "Tegangan Habis";
            if (dx != 0 || dy != 0) {
                {
                    int nx = player.gridX + dx;
                    int ny = player.gridY + dy;

                    if (nx >= 0 && nx < KOLOM && ny >= 0 && ny < BARIS) {
                        char target = petaAktif[ny][nx];

                        if (target == '#') {
                            statusMessage = "Terhalang dinding PCB!";
                        } else if (target == 'G' && !player.gateUnlocked) {
                            if (!isRandomMode && (currentLevel == 1 || currentLevel == 6)) {
                                statusMessage = TextFormat("Gerbang [G] terkunci! Beli Kunci di Store [S] (butuh %d koin).", itemPrices[1]);
                            } else {
                                statusMessage = "Gerbang [G] terkunci! Cari Terminal [T] atau beli kunci di Store [S].";
                            }
                            playSfxHit(audio);
                        } else {
                            bool backToPrev = player.idleActiveStarted && nx == player.prevC && ny == player.prevR;
                            if (backToPrev) {
                                player.idleTimer *= 0.5f;
                            } else {
                                player.idleTimer = 0.0f;
                            }
                            player.idleDrainAcc = 0.0f;
                            player.isIdleDraining = false;
                            player.idleActiveStarted = true;
                            player.prevR = ny;
                            player.prevC = nx;

                            player.gridX = nx;
                            player.gridY = ny;
                            playerMovedTile = true;
                            player.steps++;
                            player.motorStepCounter++;
                            if (player.motorStepCounter >= player.tierMotor + 1) {
                                player.energy--;
                                player.motorStepCounter = 0;
                                if (player.energy <= 0) depletionCause = "Efek Motor";
                            }

                            float px = static_cast<float>(MAP_OFFSET_X + nx * TILE_SIZE + TILE_SIZE / 2);
                            float py = static_cast<float>(MAP_OFFSET_Y + ny * TILE_SIZE + TILE_SIZE / 2);

                            // peroleh score, energi, dan efek partikel berdasarkan item yang diambil
                            if (target == '$') {
                                int coinsGained = addPickupCoins(player);
                                player.score += 50;
                                petaAktif[ny][nx] = ' ';
                                statusMessage = TextFormat("Koin Energi +%d (+50 Skor)!", coinsGained);
                                playSfxCoin(audio);
                                spawnParticles(particles, MAX_PARTICLES, px, py, GOLD, 14);
                            } else if (target == 'C') {
                                addEnergy(player, config.capacitorGain);
                                player.score += 30;
                                petaAktif[ny][nx] = ' ';
                                statusMessage = TextFormat("Kapasitor: energi dipulihkan hingga +%d mV!", config.capacitorGain);
                                playSfxCoin(audio);
                                spawnParticles(particles, MAX_PARTICLES, px, py, SKYBLUE, 14);
                            } else if (target == 'R') {
                                if (player.godMode) {
                                    statusMessage = "Shield God-Mode aktif! Resistor ditahan.";
                                } else if (player.hasOneHitShield) {
                                    player.hasOneHitShield = false;
                                    statusMessage = "Overclock Shield menahan 1x tabrakan Resistor!";
                                    playSfxLevelUp(audio);
                                    spawnParticles(particles, MAX_PARTICLES, px, py, SKYBLUE, 14);
                                } else {
                                    int dmg = isRandomMode ? config.resistorDamage : lvlCfg.resistorDamage;
                                    player.energy -= dmg;
                                    if (player.energy <= 0) depletionCause = "Resistor";
                                    player.hitFlashTimer = 0.25f;
                                    statusMessage = TextFormat("Terkena Resistor: Tegangan -%d mV!", dmg);
                                    playSfxHit(audio);
                                    spawnParticles(particles, MAX_PARTICLES, px, py, RED, 16);
                                }
                            } else if (target == 'T') {
                                if (linearSearchTerminal(404)) {
                                    player.gateUnlocked = true;
                                    player.score += 100;
                                    petaAktif[ny][nx] = ' ';
                                    statusMessage = "Terminal Linear Search berhasil! Gerbang [G] TERBUKA!";
                                    playSfxLevelUp(audio);
                                    spawnParticles(particles, MAX_PARTICLES, px, py, PURPLE, 20);
                                }
                            } else if (target == 'S') {
                                playSfxMenu(audio);
                                storeSearchQuery.clear();
                                isSearchFocused = false;
                                while (GetCharPressed() > 0) {}
                                storeReturnState = GameState::PLAYING;
                                storeJustOpened = true;
                                state = GameState::STORE;
                            } else if (target == 'X') {
                                levelCompletedThisFrame = true;
                                int reward = isRandomMode ? 5 : lvlCfg.coinReward;
                                player.coins += reward;
                                player.score += 200 + player.energy;
                                bool zeroStandby = isIdleDrainEnabled() && !player.everDrainedThisLevel;
                                if (zeroStandby) player.score += 50;
                                savePlayerData(player);
                                playSfxLevelUp(audio);
                                statusMessage = zeroStandby
                                    ? TextFormat("Level selesai! Hadiah +%d Koin! Bonus Zero Standby +50 Skor!", reward)
                                    : TextFormat("Level selesai! Hadiah +%d Koin!", reward);
                                if (isRandomMode) {
                                    state = GameState::ENDING;
                                } else {
                                    chapterCleared[currentLevel] = true;
                                    int previousChapter = getChapterForLevel(currentLevel);
                                    currentLevel++;
                                    if (currentLevel >= JUMLAH_LEVEL) {
                                        insertSessionHighScore(player.score);
                                        state = GameState::ENDING;
                                    } else {
                                        int sx = 1, sy = 1;
                                        loadCampaignLevel(currentLevel, sx, sy);
                                        initPlayerForLevel(player, config, sx, sy, false);
                                        LevelConfig nextCfg = getLevelConfig(currentLevel);
                                        player.maxEnergy = nextCfg.maxEnergy + (player.tierBattery * 25);
                                        if (player.energy > player.maxEnergy) player.energy = player.maxEnergy;
                                        int nextChapter = getChapterForLevel(currentLevel);
                                        if (nextChapter != previousChapter) {
                                            storyTypeTimer = 0.0f;
                                            storyVisibleChars = 0;
                                            state = GameState::CHAPTER_TRANSITION;
                                        } else {
                                            state = GameState::PLAYING;
                                        }
                                        if (currentLevel == 1 || currentLevel == 6) {
                                            statusMessage = TextFormat("Info: Gerbang [G] butuh Kunci di Store [S] (%d koin)!", itemPrices[1]);
                                        } else {
                                            statusMessage = "Gunakan WASD/Panah untuk bergerak.";
                                        }
                                    }
                                }
                            }

                            if (!levelCompletedThisFrame && state == GameState::PLAYING) {
                                checkEnergyDepleted(player, audio, particles, state, !isRandomMode, depletionCause, currentLevel, isRandomMode);
                            }
                        }
                    }
                }
            }

            // [MATERI: Percabangan & Timer] Idle Energy Drain 2 tahap: Standby -> Overheat
            if (isIdleDrainEnabled() && !playerMovedTile && state == GameState::PLAYING &&
                player.idleActiveStarted && !player.godMode) {
                float dtIdle = std::min(dt, 0.5f);
                LevelConfig idleCfg = getLevelConfig(isRandomMode ? 3 : currentLevel);
                float grace = idleCfg.idleGrace + 0.5f * player.tierMotor;
                const int dr[4] = { -1, 1, 0, 0 };
                const int dc[4] = { 0, 0, -1, 1 };
                for (int k = 0; k < 4; k++) {
                    int nr = player.gridY + dr[k], nc = player.gridX + dc[k];
                    if (nr >= 0 && nr < BARIS && nc >= 0 && nc < KOLOM && petaAktif[nr][nc] == 'R') {
                        grace -= 1.0f;
                        break;
                    }
                }
                if (grace < 0.25f) grace = 0.25f;
                float overheatAt = grace + idleCfg.idleOverheatDelay;

                player.idleTimer += dtIdle;
                if (player.idleTimer < grace) {
                    player.isIdleDraining = false;
                    player.idleDrainAcc = 0.0f;
                } else {
                    player.isIdleDraining = true;
                    float interval = (player.idleTimer >= overheatAt)
                        ? idleCfg.idleOverheatInterval
                        : idleCfg.idleStandbyInterval;
                    player.idleDrainAcc += dtIdle;
                    while (player.idleDrainAcc >= interval) {
                        player.idleDrainAcc -= interval;
                        player.energy--;
                        player.everDrainedThisLevel = true;
                        player.idleFloatTimer = 0.7f;
                        playSfxTick(audio);
                        if (player.energy <= 0) break;
                    }
                    if (player.energy <= 0) {
                        checkEnergyDepleted(player, audio, particles, state, !isRandomMode, "Idle Energy Drain (Overheat)", currentLevel, isRandomMode);
                    }
                }
            }
        }

        if (statusMessage != lastStatusMessage) {
            lastStatusMessage = statusMessage;
            statusTimer = 3.0f;
        } else if (statusTimer > 0.0f) {
            statusTimer -= dt;
            if (statusTimer < 0.0f) statusTimer = 0.0f;
        }
        float statusAlpha = (statusTimer > 0.0f) ? std::min(1.0f, statusTimer / 0.6f) : 0.0f;

        // ====================================================================
        // RENDERING LAYAR
        // ====================================================================

        // === RENDER KE VIRTUAL CANVAS ===
        BeginTextureMode(virtualCanvas);
        drawDynamicBackground(theme, timeSec);

        if (state == GameState::MENU) {
            int action = 0;
            int newSkin = player.activeSkinIndex;
            bool toggleAudio = false;

            if (!showRandomModePopup) {
                if (IsKeyPressed(KEY_UP)) {
                    menuSelection = (menuSelection + 5) % 6;
                    playSfxMenu(audio);
                }
                if (IsKeyPressed(KEY_DOWN)) {
                    menuSelection = (menuSelection + 1) % 6;
                    playSfxMenu(audio);
                }
                drawMenuScreen(assets, player.activeSkinIndex, player.ownedSkins, player.coins, audio.muted, randomModeIdleDrain, timeSec, menuSelection, true, action, newSkin, toggleAudio);
                if (IsKeyPressed(KEY_S)) action = 4;
                if (IsKeyPressed(KEY_ESCAPE)) action = 3;
                if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
                    switch (menuSelection) {
                        case 0: action = 1; break;
                        case 1: action = 2; break;
                        case 2: action = 4; break;
                        case 3: action = 6; break;
                        case 4: action = 7; break;
                        case 5: action = 3; break;
                        default: break;
                    }
                }
                if (action == 6) {
                    int nextSkin = player.activeSkinIndex;
                    for (int step = 1; step <= JUMLAH_SKIN; step++) {
                        int candidate = (player.activeSkinIndex + step) % JUMLAH_SKIN;
                        if (player.ownedSkins[candidate]) { nextSkin = candidate; break; }
                    }
                    newSkin = nextSkin;
                    action = 0;
                } else if (action == 7) {
                    toggleAudio = true;
                    action = 0;
                }
            } else {
                int ignoredAction = 0;
                int ignoredSkin = player.activeSkinIndex;
                bool ignoredToggleAudio = false;
                drawMenuScreen(assets, player.activeSkinIndex, player.ownedSkins, player.coins, audio.muted, randomModeIdleDrain, timeSec, menuSelection, false, ignoredAction, ignoredSkin, ignoredToggleAudio);
                int popupResult = drawRandomModePopup(popupFocusIdx);
                if (popupResult == 1 || popupResult == 2) {
                    playSfxMenu(audio);
                    randomModeIdleDrain = (popupResult == 2);
                    savePlayerData(player);
                    showRandomModePopup = false;
                    action = 8;
                } else if (popupResult == -1) {
                    playSfxMenu(audio);
                    showRandomModePopup = false;
                }
            }

            if (!showRandomModePopup) {
                if (newSkin != player.activeSkinIndex) {
                    player.activeSkinIndex = newSkin;
                    player.skinName = skinNames[newSkin];
                    savePlayerData(player);
                    playSfxMenu(audio);
                }
                if (toggleAudio) {
                    audio.muted = !audio.muted;
                    playSfxMenu(audio);
                }
                if (action == 1) {
                    playSfxMenu(audio);
                    isRandomMode = false;
                    sessionHighScore = -1;
                    currentLevel = 0;
                    int sx = 1, sy = 1;
                    loadCampaignLevel(currentLevel, sx, sy);
                    initPlayerForLevel(player, config, sx, sy, true);
                    player.maxEnergy = getLevelConfig(isRandomMode ? 0 : currentLevel).maxEnergy + (player.tierBattery * 25);
                    player.energy = player.maxEnergy;
                    storyTypeTimer = 0.0f;
                    storyVisibleChars = 0;
                    statusMessage = "Gunakan WASD/Panah untuk bergerak.";
                    state = GameState::STORY_INTRO;
                } else if (action == 2) {
                    playSfxMenu(audio);
                    showRandomModePopup = true;
                    popupFocusIdx = randomModeIdleDrain ? 1 : 0;
                } else if (action == 3) {
                    exitGame = true;
                } else if (action == 4) {
                    playSfxMenu(audio);
                    isRandomMode = false;
                    storeSearchQuery.clear();
                    isSearchFocused = false;
                    while (GetCharPressed() > 0) {}
                    storeReturnState = GameState::MENU;
                    storeJustOpened = true;
                    state = GameState::STORE;
                } else if (action == 8) {
                    playSfxMenu(audio);
                    isRandomMode = true;
                    int sx = 1, sy = 1;
                    generateRandomMaze(sx, sy);
                    initPlayerForLevel(player, config, sx, sy, true);
                    player.maxEnergy = getLevelConfig(isRandomMode ? 0 : currentLevel).maxEnergy + (player.tierBattery * 25);
                    player.energy = player.maxEnergy;
                    statusMessage = randomModeIdleDrain
                        ? "Mode Labirin Acak (DRAIN ON) dimulai!"
                        : "Mode Labirin Acak (SANTAI) dimulai!";
                    state = GameState::PLAYING;
                }
            }
        } else if (state == GameState::STORY_INTRO || state == GameState::CHAPTER_TRANSITION || state == GameState::ENDING) {
            bool nextClicked = false;
            StoryChapter ch = getStoryChapter(activeChapter);
            drawStoryDialogScreen(ch, storyVisibleChars, (state == GameState::ENDING), player, timeSec, nextClicked);
            if (nextClicked || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                int totalChars = static_cast<int>(ch.dialogText.size());
                if (state != GameState::ENDING && storyVisibleChars < totalChars) {
                    storyVisibleChars = totalChars;
                    storyTypeTimer = static_cast<float>(totalChars);
                } else {
                    playSfxMenu(audio);
                    if (state == GameState::ENDING) {
                        isRandomMode = false;
                        state = GameState::MENU;
                    } else {
                        resetIdleRuntime(player);
                        state = GameState::PLAYING;
                    }
                }
            }
        } else {
            bool storeFromMenu = (state == GameState::STORE && storeReturnState == GameState::MENU);
            if (!storeFromMenu) {
                drawPcbBoard(theme, player, assets, timeSec);
                drawParticles(particles, MAX_PARTICLES);
                drawGameplayHud(player, currentLevel, isRandomMode, randomModeIdleDrain, theme, statusMessage, statusAlpha);
            }

            if (state == GameState::STORE) {
                int buyChoice = -1;
                bool closeStore = false;
                bool storeEscUsed = drawStoreScreen(player, assets, storeReturnState == GameState::MENU, timeSec, storeSearchQuery, isSearchFocused, storeSortMode, buyChoice, closeStore, storeJustOpened);
                storeJustOpened = false;

                if (buyChoice != -1) {
                    int price = getStoreItemPrice(player, buyChoice);
                    bool purchaseHandled = false;
                    if (buyChoice == 0 && storeReturnState != GameState::MENU && player.energy < player.maxEnergy && player.coins >= price) {
                        player.coins -= price;
                        addEnergy(player, 25);
                        playSfxCoin(audio);
                        statusMessage = "Energi dipulihkan hingga +25 mV!";
                        purchaseHandled = true;
                    } else if (buyChoice == 1 && storeReturnState != GameState::MENU && !player.gateUnlocked && player.coins >= price) {
                        player.coins -= price;
                        player.gateUnlocked = true;
                        playSfxLevelUp(audio);
                        statusMessage = "Kunci Gerbang [G] dibeli!";
                        purchaseHandled = true;
                    } else if (buyChoice == 2 && storeReturnState != GameState::MENU && player.coins >= price) {
                        player.coins -= price;
                        player.godMode = true;
                        player.godModeTimer = 8.0f;
                        playSfxLevelUp(audio);
                        statusMessage = "Shield God-Mode aktif 8 detik!";
                        purchaseHandled = true;
                    } else if (buyChoice == 3 && player.tierBattery < 5 && player.coins >= price) {
                        player.coins -= price;
                        player.tierBattery++;
                        player.maxEnergy += 25;
                        addEnergy(player, 25);
                        playSfxLevelUp(audio);
                        statusMessage = TextFormat("Kapasitas Baterai Lv.%d!", player.tierBattery);
                        purchaseHandled = true;
                    } else if (buyChoice == 4 && player.tierMotor < 5 && player.coins >= price) {
                        player.coins -= price;
                        player.tierMotor++;
                        player.motorStepCounter = 0;
                        playSfxLevelUp(audio);
                        statusMessage = TextFormat("Motor Lv.%d: 1 energi tiap %d langkah!", player.tierMotor, player.tierMotor + 1);
                        purchaseHandled = true;
                    } else if (buyChoice == 5 && player.tierCoinBonus < 5 && player.coins >= price) {
                        player.coins -= price;
                        player.tierCoinBonus++;
                        playSfxLevelUp(audio);
                        statusMessage = TextFormat("Bonus Koin Lv.%d: +%d per koin!", player.tierCoinBonus, player.tierCoinBonus);
                        purchaseHandled = true;
                    } else if (buyChoice == 6 && player.coins >= price) {
                        player.coins -= price;
                        player.stockBattery++;
                        playSfxCoin(audio);
                        statusMessage = "Battery Recharge dibeli! Tekan [1] saat bermain.";
                        purchaseHandled = true;
                    } else if (buyChoice == 7 && player.coins >= price) {
                        player.coins -= price;
                        player.stockShield++;
                        playSfxCoin(audio);
                        statusMessage = "Overclock Shield dibeli! Tekan [2] saat bermain.";
                        purchaseHandled = true;
                    } else if (buyChoice == 8 && player.coins >= price) {
                        player.coins -= price;
                        player.stockMagnet++;
                        playSfxCoin(audio);
                        statusMessage = "Volt Magnet dibeli! Tekan [3] saat bermain.";
                        purchaseHandled = true;
                    } else if (buyChoice == 9 && player.coins >= price) {
                        player.coins -= price;
                        player.mysteryBoxBuyCount++;
                        int roll = GetRandomValue(0, (storeReturnState == GameState::MENU) ? 2 : 3);
                        if (roll == 0) {
                            player.stockBattery++;
                            statusMessage = "Mystery Box: Dapat +1 Battery Recharge!";
                        } else if (roll == 1) {
                            player.stockShield++;
                            statusMessage = "Mystery Box: Dapat +1 Overclock Shield!";
                        } else if (roll == 2) {
                            player.stockMagnet++;
                            statusMessage = "Mystery Box: Dapat +1 Volt Magnet!";
                        } else {
                            addEnergy(player, 40);
                            statusMessage = "Mystery Box: Jackpot +40 mV Energi!";
                        }
                        playSfxLevelUp(audio);
                        purchaseHandled = true;
                    } else if (buyChoice >= 10 && buyChoice <= 13) {
                        int sIdx = buyChoice - 9; // Skin 1..4
                        if (player.ownedSkins[sIdx]) {
                            player.activeSkinIndex = sIdx;
                            player.skinName = skinNames[sIdx];
                            playSfxMenu(audio);
                            statusMessage = TextFormat("Skin %s dipasang!", skinNames[sIdx].c_str());
                            purchaseHandled = true;
                        } else if (player.coins >= price) {
                            player.coins -= price;
                            player.ownedSkins[sIdx] = true;
                            player.activeSkinIndex = sIdx;
                            player.skinName = skinNames[sIdx];
                            playSfxLevelUp(audio);
                            statusMessage = TextFormat("Skin %s dibeli & dipasang!", skinNames[sIdx].c_str());
                            purchaseHandled = true;
                        }
                    }

                    if (!purchaseHandled) {
                        std::string failMsg;
                        if (buyChoice == 0 && player.energy >= player.maxEnergy) {
                            failMsg = "Energi sudah penuh! Pembelian dibatalkan.";
                        } else if (buyChoice == 1 && player.gateUnlocked) {
                            failMsg = "Gerbang [G] sudah terbuka!";
                        } else if (buyChoice == 3 && player.tierBattery >= 5) {
                            failMsg = "Kapasitas Baterai sudah MAX!";
                        } else if (buyChoice == 4 && player.tierMotor >= 5) {
                            failMsg = "Efisiensi Motor sudah MAX!";
                        } else if (buyChoice == 5 && player.tierCoinBonus >= 5) {
                            failMsg = "Bonus Koin sudah MAX!";
                        } else if (storeReturnState == GameState::MENU && buyChoice <= 2) {
                            failMsg = "Item ini hanya tersedia saat bermain.";
                        } else if (player.coins < price) {
                            failMsg = "Koin kurang " + std::to_string(price - player.coins) + "!";
                        } else {
                            failMsg = "Pembelian tidak dapat dilakukan.";
                        }
                        statusMessage = failMsg;
                        playSfxHit(audio);
                    } else {
                        savePlayerData(player);
                    }
                }
                if (closeStore || (!storeEscUsed && !escHandled && IsKeyPressed(KEY_ESCAPE))) {
                    playSfxMenu(audio);
                    savePlayerData(player);
                    state = storeReturnState;
                    if (state == GameState::PLAYING) {
                        resetIdleRuntime(player);
                    } else if (state == GameState::MENU) {
                        isRandomMode = false;
                    }
                    escHandled = true;
                }
            } else if (state == GameState::PAUSED) {
                bool resume = false, toMenu = false;
                drawPauseOverlay(resume, toMenu);
                if (resume || (!escHandled && (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)))) {
                    playSfxMenu(audio);
                    resetIdleRuntime(player);
                    state = GameState::PLAYING;
                    escHandled = true;
                } else if (toMenu) {
                    playSfxMenu(audio);
                    savePlayerData(player);
                    isRandomMode = false;
                    state = GameState::MENU;
                }
            } else if (state == GameState::GAME_OVER) {
                bool retry = false, toMenu = false;
                drawGameOverOverlay(player, retry, toMenu);
                if (retry) {
                    playSfxMenu(audio);
                    int sx = 1, sy = 1;
                    if (isRandomMode) generateRandomMaze(sx, sy);
                    else loadCampaignLevel(currentLevel, sx, sy);
                    initPlayerForLevel(player, config, sx, sy, true);
                    player.maxEnergy = getLevelConfig(isRandomMode ? 0 : currentLevel).maxEnergy + (player.tierBattery * 25);
                    player.energy = std::min(60, player.maxEnergy);
                    if (!isRandomMode && (currentLevel == 1 || currentLevel == 6)) {
                        statusMessage = TextFormat("Retry: energi 60 mV. Gerbang [G] butuh Kunci di Store [S] (%d koin)!", itemPrices[1]);
                    } else {
                        statusMessage = "Percobaan ulang: energi awal 60 mV.";
                    }
                    state = GameState::PLAYING;
                } else if (toMenu) {
                    playSfxMenu(audio);
                    savePlayerData(player);
                    isRandomMode = false;
                    state = GameState::MENU;
                }
            }
        }
        EndTextureMode();

        BeginDrawing();
            ClearBackground(BLACK);
            DrawTexturePro(
                virtualCanvas.texture,
                { 0, 0, (float)SCREEN_WIDTH, -(float)SCREEN_HEIGHT },  // source (flip Y)
                { offsetX, offsetY, SCREEN_WIDTH * scale, SCREEN_HEIGHT * scale },  // dest
                { 0, 0 }, 0.0f, WHITE
            );
        EndDrawing();
    }

    UnloadRenderTexture(virtualCanvas);
    unloadRendererAssets(assets);
    unloadAudioSystem(audio);
    savePlayerData(player);
    CloseWindow();
    return 0;
}
