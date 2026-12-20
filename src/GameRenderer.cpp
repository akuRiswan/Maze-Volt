#include "GameRenderer.h"
#include "LevelData.h"
#include <cmath>
#include <cstdio>
#include <direct.h>

void initRendererAssets(RendererAssets& assets) {
    assets.hasLogo = false;
    assets.hasHud = false;

    if (FileExists("logo.jpg")) {
        assets.logoTex = LoadTexture("logo.jpg");
        assets.hasLogo = (assets.logoTex.id != 0);
    } else if (FileExists("assets/logo.png")) {
        assets.logoTex = LoadTexture("assets/logo.png");
        assets.hasLogo = (assets.logoTex.id != 0);
    }

    if (FileExists("hud.jpg")) {
        assets.hudTex = LoadTexture("hud.jpg");
        assets.hasHud = (assets.hudTex.id != 0);
    }

    // Buat folder assets/skins jika belum ada dan generate 5 sprite skin berbeda
    _mkdir("assets");
    _mkdir("assets/skins");

    for (int i = 0; i < JUMLAH_SKIN; i++) {
        const char* path = TextFormat("assets/skins/skin_%d.png", i);
        Image img = GenImageColor(64, 64, BLANK);
        if (i == 0) {
            // IC-26 Classic: Chip IC persegi gelap dengan kaki pin perak & inti biru
            for (int p = 14; p <= 46; p += 10) {
                ImageDrawRectangle(&img, 4, p, 10, 5, LIGHTGRAY);
                ImageDrawRectangle(&img, 50, p, 10, 5, LIGHTGRAY);
            }
            ImageDrawRectangle(&img, 14, 10, 36, 44, Color{ 28, 34, 44, 255 });
            ImageDrawRectangleLines(&img, 14, 10, 36, 44, SKYBLUE);
            ImageDrawCircle(&img, 32, 32, 10, SKYBLUE);
            ImageDrawCircle(&img, 32, 32, 4, WHITE);
        } else if (i == 1) {
            // Gold SMD-99: Komponen SMD emas segi delapan dengan kilau putih
            ImageDrawRectangle(&img, 14, 10, 36, 44, GOLD);
            ImageDrawRectangle(&img, 10, 14, 44, 36, GOLD);
            ImageDrawRectangle(&img, 18, 18, 28, 28, ORANGE);
            ImageDrawRectangle(&img, 24, 24, 16, 16, YELLOW);
            ImageDrawCircle(&img, 20, 20, 4, WHITE);
        } else if (i == 2) {
            // Neon Cyber Core: Cincin reaktor ganda cyan-magenta dengan garis silang
            ImageDrawCircle(&img, 32, 32, 28, Color{ 0, 240, 255, 255 });
            ImageDrawCircle(&img, 32, 32, 22, Color{ 16, 20, 34, 255 });
            ImageDrawCircle(&img, 32, 32, 16, MAGENTA);
            ImageDrawCircle(&img, 32, 32, 10, Color{ 16, 20, 34, 255 });
            ImageDrawLine(&img, 8, 32, 56, 32, SKYBLUE);
            ImageDrawLine(&img, 32, 8, 32, 56, SKYBLUE);
            ImageDrawCircle(&img, 32, 32, 5, WHITE);
        } else if (i == 3) {
            // Quantum Plasma: Inti kristal berlian ungu-biru dengan 4 partikel orbit
            Vector2 top = { 32, 8 }, right = { 56, 32 }, bot = { 32, 56 }, left = { 8, 32 };
            ImageDrawTriangle(&img, top, left, right, VIOLET);
            ImageDrawTriangle(&img, bot, right, left, PURPLE);
            ImageDrawCircle(&img, 32, 32, 8, SKYBLUE);
            ImageDrawCircle(&img, 12, 12, 4, WHITE);
            ImageDrawCircle(&img, 52, 12, 4, WHITE);
            ImageDrawCircle(&img, 12, 52, 4, WHITE);
            ImageDrawCircle(&img, 52, 52, 4, WHITE);
        } else {
            // Crimson Overclock: Inti turbin merah menyala dengan bilah kipas
            ImageDrawCircle(&img, 32, 32, 28, MAROON);
            ImageDrawCircle(&img, 32, 32, 23, Color{ 30, 10, 14, 255 });
            ImageDrawRectangle(&img, 28, 8, 8, 48, RED);
            ImageDrawRectangle(&img, 8, 28, 48, 8, RED);
            ImageDrawCircle(&img, 32, 32, 9, ORANGE);
            ImageDrawCircle(&img, 32, 32, 4, YELLOW);
        }
        if (!FileExists(path)) {
            ExportImage(img, path);
        }
        UnloadImage(img);
        assets.skinTex[i] = LoadTexture(path);
        assets.hasSkinTex[i] = (assets.skinTex[i].id != 0);
    }
}

void unloadRendererAssets(RendererAssets& assets) {
    if (assets.hasLogo) UnloadTexture(assets.logoTex);
    if (assets.hasHud) UnloadTexture(assets.hudTex);
    for (int i = 0; i < JUMLAH_SKIN; i++) {
        if (assets.hasSkinTex[i]) UnloadTexture(assets.skinTex[i]);
    }
}

bool drawUiButton(Rectangle rect, const char* text, Color baseColor, Color hoverColor, bool& clickedOut) {
    Vector2 mouse = GetMousePosition();
    bool hovered = CheckCollisionPointRec(mouse, rect);
    bool pressed = hovered && IsMouseButtonDown(MOUSE_LEFT_BUTTON);

    clickedOut = hovered && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);

    // Animasi skala ringan saat hover/klik
    Rectangle drawRect = rect;
    if (pressed) {
        drawRect.x += 2;
        drawRect.y += 2;
        drawRect.width -= 4;
        drawRect.height -= 4;
    } else if (hovered) {
        drawRect.x -= 2;
        drawRect.y -= 2;
        drawRect.width += 4;
        drawRect.height += 4;
    }

    Color fill = hovered ? hoverColor : baseColor;
    DrawRectangleRounded(drawRect, 0.25f, 8, fill);
    DrawRectangleRoundedLines(drawRect, 0.25f, 8, WHITE);

    int fontSize = 20;
    int textW = MeasureText(text, fontSize);
    while (textW > static_cast<int>(drawRect.width) - 18 && fontSize > 12) {
        fontSize--;
        textW = MeasureText(text, fontSize);
    }
    DrawText(text,
        static_cast<int>(drawRect.x + (drawRect.width - textW) / 2),
        static_cast<int>(drawRect.y + (drawRect.height - fontSize) / 2),
        fontSize, WHITE);

    return hovered;
}

void drawDynamicBackground(const ThemePalette& theme, float timeSec) {
    DrawRectangleGradientV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, theme.bgTop, theme.bgBottom);

    // Garis-garis jalur PCB animasi di latar belakang
    for (int i = 0; i < 10; i++) {
        int y = 60 + i * 70;
        DrawLine(0, y, SCREEN_WIDTH, y, Fade(theme.traceColor, 0.35f));
        float pulseX = std::fmod(timeSec * (80.0f + i * 12.0f), static_cast<float>(SCREEN_WIDTH + 60)) - 30.0f;
        DrawCircle(static_cast<int>(pulseX), y, 4.0f, Fade(theme.accentColor, 0.6f));
    }
}

void drawPcbBoard(const ThemePalette& theme, const Player& player, const RendererAssets& assets, float timeSec) {
    // Bingkai papan PCB
    Rectangle boardRect = {
        static_cast<float>(MAP_OFFSET_X - 10),
        static_cast<float>(MAP_OFFSET_Y - 10),
        static_cast<float>(KOLOM * TILE_SIZE + 20),
        static_cast<float>(BARIS * TILE_SIZE + 20)
    };
    DrawRectangleRounded(boardRect, 0.03f, 8, Fade(BLACK, 0.45f));
    DrawRectangleRoundedLines(boardRect, 0.03f, 8, theme.accentColor);

    // ========================================================================
    // [MATERI: Array Multidimensi (2D Array)]
    // Membaca petaAktif[BARIS][KOLOM] dengan nested loop untuk merender
    // setiap komponen elektronika secara prosedural.
    // ========================================================================
    for (int r = 0; r < BARIS; r++) {
        for (int c = 0; c < KOLOM; c++) {
            float px = static_cast<float>(MAP_OFFSET_X + c * TILE_SIZE);
            float py = static_cast<float>(MAP_OFFSET_Y + r * TILE_SIZE);
            Rectangle tile = { px + 1, py + 1, TILE_SIZE - 2.0f, TILE_SIZE - 2.0f };
            char cell = petaAktif[r][c];

            if (cell == '#') {
                DrawRectangleRounded(tile, 0.2f, 4, theme.wallColor);
                DrawRectangleRoundedLines(tile, 0.2f, 4, Fade(theme.wallBorder, 0.6f));
            } else {
                DrawRectangleRec(tile, theme.floorColor);
                float bob = std::sin(timeSec * 4.0f + c * 0.5f) * 2.5f;
                Vector2 center = { px + TILE_SIZE / 2.0f, py + TILE_SIZE / 2.0f };

                if (cell == '$') {
                    // Koin Energi
                    DrawCircle(static_cast<int>(center.x), static_cast<int>(center.y + bob), 9.0f, GOLD);
                    DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y + bob), 9.0f, ORANGE);
                    DrawText("$", static_cast<int>(center.x - 4), static_cast<int>(center.y + bob - 6), 13, BLACK);
                } else if (cell == 'C') {
                    // Kapasitor (+20 mV)
                    DrawRectangleRounded({ px + 8, py + 6 + bob * 0.5f, TILE_SIZE - 16.0f, TILE_SIZE - 12.0f }, 0.3f, 4, SKYBLUE);
                    DrawText("C", static_cast<int>(center.x - 5), static_cast<int>(center.y - 7 + bob * 0.5f), 14, DARKBLUE);
                } else if (cell == 'R') {
                    // Resistor (-8 mV) - Segitiga bahaya
                    Vector2 v1 = { center.x, py + 5 };
                    Vector2 v2 = { px + 5, py + TILE_SIZE - 6.0f };
                    Vector2 v3 = { px + TILE_SIZE - 5.0f, py + TILE_SIZE - 6.0f };
                    DrawTriangle(v1, v2, v3, RED);
                    DrawText("R", static_cast<int>(center.x - 4), static_cast<int>(center.y - 2), 12, WHITE);
                } else if (cell == 'T') {
                    // Terminal Linear Search
                    DrawRectangleRounded({ px + 5, py + 5, TILE_SIZE - 10.0f, TILE_SIZE - 10.0f }, 0.2f, 4, PURPLE);
                    DrawText("T", static_cast<int>(center.x - 4), static_cast<int>(center.y - 7), 15, WHITE);
                } else if (cell == 'S') {
                    // Electro Store
                    DrawRectangleRounded({ px + 5, py + 5, TILE_SIZE - 10.0f, TILE_SIZE - 10.0f }, 0.2f, 4, DARKGREEN);
                    DrawText("S", static_cast<int>(center.x - 4), static_cast<int>(center.y - 7), 15, YELLOW);
                } else if (cell == 'G') {
                    // Gerbang
                    Color gateCol = player.gateUnlocked ? LIME : MAROON;
                    DrawRectangleRounded({ px + 4, py + 4, TILE_SIZE - 8.0f, TILE_SIZE - 8.0f }, 0.15f, 4, gateCol);
                    DrawText("G", static_cast<int>(center.x - 5), static_cast<int>(center.y - 7), 15, WHITE);
                } else if (cell == 'X') {
                    // IC Processor (Finish)
                    DrawRectangleRounded({ px + 3, py + 3, TILE_SIZE - 6.0f, TILE_SIZE - 6.0f }, 0.2f, 4, ORANGE);
                    DrawText("IC", static_cast<int>(center.x - 7), static_cast<int>(center.y - 7), 14, BLACK);
                }
            }
        }
    }

    // Gambar Pemain (Elektron) dengan animasi halus, loncatan, dan efek shield
    float drawX = static_cast<float>(MAP_OFFSET_X) + player.visualX * TILE_SIZE + TILE_SIZE / 2.0f;
    float drawY = static_cast<float>(MAP_OFFSET_Y) + player.visualY * TILE_SIZE + TILE_SIZE / 2.0f + player.jumpOffsetY;

    Color skinColors[JUMLAH_SKIN] = { SKYBLUE, GOLD, MAGENTA, VIOLET, RED };
    Color pColor = skinColors[player.activeSkinIndex % JUMLAH_SKIN];
    if (player.hitFlashTimer > 0.0f) pColor = RED;

    float pulse = 13.0f + std::sin(player.animTimer * 8.0f) * 1.5f;
    if (player.godMode) {
        DrawCircleLines(static_cast<int>(drawX), static_cast<int>(drawY), pulse + 6.0f, LIME);
    }
    if (player.hasOneHitShield) {
        DrawCircleLines(static_cast<int>(drawX), static_cast<int>(drawY), pulse + 4.0f, SKYBLUE);
    }

    int sIdx = player.activeSkinIndex % JUMLAH_SKIN;
    Color auraCols[JUMLAH_SKIN] = { SKYBLUE, GOLD, MAGENTA, VIOLET, RED };
    float glowRadius = 17.0f + std::sin(static_cast<float>(GetTime()) * 6.0f) * 3.0f;
    DrawCircleLines(static_cast<int>(drawX), static_cast<int>(drawY), glowRadius, Fade(auraCols[sIdx], 0.7f));
    if (assets.hasSkinTex[sIdx]) {
        Texture2D tex = assets.skinTex[sIdx];
        float size = 30.0f + std::sin(player.animTimer * 8.0f) * 2.0f;
        float rot = (sIdx == 2 || sIdx == 4) ? std::sin(static_cast<float>(GetTime()) * 3.0f) * 15.0f : 0.0f;
        Color tint = (player.hitFlashTimer > 0.0f) ? RED : WHITE;
        DrawTexturePro(tex,
            { 0, 0, static_cast<float>(tex.width), static_cast<float>(tex.height) },
            { drawX, drawY, size, size },
            { size * 0.5f, size * 0.5f }, rot, tint);
    } else {
        DrawCircle(static_cast<int>(drawX), static_cast<int>(drawY), pulse, pColor);
        DrawCircleLines(static_cast<int>(drawX), static_cast<int>(drawY), pulse, WHITE);
    }

    // Floating text "-1" saat Idle Energy Drain mengambil energi
    if (player.idleFloatTimer > 0.0f) {
        float alpha = player.idleFloatTimer / 0.7f;
        if (alpha > 1.0f) alpha = 1.0f;
        float rise = (0.7f - player.idleFloatTimer) * 28.0f;
        DrawText("-1", static_cast<int>(drawX), static_cast<int>(drawY - 24.0f - rise), 16, Fade(RED, alpha));
    }
}

void drawParticles(const Particle particles[], int maxCount) {
    for (int i = 0; i < maxCount; i++) {
        if (!particles[i].active) continue;
        float alpha = particles[i].life / particles[i].maxLife;
        DrawCircle(
            static_cast<int>(particles[i].x),
            static_cast<int>(particles[i].y),
            particles[i].size * alpha,
            Fade(particles[i].color, alpha)
        );
    }
}

void drawGameplayHud(const Player& player, int currentLevel, bool isRandomMode, bool randomModeIdleDrain, const ThemePalette& theme, const std::string& statusMsg, float statusAlpha) {
    DrawRectangleRounded({ 20, 15, SCREEN_WIDTH - 40.0f, 115 }, 0.15f, 8, Fade(BLACK, 0.65f));
    DrawRectangleRoundedLines({ 20, 15, SCREEN_WIDTH - 40.0f, 115 }, 0.15f, 8, theme.accentColor);

    LevelConfig lvlCfg = getLevelConfig(currentLevel);
    const char* badge = isRandomMode ? (randomModeIdleDrain ? "ACAK \xE2\x80\xA2 DRAIN" : "ACAK \xE2\x80\xA2 SANTAI") : "STORY";
    const char* modeLabel = isRandomMode
        ? TextFormat("MODE: LABIRIN ACAK | %s", badge)
        : TextFormat("LEVEL %d/%d [%s] (BABAK %d) | %s", currentLevel + 1, JUMLAH_LEVEL, lvlCfg.difficultyLabel, getChapterForLevel(currentLevel) + 1, badge);
    DrawText(modeLabel, 40, 26, 20, theme.accentColor);
    DrawText(TextFormat("Skin: %s", player.skinName.c_str()), 40, 54, 16, LIGHTGRAY);

    int modeW = MeasureText(modeLabel, 20);
    int energyX = 40 + modeW + 28;
    if (energyX < 410) energyX = 410;

    // Bar Energi (mV)
    // [MATERI: Percabangan & Visualisasi] Status 2 tahap Standby -> Overheat
    bool idleDrainOn = !isRandomMode || randomModeIdleDrain;
    LevelConfig idleCfg = getLevelConfig(isRandomMode ? 3 : currentLevel);
    float grace = idleCfg.idleGrace + 0.5f * player.tierMotor;
    bool nearResistor = false;
    const int dr[4] = { -1, 1, 0, 0 };
    const int dc[4] = { 0, 0, -1, 1 };
    for (int k = 0; k < 4; k++) {
        int nr = player.gridY + dr[k], nc = player.gridX + dc[k];
        if (nr >= 0 && nr < BARIS && nc >= 0 && nc < KOLOM && petaAktif[nr][nc] == 'R') nearResistor = true;
    }
    if (nearResistor) grace -= 1.0f;
    if (grace < 0.25f) grace = 0.25f;
    float overheatAt = grace + idleCfg.idleOverheatDelay;
    const char* idleStatus = nullptr;
    Color idleStatusColor = YELLOW;
    if (idleDrainOn && !player.godMode && player.idleActiveStarted) {
        if (player.idleTimer >= overheatAt) {
            idleStatus = "OVERHEAT! -1 mV";
            idleStatusColor = RED;
        } else if (player.idleTimer >= grace) {
            idleStatus = "STANDBY! Bocor -1 mV";
        } else {
            idleStatus = TextFormat("STANDBY %.1fs", grace - player.idleTimer);
        }
    }
    if (idleStatus) {
        int statusFontSize = 12;
        while (MeasureText(idleStatus, statusFontSize) > 190 && statusFontSize > 10) statusFontSize--;
        DrawText(idleStatus, energyX, 74, statusFontSize, idleStatusColor);
    }

    DrawText(TextFormat("Tegangan: %d mV", player.energy), energyX, 26, 20, WHITE);
    float maxE = (player.maxEnergy > 0) ? static_cast<float>(player.maxEnergy) : 120.0f;
    float energyRatio = static_cast<float>(player.energy) / maxE;
    if (energyRatio > 1.0f) energyRatio = 1.0f;
    if (energyRatio < 0.0f) energyRatio = 0.0f;
    DrawRectangle(energyX, 54, 190, 18, DARKGRAY);
    Color barCol = (energyRatio > 0.4f) ? LIME : (energyRatio > 0.2f ? YELLOW : RED);
    bool drainBlink = player.isIdleDraining && !player.godMode && idleDrainOn;
    if (drainBlink && (static_cast<int>(GetTime() * 6.0) % 2 == 0)) {
        barCol = Color{ 255, 110, 80, 255 };
    }
    DrawRectangle(energyX, 54, static_cast<int>(190 * energyRatio), 18, barCol);
    DrawRectangleLines(energyX, 54, 190, 18, drainBlink ? RED : WHITE);
    if (energyRatio <= 0.2f) {
        Color critCol = (static_cast<int>(GetTime() * 4.0) % 2 == 0) ? RED : YELLOW;
        const char* warning = "PERINGATAN: ENERGI <= 20%!";
        int warningFontSize = 11;
        while (MeasureText(warning, warningFontSize) > 190 && warningFontSize > 9) warningFontSize--;
        DrawText(warning, energyX, 90, warningFontSize, critCol);
    }

    int rightX = energyX + 215;
    if (isRandomMode && randomModeIdleDrain) {
        DrawText(TextFormat("Koin: %d  |  Skor: %d [A]", player.coins, player.score), rightX, 26, 20, GOLD);
    } else {
        DrawText(TextFormat("Koin: %d  |  Skor: %d", player.coins, player.score), rightX, 26, 20, GOLD);
    }
    DrawText(TextFormat("Gerbang [G]: %s", player.gateUnlocked ? "TERBUKA" : "TERKUNCI"), rightX, 54, 18, player.gateUnlocked ? LIME : RED);
    const char* controlsText = "WASD/Panah:Gerak | 1:Baterai 2:Shield 3:Magnet | P:Jeda";
    int controlsFontSize = 12;
    int controlsMaxWidth = energyX - 52;
    while (MeasureText(controlsText, controlsFontSize) > controlsMaxWidth && controlsFontSize > 10) controlsFontSize--;
    DrawText(controlsText, 40, 83, controlsFontSize, LIGHTGRAY);

    Rectangle buffBar = { 36, 101, SCREEN_WIDTH - 72.0f, 24 };
    DrawRectangleRounded(buffBar, 0.2f, 6, Color{ 16, 29, 39, 255 });
    DrawRectangleRoundedLines(buffBar, 0.2f, 6, Fade(SKYBLUE, 0.55f));

    DrawText(TextFormat("STOK: [1] Baterai %d | [2] Shield %d | [3] Magnet %d",
        player.stockBattery, player.stockShield, player.stockMagnet), 44, 105, 14, WHITE);
    DrawText(TextFormat("Motor Lv.%d | Bonus Koin Lv.%d", player.tierMotor, player.tierCoinBonus),
        470, 106, 13, GOLD);

    std::string activeBuffs = "AKTIF:";
    bool hasActiveBuff = false;
    if (player.godMode) {
        activeBuffs += TextFormat(" God Mode %.1fs", player.godModeTimer);
        hasActiveBuff = true;
    }
    if (player.hasOneHitShield) {
        activeBuffs += " Shield 1x";
        hasActiveBuff = true;
    }
    if (player.magnetTimer > 0.0f) {
        activeBuffs += TextFormat(" Magnet %.1fs", player.magnetTimer);
        hasActiveBuff = true;
    }
    if (!hasActiveBuff) activeBuffs += " -";
    int activeBuffWidth = MeasureText(activeBuffs.c_str(), 12);
    DrawText(activeBuffs.c_str(), SCREEN_WIDTH - 44 - activeBuffWidth, 107, 12,
        hasActiveBuff ? SKYBLUE : LIGHTGRAY);

    if (!statusMsg.empty() && statusAlpha > 0.0f) {
        DrawText(statusMsg.c_str(), 100, SCREEN_HEIGHT - 42, 18, Fade(YELLOW, statusAlpha));
    }
}

void drawMenuScreen(const RendererAssets& assets, int selectedSkin, const bool ownedSkins[JUMLAH_SKIN], int playerCoins, bool audioMuted, bool randomModeIdleDrain, float timeSec, int selectedIndex, bool inputEnabled, int& actionOut, int& skinOut, bool& toggleAudioOut) {
    actionOut = 0;
    skinOut = selectedSkin;
    toggleAudioOut = false;

    DrawText("MAZE-VOLT", 80, 60, 48, LIME);
    DrawText("Labirin Tegangan - Selamatkan Inti Processor", 82, 118, 20, LIGHTGRAY);

    // Identitas Pembuat (dipertahankan dari versi awal)
    DrawRectangleRounded({ 80, 160, 520, 110 }, 0.15f, 8, Fade(BLACK, 0.6f));
    DrawRectangleRoundedLines({ 80, 160, 520, 110 }, 0.15f, 8, SKYBLUE);
    DrawText("IDENTITAS PENGEMBANG:", 100, 174, 18, YELLOW);
    DrawText("Nama  : Muhammad Riswansyah", 100, 200, 18, WHITE);
    DrawText("NIM   : 2610819210009", 100, 224, 18, WHITE);
    DrawText("Prodi : S1 Rekayasa Elektro - ULM", 100, 248, 18, WHITE);

    // Preview Skin Aktif di kanan atas Menu Utama
    DrawRectangleRounded({ 700, 60, 280, 210 }, 0.12f, 8, Fade(DARKGREEN, 0.45f));
    DrawRectangleRoundedLines({ 700, 60, 280, 210 }, 0.12f, 8, LIME);
    DrawText("SKIN AKTIF", 785, 72, 16, LIME);
    int previewIdx = selectedSkin % JUMLAH_SKIN;
    if (assets.hasSkinTex[previewIdx]) {
        Texture2D tex = assets.skinTex[previewIdx];
        float bob = std::sin(timeSec * 3.0f) * 4.0f;
        float glow = 54.0f + std::sin(timeSec * 5.0f) * 5.0f;
        DrawCircleLines(840, static_cast<int>(150.0f + bob), glow, Fade(LIME, 0.6f));
        float rot = (previewIdx == 2 || previewIdx == 4) ? std::sin(timeSec * 2.5f) * 12.0f : 0.0f;
        DrawTexturePro(tex,
            { 0, 0, static_cast<float>(tex.width), static_cast<float>(tex.height) },
            { 840.0f, 150.0f + bob, 96.0f, 96.0f },
            { 48.0f, 48.0f }, rot, WHITE);
    }
    DrawText(skinNames[previewIdx].c_str(), 745, 232, 18, WHITE);

    // Tombol Menu
    bool c1 = false, c2 = false, c3 = false, c4 = false, c5 = false, cStore = false;
    drawUiButton({ 80, 300, 320, 48 }, "MULAI CAMPAIGN (STORY)", DARKGREEN, GREEN, c1);
    drawUiButton({ 80, 358, 320, 48 }, "MODE LABIRIN ACAK", DARKBLUE, BLUE, c2);
    drawUiButton({ 80, 416, 320, 48 }, TextFormat("ELECTRO STORE [S] (%d Koin)", playerCoins), Color{ 120, 80, 10, 255 }, GOLD, cStore);
    drawUiButton({ 80, 474, 320, 44 }, TextFormat("SKIN: %s", skinNames[selectedSkin].c_str()), DARKPURPLE, PURPLE, c3);
    drawUiButton({ 80, 528, 320, 44 }, audioMuted ? "AUDIO: MATI (KLIK)" : "AUDIO: AKTIF (KLIK)", DARKGRAY, GRAY, c4);
    drawUiButton({ 80, 582, 320, 44 }, "KELUAR", MAROON, RED, c5);
    (void)randomModeIdleDrain;

    if (inputEnabled) {
        if (c1) actionOut = 1;
        if (c2) actionOut = 2;
        if (cStore) actionOut = 4;
        if (c3) {
            int nextSkin = selectedSkin;
            for (int step = 1; step <= JUMLAH_SKIN; step++) {
                int candidate = (selectedSkin + step) % JUMLAH_SKIN;
                if (ownedSkins[candidate]) {
                    nextSkin = candidate;
                    break;
                }
            }
            skinOut = nextSkin;
        }
        if (c4) toggleAudioOut = true;
        if (c5) actionOut = 3;
    }

    // Indikator navigasi keyboard menu utama
    Rectangle focusRect = { 80, 300, 320, 48 };
    if (selectedIndex == 1) focusRect = { 80, 358, 320, 48 };
    else if (selectedIndex == 2) focusRect = { 80, 416, 320, 48 };
    else if (selectedIndex == 3) focusRect = { 80, 474, 320, 44 };
    else if (selectedIndex == 4) focusRect = { 80, 528, 320, 44 };
    else if (selectedIndex == 5) focusRect = { 80, 582, 320, 44 };
    if (inputEnabled) {
        Rectangle focusRing = { focusRect.x - 3, focusRect.y - 3, focusRect.width + 6, focusRect.height + 6 };
        DrawRectangleRoundedLines(focusRing, 0.25f, 8, SKYBLUE);
        DrawText("PANAH ATAS/BAWAH: Pilih | ENTER: Konfirmasi | ESC: Keluar", 80, 642, 14, LIGHTGRAY);
    }

    // Papan High Score (Array 1D highScores[5])
    DrawRectangleRounded({ 660, 310, 360, 312 }, 0.1f, 8, Fade(BLACK, 0.65f));
    DrawRectangleRoundedLines({ 660, 310, 360, 312 }, 0.1f, 8, GOLD);
    DrawText("TOP 5 HIGH SCORES", 730, 330, 22, GOLD);
    for (int i = 0; i < JUMLAH_HIGHSCORE; i++) {
        DrawText(TextFormat("%d.  %d pts", i + 1, highScores[i]), 710, 375 + i * 42, 20, (i == 0) ? YELLOW : WHITE);
    }
}

int drawRandomModePopup(int& focusIdx) {
    if (focusIdx < 0 || focusIdx > 1) focusIdx = 0;

    float panelW = 620.0f;
    float panelH = 380.0f;
    float panelX = (SCREEN_WIDTH - panelW) * 0.5f;
    float panelY = (SCREEN_HEIGHT - panelH) * 0.5f;
    Rectangle panelRect = { panelX, panelY, panelW, panelH };
    Rectangle offRect = { panelX + 75.0f, panelY + 130.0f, 220.0f, 58.0f };
    Rectangle onRect = { panelX + 325.0f, panelY + 130.0f, 220.0f, 58.0f };
    Rectangle cancelRect = { panelX + (panelW - 160.0f) * 0.5f, panelY + 240.0f, 160.0f, 40.0f };

    Vector2 mouse = GetMousePosition();
    bool offHover = CheckCollisionPointRec(mouse, offRect);
    bool onHover = CheckCollisionPointRec(mouse, onRect);
    if (offHover) focusIdx = 0;
    else if (onHover) focusIdx = 1;

    int result = 0;
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && !CheckCollisionPointRec(mouse, panelRect)) {
        result = -1;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        result = -1;
    } else if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) || IsKeyPressed(KEY_RIGHT) ||
               IsKeyPressed(KEY_D) || IsKeyPressed(KEY_TAB)) {
        focusIdx = 1 - focusIdx;
    } else if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        result = (focusIdx == 0) ? 1 : 2;
    }

    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.78f));
    DrawRectangleRounded(panelRect, 0.06f, 8, Color{ 16, 30, 46, 255 });
    DrawRectangleRoundedLines(panelRect, 0.06f, 8, GOLD);

    const char* title = "MODE LABIRIN ACAK";
    int titleSize = 30;
    while (MeasureText(title, titleSize) > static_cast<int>(panelW) - 60 && titleSize > 18) titleSize--;
    DrawText(title, static_cast<int>(panelX + (panelW - MeasureText(title, titleSize)) * 0.5f),
        static_cast<int>(panelY + 26), titleSize, GOLD);

    const char* subtitle = "Pilih aturan Idle Energy Drain:";
    int subSize = 19;
    while (MeasureText(subtitle, subSize) > static_cast<int>(panelW) - 60 && subSize > 14) subSize--;
    DrawText(subtitle, static_cast<int>(panelX + (panelW - MeasureText(subtitle, subSize)) * 0.5f),
        static_cast<int>(panelY + 80), subSize, WHITE);

    bool offClick = false, onClick = false, cancelClick = false;
    Color offBase = (focusIdx == 0) ? DARKGREEN : DARKGRAY;
    Color offHoverCol = (focusIdx == 0) ? GREEN : GRAY;
    Color onBase = (focusIdx == 1) ? MAROON : DARKGRAY;
    Color onHoverCol = (focusIdx == 1) ? RED : GRAY;
    drawUiButton(offRect, "DRAIN OFF (SANTAI)", offBase, offHoverCol, offClick);
    drawUiButton(onRect, "DRAIN ON (MENANTANG)", onBase, onHoverCol, onClick);
    Rectangle focusRect = (focusIdx == 0) ? offRect : onRect;
    Rectangle focusRing = { focusRect.x - 2, focusRect.y - 2, focusRect.width + 4, focusRect.height + 4 };
    DrawRectangleRoundedLines(focusRing, 0.25f, 8, SKYBLUE);

    const char* offInfo = "Latihan | Non-Top 5";
    int offInfoSize = 13;
    while (MeasureText(offInfo, offInfoSize) > static_cast<int>(offRect.width) - 10 && offInfoSize > 10) offInfoSize--;
    DrawText(offInfo, static_cast<int>(offRect.x + (offRect.width - MeasureText(offInfo, offInfoSize)) * 0.5f),
        static_cast<int>(offRect.y + offRect.height + 6), offInfoSize, LIGHTGRAY);

    const char* onInfo = "Drain Medium | Tag [A]";
    int onInfoSize = 13;
    while (MeasureText(onInfo, onInfoSize) > static_cast<int>(onRect.width) - 10 && onInfoSize > 10) onInfoSize--;
    DrawText(onInfo, static_cast<int>(onRect.x + (onRect.width - MeasureText(onInfo, onInfoSize)) * 0.5f),
        static_cast<int>(onRect.y + onRect.height + 6), onInfoSize, LIGHTGRAY);

    drawUiButton(cancelRect, "BATAL [ESC]", DARKGRAY, GRAY, cancelClick);
    DrawText("Kiri/Kanan atau Tab: pilih | Enter: konfirmasi", static_cast<int>(panelX + 120.0f),
        static_cast<int>(panelY + 302.0f), 14, LIGHTGRAY);

    if (offClick) result = 1;
    if (onClick) result = 2;
    if (cancelClick) result = -1;
    return result;
}

void drawStoryDialogScreen(const StoryChapter& chapter, int visibleChars, bool isEnding, const Player& player, float timeSec, bool& nextClicked) {
    nextClicked = false;
    DrawRectangleRounded({ 110, 120, SCREEN_WIDTH - 220.0f, 460 }, 0.08f, 8, Fade(BLACK, 0.82f));
    DrawRectangleRoundedLines({ 110, 120, SCREEN_WIDTH - 220.0f, 460 }, 0.08f, 8, isEnding ? GOLD : SKYBLUE);

    if (isEnding) {
        DrawText("MAZE-VOLT: SISTEM PCB STABIL!", 160, 160, 34, GOLD);
        DrawText(TextFormat("Skor Akhir: %d  |  Sisa Tegangan: %d mV", player.score, player.energy), 160, 212, 22, LIME);
        DrawText(TextFormat("Langkah: %d  |  Waktu Bermain: %.1f detik", player.steps, player.totalPlayTime), 160, 246, 20, WHITE);
        DrawText("Selamat! Paket elektron berhasil melewati seluruh sektor sirkuit\ndan menstabilkan Inti IC Processor tanpa korsleting fatal.", 160, 300, 20, WHITE);
    } else {
        DrawText(chapter.title.c_str(), 150, 155, 30, YELLOW);
        DrawText(chapter.subtitle.c_str(), 150, 198, 20, SKYBLUE);

        std::string partial = chapter.dialogText.substr(0, static_cast<size_t>(visibleChars));
        DrawText(partial.c_str(), 150, 255, 21, WHITE);
    }

    bool textDone = isEnding || (visibleChars >= static_cast<int>(chapter.dialogText.size()));
    float blink = std::sin(timeSec * 5.0f);
    Color btnCol = (blink > 0) ? DARKGREEN : GREEN;
    const char* btnLabel = isEnding ? "KEMBALI KE MENU" : (textDone ? "LANJUTKAN" : "TAMPILKAN SEMUA");
    drawUiButton({ SCREEN_WIDTH / 2.0f - 140, 480, 280, 50 }, btnLabel, btnCol, LIME, nextClicked);
    const char* hint = textDone ? "[ENTER / SPASI / KLIK: Lanjutkan]" : "[ENTER / SPASI / KLIK: Tampilkan Semua Teks]";
    DrawText(hint, SCREEN_WIDTH / 2 - MeasureText(hint, 16) / 2, 542, 16, LIGHTGRAY);
}

static void drawStoreItemPreview(const StoreItem& it, const RendererAssets& assets, float x, float y, float size, float timeSec) {
    Rectangle box = { x, y, size, size };
    DrawRectangleRounded(box, 0.2f, 6, Color{ 14, 20, 28, 255 });
    DrawRectangleRoundedLines(box, 0.2f, 6, Color{ 50, 72, 94, 255 });

    float cx = x + size * 0.5f;
    float cy = y + size * 0.5f;

    if (it.id >= 10 && it.id < 10 + JUMLAH_SKIN) {
        int sIdx = it.id - 10;
        if (assets.hasSkinTex[sIdx]) {
            Texture2D tex = assets.skinTex[sIdx];
            float pulse = 1.0f + 0.06f * sinf(timeSec * 5.0f + sIdx);
            float drawSz = (size - 12.0f) * pulse;
            Rectangle src = { 0, 0, static_cast<float>(tex.width), static_cast<float>(tex.height) };
            Rectangle dst = { cx - drawSz * 0.5f, cy - drawSz * 0.5f, drawSz, drawSz };
            DrawTexturePro(tex, src, dst, { 0, 0 }, 0.0f, WHITE);
        } else {
            Color skinCols[JUMLAH_SKIN] = { SKYBLUE, GOLD, MAGENTA, VIOLET, RED };
            DrawCircle(static_cast<int>(cx), static_cast<int>(cy), 18.0f, skinCols[sIdx % JUMLAH_SKIN]);
        }
        return;
    }

    switch (it.id) {
        case 0: // +25 mV
            DrawRectangleRounded({ cx - 12, cy - 16, 24, 34 }, 0.2f, 4, DARKGREEN);
            DrawRectangle(static_cast<int>(cx - 6), static_cast<int>(cy - 21), 12, 5, LIGHTGRAY);
            DrawRectangle(static_cast<int>(cx - 8), static_cast<int>(cy - 10), 16, 22, LIME);
            DrawText("+", static_cast<int>(cx - 5), static_cast<int>(cy - 8), 18, DARKGREEN);
            break;
        case 1: // Kunci Gerbang [G]
            DrawCircleLines(static_cast<int>(cx - 8), static_cast<int>(cy), 9.0f, GOLD);
            DrawRectangle(static_cast<int>(cx), static_cast<int>(cy - 3), 18, 6, GOLD);
            DrawRectangle(static_cast<int>(cx + 12), static_cast<int>(cy + 3), 4, 6, GOLD);
            break;
        case 2: // Shield God-Mode
            DrawPoly({ cx, cy }, 6, 20.0f, 0.0f, Fade(MAGENTA, 0.35f));
            DrawPolyLines({ cx, cy }, 6, 20.0f, 0.0f, MAGENTA);
            DrawText("G", static_cast<int>(cx - 6), static_cast<int>(cy - 9), 18, WHITE);
            break;
        case 3: // Upgrade Baterai (bertingkat)
            DrawRectangleRoundedLines({ cx - 14, cy - 18, 28, 36 }, 0.15f, 4, LIME);
            DrawRectangle(static_cast<int>(cx - 6), static_cast<int>(cy - 22), 12, 4, LIME);
            DrawRectangle(static_cast<int>(cx - 10), static_cast<int>(cy + 6), 20, 8, LIME);
            DrawRectangle(static_cast<int>(cx - 10), static_cast<int>(cy - 4), 20, 8, GREEN);
            DrawRectangle(static_cast<int>(cx - 10), static_cast<int>(cy - 14), 20, 8, YELLOW);
            break;
        case 4: // Upgrade Efisiensi Motor (petir)
            DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), 20.0f, SKYBLUE);
            DrawTriangle({ cx + 2, cy - 16 }, { cx - 10, cy + 2 }, { cx + 1, cy + 2 }, GOLD);
            DrawTriangle({ cx - 1, cy - 2 }, { cx + 10, cy - 2 }, { cx - 2, cy + 16 }, GOLD);
            break;
        case 5: // Upgrade Bonus Koin (koin bertumpuk)
            DrawEllipse(static_cast<int>(cx), static_cast<int>(cy + 10), 16, 7, ORANGE);
            DrawEllipse(static_cast<int>(cx), static_cast<int>(cy + 2), 16, 7, GOLD);
            DrawEllipse(static_cast<int>(cx), static_cast<int>(cy - 6), 16, 7, YELLOW);
            DrawText("$", static_cast<int>(cx - 5), static_cast<int>(cy - 15), 16, ORANGE);
            break;
        case 6: // Kapsul Battery Recharge
            DrawRectangleRounded({ cx - 16, cy - 10, 32, 20 }, 0.8f, 8, SKYBLUE);
            DrawRectangleRounded({ cx - 16, cy - 10, 16, 20 }, 0.8f, 8, GREEN);
            DrawRectangleRoundedLines({ cx - 16, cy - 10, 32, 20 }, 0.8f, 8, WHITE);
            break;
        case 7: // Perisai Overclock Shield
            DrawPoly({ cx, cy }, 6, 20.0f, 30.0f, Fade(SKYBLUE, 0.3f));
            DrawPolyLines({ cx, cy }, 6, 20.0f, 30.0f, SKYBLUE);
            DrawCircle(static_cast<int>(cx), static_cast<int>(cy), 7.0f, WHITE);
            break;
        case 8: // Volt Magnet
            DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy + 2), 15.0f, RED);
            DrawRectangle(static_cast<int>(cx - 17), static_cast<int>(cy - 14), 8, 16, RED);
            DrawRectangle(static_cast<int>(cx + 9), static_cast<int>(cy - 14), 8, 16, RED);
            DrawRectangle(static_cast<int>(cx - 17), static_cast<int>(cy - 14), 8, 5, LIGHTGRAY);
            DrawRectangle(static_cast<int>(cx + 9), static_cast<int>(cy - 14), 8, 5, LIGHTGRAY);
            break;
        case 9: // Mystery Box
        default:
            DrawRectangleRounded({ cx - 18, cy - 18, 36, 36 }, 0.2f, 4, Color{ 90, 40, 140, 255 });
            DrawRectangleRoundedLines({ cx - 18, cy - 18, 36, 36 }, 0.2f, 4, GOLD);
            DrawText("?", static_cast<int>(cx - 7), static_cast<int>(cy - 12), 26, GOLD);
            break;
    }
}

bool drawStoreScreen(const Player& player, const RendererAssets& assets, bool fromMenu, float timeSec, std::string& searchQuery, bool& isSearchFocused, StoreSortMode& sortMode, int& buyChoiceOut, bool& closeOut, bool resetScroll) {
    (void)timeSec;
    buyChoiceOut = -1;
    closeOut = false;
    bool escUsed = false;

    static float storeScrollY = 0.0f;
    if (resetScroll) storeScrollY = 0.0f;
    static float backspaceDelayTimer = 0.0f;
    static float backspaceRepeatTimer = 0.0f;

    float panelW = 940.0f;
    float panelH = 630.0f;
    float panelX = (SCREEN_WIDTH - panelW) * 0.5f;
    float panelY = (SCREEN_HEIGHT - panelH) * 0.5f;
    float row2Y = panelY + 72;

    Rectangle searchBoxRect = { panelX + 28, row2Y, 410, 38 };
    Rectangle clearBtnRect  = { searchBoxRect.x + searchBoxRect.width - 34, searchBoxRect.y + 4, 28, 30 };

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        Vector2 mp = GetMousePosition();
        if (!searchQuery.empty() && CheckCollisionPointRec(mp, clearBtnRect)) {
            searchQuery.clear();
            storeScrollY = 0.0f;
            isSearchFocused = true;
        } else if (CheckCollisionPointRec(mp, searchBoxRect)) {
            isSearchFocused = true;
        } else {
            isSearchFocused = false;
        }
    }

    if (isSearchFocused) {
        if (IsKeyPressed(KEY_ESCAPE)) {
            isSearchFocused = false;
            escUsed = true;
        } else if (IsKeyPressed(KEY_ENTER)) {
            isSearchFocused = false;
        } else {
            int key = GetCharPressed();
            while (key > 0) {
                if ((key >= 32) && (key <= 125) && searchQuery.length() < 24) {
                    searchQuery += static_cast<char>(key);
                    storeScrollY = 0.0f;
                }
                key = GetCharPressed();
            }

            float dt = GetFrameTime();
            if (IsKeyPressed(KEY_BACKSPACE)) {
                if (!searchQuery.empty()) {
                    searchQuery.pop_back();
                    storeScrollY = 0.0f;
                }
                backspaceDelayTimer = 0.30f;
                backspaceRepeatTimer = 0.0f;
            } else if (IsKeyDown(KEY_BACKSPACE)) {
                if (backspaceDelayTimer > 0.0f) {
                    backspaceDelayTimer -= dt;
                } else {
                    backspaceRepeatTimer -= dt;
                    if (backspaceRepeatTimer <= 0.0f) {
                        if (!searchQuery.empty()) {
                            searchQuery.pop_back();
                            storeScrollY = 0.0f;
                        }
                        backspaceRepeatTimer = 0.05f;
                    }
                }
            } else {
                backspaceDelayTimer = 0.0f;
                backspaceRepeatTimer = 0.0f;
            }
        }
    } else {
        while (GetCharPressed() > 0) {}
        backspaceDelayTimer = 0.0f;
        backspaceRepeatTimer = 0.0f;
    }

    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.82f));
    DrawRectangleRounded({ panelX, panelY, panelW, panelH }, 0.05f, 8, Color{ 16, 24, 34, 255 });
    DrawRectangleRoundedLines({ panelX, panelY, panelW, panelH }, 0.05f, 8, GOLD);

    // Baris Atas: Judul + Badge Saldo Koin + Tombol Kembali (ESC)
    DrawText("ELECTRO COMPONENT STORE", static_cast<int>(panelX + 28), static_cast<int>(panelY + 24), 26, GOLD);
    DrawRectangleRounded({ panelX + 465, panelY + 18, 260, 38 }, 0.25f, 6, Color{ 38, 32, 12, 255 });
    DrawRectangleRoundedLines({ panelX + 465, panelY + 18, 260, 38 }, 0.25f, 6, GOLD);
    DrawText(TextFormat("Saldo: %d Koin", player.coins), static_cast<int>(panelX + 485), static_cast<int>(panelY + 27), 20, GOLD);

    bool bClose = false;
    drawUiButton({ panelX + panelW - 185, panelY + 18, 160, 38 }, "KEMBALI (ESC)", MAROON, RED, bClose);
    if (bClose) closeOut = true;

    // Baris Kedua: Search di kiri + 4 Tombol Sortir sejajar rapi di kanan
    DrawRectangleRounded(searchBoxRect, 0.2f, 6, isSearchFocused ? Color{ 32, 48, 64, 255 } : Color{ 28, 40, 52, 255 });
    DrawRectangleRoundedLines(searchBoxRect, 0.2f, 6, isSearchFocused ? GOLD : SKYBLUE);
    if (searchQuery.empty() && !isSearchFocused) {
        DrawText("Klik untuk cari item...", static_cast<int>(searchBoxRect.x + 14), static_cast<int>(row2Y + 9), 18, GRAY);
    } else {
        const char* cursor = isSearchFocused ? "_" : "";
        DrawText(TextFormat("Cari: %s%s", searchQuery.c_str(), cursor), static_cast<int>(searchBoxRect.x + 14), static_cast<int>(row2Y + 9), 18, WHITE);
    }
    if (!searchQuery.empty()) {
        bool hoverClear = CheckCollisionPointRec(GetMousePosition(), clearBtnRect);
        DrawRectangleRounded(clearBtnRect, 0.25f, 4, hoverClear ? RED : MAROON);
        DrawText("X", static_cast<int>(clearBtnRect.x + 8), static_cast<int>(clearBtnRect.y + 6), 18, WHITE);
    }

    bool sDef = false, sAsc = false, sDesc = false, sName = false;
    float sortX = panelX + 455;
    drawUiButton({ sortX,       row2Y, 105, 38 }, "Default",  (sortMode == StoreSortMode::DEFAULT)    ? DARKBLUE : DARKGRAY, BLUE, sDef);
    drawUiButton({ sortX + 115, row2Y, 110, 38 }, "Termurah", (sortMode == StoreSortMode::PRICE_ASC)  ? DARKBLUE : DARKGRAY, BLUE, sAsc);
    drawUiButton({ sortX + 235, row2Y, 115, 38 }, "Termahal", (sortMode == StoreSortMode::PRICE_DESC) ? DARKBLUE : DARKGRAY, BLUE, sDesc);
    drawUiButton({ sortX + 360, row2Y, 95,  38 }, "A-Z",      (sortMode == StoreSortMode::NAME_AZ)    ? DARKBLUE : DARKGRAY, BLUE, sName);
    if (sDef)  sortMode = StoreSortMode::DEFAULT;
    if (sAsc)  sortMode = StoreSortMode::PRICE_ASC;
    if (sDesc) sortMode = StoreSortMode::PRICE_DESC;
    if (sName) sortMode = StoreSortMode::NAME_AZ;

    // Proses Searching & Sorting katalog
    StoreItem catalog[JUMLAH_STORE_ITEM];
    StoreItem filtered[JUMLAH_STORE_ITEM];
    int totalCount = 0;
    int filteredCount = 0;
    getStoreCatalog(player, catalog, totalCount);
    linearSearchStore(catalog, totalCount, searchQuery, filtered, filteredCount);
    sortStoreItems(filtered, filteredCount, sortMode);

    // Area Utama: Grid Kartu 2 Kolom + Scroll Mouse Wheel
    float gridX = panelX + 28;
    float gridY = panelY + 128;
    float gridW = panelW - 56;
    float gridH = panelH - 150;
    float cardW = (gridW - 20.0f) * 0.5f;
    float cardH = 104.0f;
    float gapY = 14.0f;

    int totalRows = (filteredCount + 1) / 2;
    float contentH = totalRows * (cardH + gapY);
    float maxScroll = (contentH > gridH) ? (contentH - gridH) : 0.0f;
    storeScrollY -= GetMouseWheelMove() * 28.0f;
    if (storeScrollY < 0.0f) storeScrollY = 0.0f;
    if (storeScrollY > maxScroll) storeScrollY = maxScroll;

    BeginScissorMode(static_cast<int>(gridX), static_cast<int>(gridY), static_cast<int>(gridW), static_cast<int>(gridH));
    if (filteredCount == 0) {
        DrawText("Item tidak ditemukan! Tekan Backspace untuk hapus pencarian.", static_cast<int>(gridX + 130), static_cast<int>(gridY + 140), 18, ORANGE);
    } else {
        for (int i = 0; i < filteredCount; i++) {
            int col = i % 2;
            int row = i / 2;
            float cx = gridX + col * (cardW + 20.0f);
            float cy = gridY + row * (cardH + gapY) - storeScrollY;
            const StoreItem& it = filtered[i];

            bool isUpgrade = (it.id >= 3 && it.id <= 5);
            Color badgeCol = isUpgrade ? PURPLE : (it.isConsumable ? SKYBLUE : GREEN);
            const char* badgeTxt = isUpgrade ? "UPGRADE" : (it.isConsumable ? "CONSUMABLE" : "INSTANT");
            bool isMaxTier = (it.id == 3 && player.tierBattery >= 5) ||
                             (it.id == 4 && player.tierMotor >= 5) ||
                             (it.id == 5 && player.tierCoinBonus >= 5);
            bool energyBlocked = (it.id == 0 && player.energy >= player.maxEnergy);

            bool unavailable = (fromMenu && it.id >= 0 && it.id <= 2);
            Rectangle cardRect = { cx, cy, cardW, cardH };
            Vector2 mPos = GetMousePosition();
            bool hover = !unavailable && CheckCollisionPointRec(mPos, cardRect) && mPos.y >= gridY && mPos.y <= gridY + gridH;
            Color bgCol = unavailable ? Color{ 18, 22, 28, 255 } : (hover ? Color{ 34, 52, 70, 255 } : Color{ 24, 36, 48, 255 });
            DrawRectangleRounded(cardRect, 0.12f, 6, bgCol);
            DrawRectangleRoundedLines(cardRect, 0.12f, 6, hover ? GOLD : DARKGRAY);

            // Preview ikon/sprite di sisi kiri kartu
            drawStoreItemPreview(it, assets, cx + 10, cy + 20, 64.0f, timeSec);

            float textX = cx + 84.0f;

            // Badge kategori
            DrawRectangleRounded({ textX, cy + 10, 105, 22 }, 0.3f, 4, Fade(badgeCol, 0.25f));
            DrawText(badgeTxt, static_cast<int>(textX + 8), static_cast<int>(cy + 14), 13, badgeCol);

            // Harga di kanan atas kartu / badge MAX
            if (isMaxTier) {
                DrawRectangleRounded({ cx + cardW - 72, cy + 8, 62, 24 }, 0.3f, 4, Fade(RED, 0.35f));
                DrawText("MAX", static_cast<int>(cx + cardW - 56), static_cast<int>(cy + 12), 16, RED);
            } else {
                DrawText(TextFormat("%d Koin", it.price), static_cast<int>(cx + cardW - 92), static_cast<int>(cy + 12), 18, GOLD);
                if (!unavailable && energyBlocked) {
                    DrawText("Energi PENUH", static_cast<int>(cx + cardW - 120), static_cast<int>(cy + 34), 12, RED);
                } else if (!unavailable && it.price > player.coins) {
                    DrawText(TextFormat("Kurang %d koin", it.price - player.coins),
                        static_cast<int>(cx + cardW - 120), static_cast<int>(cy + 34), 12, RED);
                }
            }

            // Nama & Deskripsi
            DrawText(it.name.c_str(), static_cast<int>(textX), static_cast<int>(cy + 40), 17, WHITE);
            DrawText(it.description.c_str(), static_cast<int>(textX), static_cast<int>(cy + 65), 13, LIGHTGRAY);

            // Stok / Tier di kanan bawah kartu
            if (unavailable) DrawText("Tidak tersedia", static_cast<int>(cx + cardW - 115), static_cast<int>(cy + 74), 14, RED);
            else if (it.id == 6) DrawText(TextFormat("Stok: %d", player.stockBattery), static_cast<int>(cx + cardW - 85), static_cast<int>(cy + 74), 15, SKYBLUE);
            else if (it.id == 7) DrawText(TextFormat("Stok: %d", player.stockShield), static_cast<int>(cx + cardW - 85), static_cast<int>(cy + 74), 15, SKYBLUE);
            else if (it.id == 8) DrawText(TextFormat("Stok: %d", player.stockMagnet), static_cast<int>(cx + cardW - 85), static_cast<int>(cy + 74), 15, SKYBLUE);
            else if (isUpgrade) DrawText("Permanen", static_cast<int>(cx + cardW - 85), static_cast<int>(cy + 74), 14, VIOLET);

            if (hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                buyChoiceOut = it.id;
            }
        }
    }
    EndScissorMode();

    // Scrollbar vertikal saat konten melebihi area grid
    if (maxScroll > 0.0f) {
        float barX = gridX + gridW + 6.0f;
        float barW = 8.0f;
        DrawRectangleRounded({ barX, gridY, barW, gridH }, 0.5f, 6, Color{ 30, 42, 56, 255 });
        float thumbH = gridH * (gridH / contentH);
        if (thumbH < 28.0f) thumbH = 28.0f;
        float thumbY = gridY + (storeScrollY / maxScroll) * (gridH - thumbH);
        DrawRectangleRounded({ barX, thumbY, barW, thumbH }, 0.5f, 6, GOLD);
    }
    return escUsed;
}

void drawPauseOverlay(bool& resumeOut, bool& menuOut) {
    resumeOut = false;
    menuOut = false;
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.7f));
    DrawText("PERMAINAN DIJEDA", SCREEN_WIDTH / 2 - 145, 230, 32, YELLOW);
    drawUiButton({ SCREEN_WIDTH / 2.0f - 130, 300, 260, 50 }, "LANJUTKAN", DARKGREEN, GREEN, resumeOut);
    drawUiButton({ SCREEN_WIDTH / 2.0f - 130, 370, 260, 50 }, "MENU UTAMA", MAROON, RED, menuOut);
}

void drawGameOverOverlay(const Player& player, bool& retryOut, bool& menuOut) {
    retryOut = false;
    menuOut = false;
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.8f));
    DrawText("TEGANGAN HABIS (GAME OVER)", SCREEN_WIDTH / 2 - 220, 170, 32, RED);
    DrawText(TextFormat("Penyebab: %s", player.gameOverReason.c_str()), SCREEN_WIDTH / 2 - 180, 220, 22, ORANGE);
    char levelLabel[32];
    if (player.gameOverRandom) snprintf(levelLabel, sizeof(levelLabel), "Mode Acak");
    else snprintf(levelLabel, sizeof(levelLabel), "%d/%d", player.gameOverLevel, JUMLAH_LEVEL);
    DrawText(TextFormat("Level: %s  |  Skor Akhir: %d", levelLabel, player.score),
        SCREEN_WIDTH / 2 - 180, 254, 21, GOLD);
    if (player.gameOverRank <= JUMLAH_HIGHSCORE) {
        DrawText(TextFormat("Peringkat Skor: #%d (Top 5 Story)", player.gameOverRank), SCREEN_WIDTH / 2 - 180, 288, 20, LIME);
    } else {
        DrawText("Peringkat Skor: Di luar Top 5 Story", SCREEN_WIDTH / 2 - 180, 288, 20, LIGHTGRAY);
    }
    DrawText("Info: Retry = 60 mV", SCREEN_WIDTH / 2 - 180, 462, 18, SKYBLUE);
    drawUiButton({ SCREEN_WIDTH / 2.0f - 130, 340, 260, 50 }, "COBA LAGI", DARKGREEN, GREEN, retryOut);
    drawUiButton({ SCREEN_WIDTH / 2.0f - 130, 400, 260, 50 }, "MENU UTAMA", MAROON, RED, menuOut);
}
