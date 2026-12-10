#include "raylib.h"
#include "GameTypes.h"
#include "AudioSystem.h"
#include "LevelData.h"
#include "GameRenderer.h"
#include <cstdlib>
#include <ctime>
#include <string>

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

// ============================================================================
// [MATERI: Fungsi]
// Menyiapkan posisi awal dan status pemain setiap kali level dimulai.
// ============================================================================
static void initPlayerForLevel(Player& player, const GameConfig& cfg, int startX, int startY, bool resetAll) {
    player.gridX = startX;
    player.gridY = startY;
    player.visualX = static_cast<float>(startX);
    player.visualY = static_cast<float>(startY);
    player.jumpOffsetY = 0.0f;
    player.jumpVelY = 0.0f;
    player.isJumping = false;
    player.gateUnlocked = false;
    player.hitFlashTimer = 0.0f;

    if (resetAll) {
        player.energy = cfg.startEnergy;
        player.coins = 0;
        player.score = 0;
        player.steps = 0;
        player.godMode = false;
        player.godModeTimer = 0.0f;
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
    player.animTimer += dt;
    player.totalPlayTime += static_cast<double>(dt);

    // Interpolasi posisi visual menuju posisi grid
    float lerpSpeed = 14.0f * dt;
    player.visualX += (static_cast<float>(player.gridX) - player.visualX) * lerpSpeed;
    player.visualY += (static_cast<float>(player.gridY) - player.visualY) * lerpSpeed;

    // Fisika lompatan visual (gravitasi)
    if (player.isJumping) {
        player.jumpOffsetY += player.jumpVelY * dt;
        player.jumpVelY += cfg.jumpGravity * dt;
        if (player.jumpOffsetY >= 0.0f) {
            player.jumpOffsetY = 0.0f;
            player.jumpVelY = 0.0f;
            player.isJumping = false;
        }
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
}

int main() {
    srand(static_cast<unsigned int>(time(nullptr)));

    // ========================================================================
    // [MATERI: Tipe Data (Primitif & Bentukan)]
    // Inisialisasi konfigurasi game menggunakan struct GameConfig.
    // ========================================================================
    GameConfig config = {
        0.13f,  // moveCooldown
        950.0f, // jumpGravity
        -260.0f,// jumpVelocity
        80,     // startEnergy (mV)
        20,     // capacitorGain
        8       // resistorDamage
    };

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);  // izinkan resize
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Maze-Volt");
    SetTargetFPS(60);

    AudioSystem audio;
    initAudioSystem(audio);

    RendererAssets assets;
    initRendererAssets(assets);

    computeChapterStats();

    Player player = {};
    player.activeSkinIndex = 0;
    player.skinName = skinNames[0];
    // ← TAMBAH: virtual canvas untuk scaling
    RenderTexture2D virtualCanvas = LoadRenderTexture(SCREEN_WIDTH, SCREEN_HEIGHT);

    Particle particles[MAX_PARTICLES] = {};
    GameState state = GameState::MENU;

    int currentLevel = 0;
    bool isRandomMode = false;
    float moveTimer = 0.0f;
    float storyTypeTimer = 0.0f;
    int storyVisibleChars = 0;
    std::string statusMessage = "";

    bool exitGame = false; // Tambahan: variabel untuk keluar game dengan aman

    while (!WindowShouldClose() && !exitGame) {
        float dt = GetFrameTime();
        float timeSec = static_cast<float>(GetTime());
        updateAudioSystem(audio);
        updateParticles(particles, MAX_PARTICLES, dt);

        int activeChapter = isRandomMode ? 1 : getChapterForLevel(currentLevel);
        ThemePalette theme = getThemeForChapter(activeChapter);

        // ====================================================================
        // HITUNG SCALE & SINKRONISASI MOUSE (Harus di atas sebelum render)
        // ====================================================================
        float winW = (float)GetScreenWidth();
        float winH = (float)GetScreenHeight();
        float scaleX = winW / SCREEN_WIDTH;
        float scaleY = winH / SCREEN_HEIGHT;
        float scale = (scaleX < scaleY) ? scaleX : scaleY;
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
            moveTimer -= dt;

            // Lompat visual dengan tombol Spasi
            if (IsKeyPressed(KEY_SPACE) && !player.isJumping) {
                player.isJumping = true;
                player.jumpVelY = config.jumpVelocity;
                playSfxJump(audio);
            }

            // Buka Store dengan tombol B
            if (IsKeyPressed(KEY_B)) {
                playSfxMenu(audio);
                state = GameState::STORE;
            }

            // Pause dengan tombol P atau Escape
            if (IsKeyPressed(KEY_P)) {
                playSfxMenu(audio);
                state = GameState::PAUSED;
            }

            // ================================================================
            // [MATERI: Operator dan Identifier]
            // Operator logika (&&, ||, !) dan relasional (>=, <, !=) untuk
            // mengecek input arah WASD/Panah dan batas grid peta.
            // ================================================================
            int dx = 0, dy = 0;
            if (moveTimer <= 0.0f) {
                if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) dy = -1;
                else if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) dy = 1;
                else if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) dx = -1;
                else if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) dx = 1;

                if (dx != 0 || dy != 0) {
                    int nx = player.gridX + dx;
                    int ny = player.gridY + dy;
                    moveTimer = config.moveCooldown;

                    if (nx >= 0 && nx < KOLOM && ny >= 0 && ny < BARIS) {
                        char target = petaAktif[ny][nx];

                        if (target == '#') {
                            statusMessage = "Terhalang dinding PCB!";
                        } else if (target == 'G' && !player.gateUnlocked) {
                            statusMessage = "Gerbang [G] terkunci! Cari Terminal [T] atau beli kunci di Store [S/B].";
                            playSfxHit(audio);
                        } else {
                            player.gridX = nx;
                            player.gridY = ny;
                            player.steps++;

                            float px = static_cast<float>(MAP_OFFSET_X + nx * TILE_SIZE + TILE_SIZE / 2);
                            float py = static_cast<float>(MAP_OFFSET_Y + ny * TILE_SIZE + TILE_SIZE / 2);

                            if (target == '$') {
                                player.coins++;
                                player.score += 50;
                                petaAktif[ny][nx] = ' ';
                                statusMessage = "Koin Energi +1 (+50 Skor)!";
                                playSfxCoin(audio);
                                spawnParticles(particles, MAX_PARTICLES, px, py, GOLD, 14);
                            } else if (target == 'C') {
                                player.energy += config.capacitorGain;
                                player.score += 30;
                                petaAktif[ny][nx] = ' ';
                                statusMessage = "Kapasitor: Tegangan +20 mV!";
                                playSfxCoin(audio);
                                spawnParticles(particles, MAX_PARTICLES, px, py, SKYBLUE, 14);
                            } else if (target == 'R') {
                                if (!player.godMode) {
                                    player.energy -= config.resistorDamage;
                                    player.hitFlashTimer = 0.25f;
                                    statusMessage = "Terkena Resistor: Tegangan -8 mV!";
                                    playSfxHit(audio);
                                    spawnParticles(particles, MAX_PARTICLES, px, py, RED, 16);
                                } else {
                                    statusMessage = "Shield aktif! Resistor ditahan.";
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
                                state = GameState::STORE;
                            } else if (target == 'X') {
                                player.score += 200 + player.energy;
                                playSfxLevelUp(audio);
                                if (isRandomMode) {
                                    sortAndInsertHighScore(player.score);
                                    state = GameState::ENDING;
                                } else {
                                    chapterCleared[currentLevel] = true;
                                    currentLevel++;
                                    if (currentLevel >= JUMLAH_LEVEL) {
                                        sortAndInsertHighScore(player.score);
                                        state = GameState::ENDING;
                                    } else {
                                        int sx = 1, sy = 1;
                                        loadCampaignLevel(currentLevel, sx, sy);
                                        initPlayerForLevel(player, config, sx, sy, false);
                                        storyTypeTimer = 0.0f;
                                        storyVisibleChars = 0;
                                        state = GameState::CHAPTER_TRANSITION;
                                    }
                                }
                            }

                            if (player.energy <= 0) {
                                player.energy = 0;
                                sortAndInsertHighScore(player.score);
                                state = GameState::GAME_OVER;
                            }
                        }
                    }
                }
            }
        }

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
            drawMenuScreen(assets, player.activeSkinIndex, audio.muted, timeSec, action, newSkin, toggleAudio);

            if (newSkin != player.activeSkinIndex) {
                player.activeSkinIndex = newSkin;
                player.skinName = skinNames[newSkin];
                playSfxMenu(audio);
            }
            if (toggleAudio) {
                audio.muted = !audio.muted;
                playSfxMenu(audio);
            }
            if (action == 1) {
                playSfxMenu(audio);
                isRandomMode = false;
                currentLevel = 0;
                int sx = 1, sy = 1;
                loadCampaignLevel(currentLevel, sx, sy);
                initPlayerForLevel(player, config, sx, sy, true);
                storyTypeTimer = 0.0f;
                storyVisibleChars = 0;
                statusMessage = "Gunakan WASD/Panah untuk bergerak.";
                state = GameState::STORY_INTRO;
            } else if (action == 2) {
                playSfxMenu(audio);
                isRandomMode = true;
                int sx = 1, sy = 1;
                generateRandomMaze(sx, sy);
                initPlayerForLevel(player, config, sx, sy, true);
                statusMessage = "Mode Labirin Acak dimulai!";
                state = GameState::PLAYING;
            } else if (action == 3) {
                exitGame = true;
            }
        } else if (state == GameState::STORY_INTRO || state == GameState::CHAPTER_TRANSITION || state == GameState::ENDING) {
            bool nextClicked = false;
            StoryChapter ch = getStoryChapter(activeChapter);
            drawStoryDialogScreen(ch, storyVisibleChars, (state == GameState::ENDING), player, timeSec, nextClicked);
            if (nextClicked || IsKeyPressed(KEY_ENTER)) {
                playSfxMenu(audio);
                if (state == GameState::ENDING) {
                    state = GameState::MENU;
                } else {
                    state = GameState::PLAYING;
                }
            }
        } else {
            drawPcbBoard(theme, player, timeSec);
            drawParticles(particles, MAX_PARTICLES);
            drawGameplayHud(player, currentLevel, isRandomMode, theme, statusMessage);

            if (state == GameState::STORE) {
                int buyChoice = -1;
                bool closeStore = false;
                drawStoreScreen(player, timeSec, buyChoice, closeStore);
                if (buyChoice == 0 && player.coins >= itemPrices[0]) {
                    player.coins -= itemPrices[0];
                    player.energy += 25;
                    playSfxCoin(audio);
                    statusMessage = "Berhasil membeli +25 mV!";
                } else if (buyChoice == 1 && player.coins >= itemPrices[1]) {
                    player.coins -= itemPrices[1];
                    player.gateUnlocked = true;
                    playSfxLevelUp(audio);
                    statusMessage = "Kunci Gerbang [G] dibeli!";
                } else if (buyChoice == 2 && player.coins >= itemPrices[2]) {
                    player.coins -= itemPrices[2];
                    player.godMode = true;
                    player.godModeTimer = 8.0f;
                    playSfxLevelUp(audio);
                    statusMessage = "Shield God-Mode aktif 8 detik!";
                }
                if (closeStore || IsKeyPressed(KEY_ESCAPE)) {
                    playSfxMenu(audio);
                    state = GameState::PLAYING;
                }
            } else if (state == GameState::PAUSED) {
                bool resume = false, toMenu = false;
                drawPauseOverlay(resume, toMenu);
                if (resume) {
                    playSfxMenu(audio);
                    state = GameState::PLAYING;
                } else if (toMenu) {
                    playSfxMenu(audio);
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
                    state = GameState::PLAYING;
                } else if (toMenu) {
                    playSfxMenu(audio);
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
    CloseWindow();
    return 0;
}
