#include "GameRenderer.h"
#include "LevelData.h"
#include <cmath>
#include <cstdio>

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
}

void unloadRendererAssets(RendererAssets& assets) {
    if (assets.hasLogo) UnloadTexture(assets.logoTex);
    if (assets.hasHud) UnloadTexture(assets.hudTex);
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

void drawPcbBoard(const ThemePalette& theme, const Player& player, float timeSec) {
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

    Color skinColors[JUMLAH_SKIN] = { SKYBLUE, GOLD, VIOLET };
    Color pColor = skinColors[player.activeSkinIndex % JUMLAH_SKIN];
    if (player.hitFlashTimer > 0.0f) pColor = RED;

    float pulse = 13.0f + std::sin(player.animTimer * 8.0f) * 1.5f;
    if (player.godMode) {
        DrawCircleLines(static_cast<int>(drawX), static_cast<int>(drawY), pulse + 5.0f, LIME);
    }
    DrawCircle(static_cast<int>(drawX), static_cast<int>(drawY), pulse, pColor);
    DrawCircleLines(static_cast<int>(drawX), static_cast<int>(drawY), pulse, WHITE);
    DrawText("@", static_cast<int>(drawX - 6), static_cast<int>(drawY - 8), 16, BLACK);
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

void drawGameplayHud(const Player& player, int currentLevel, bool isRandomMode, const ThemePalette& theme, const std::string& statusMsg) {
    DrawRectangleRounded({ 20, 15, SCREEN_WIDTH - 40.0f, 105 }, 0.15f, 8, Fade(BLACK, 0.65f));
    DrawRectangleRoundedLines({ 20, 15, SCREEN_WIDTH - 40.0f, 105 }, 0.15f, 8, theme.accentColor);

    const char* modeLabel = isRandomMode ? "MODE: LABIRIN ACAK" : TextFormat("LEVEL %d / %d (BABAK %d)", currentLevel + 1, JUMLAH_LEVEL, getChapterForLevel(currentLevel) + 1);
    DrawText(modeLabel, 40, 26, 22, theme.accentColor);
    DrawText(TextFormat("Skin: %s", player.skinName.c_str()), 40, 54, 16, LIGHTGRAY);

    // Bar Energi (mV)
    DrawText(TextFormat("Tegangan: %d mV", player.energy), 360, 26, 20, WHITE);
    float energyRatio = static_cast<float>(player.energy) / 120.0f;
    if (energyRatio > 1.0f) energyRatio = 1.0f;
    if (energyRatio < 0.0f) energyRatio = 0.0f;
    DrawRectangle(360, 54, 200, 18, DARKGRAY);
    Color barCol = (player.energy > 40) ? LIME : (player.energy > 20 ? YELLOW : RED);
    DrawRectangle(360, 54, static_cast<int>(200 * energyRatio), 18, barCol);
    DrawRectangleLines(360, 54, 200, 18, WHITE);

    DrawText(TextFormat("Koin: %d  |  Skor: %d", player.coins, player.score), 600, 26, 20, GOLD);
    DrawText(TextFormat("Gerbang [G]: %s", player.gateUnlocked ? "TERBUKA" : "TERKUNCI"), 600, 54, 18, player.gateUnlocked ? LIME : RED);
    DrawText("Kontrol: WASD/Panah = Gerak | Spasi = Lompat | B = Store | P = Pause", 40, 86, 16, GRAY);

    if (!statusMsg.empty()) {
        DrawText(statusMsg.c_str(), 100, SCREEN_HEIGHT - 42, 18, YELLOW);
    }
}

void drawMenuScreen(const RendererAssets& assets, int selectedSkin, bool audioMuted, float timeSec, int& actionOut, int& skinOut, bool& toggleAudioOut) {
    actionOut = 0;
    skinOut = selectedSkin;
    toggleAudioOut = false;

    DrawText("PCB CIRCUIT RUNNER", 80, 60, 48, LIME);
    DrawText("Edisi Multimedia Raylib - Penyelamatan Sistem Kontrol", 82, 118, 20, LIGHTGRAY);

    // Identitas Pembuat (dipertahankan dari versi awal)
    DrawRectangleRounded({ 80, 160, 520, 110 }, 0.15f, 8, Fade(BLACK, 0.6f));
    DrawRectangleRoundedLines({ 80, 160, 520, 110 }, 0.15f, 8, SKYBLUE);
    DrawText("IDENTITAS PENGEMBANG:", 100, 174, 18, YELLOW);
    DrawText("Nama  : Muhammad Riswansyah", 100, 200, 18, WHITE);
    DrawText("NIM   : 2610819210009", 100, 224, 18, WHITE);
    DrawText("Prodi : S1 Rekayasa Elektro - ULM", 100, 248, 18, WHITE);

    // Logo opsional atau ilustrasi prosedural
    if (assets.hasLogo) {
        DrawTexturePro(assets.logoTex,
            { 0, 0, static_cast<float>(assets.logoTex.width), static_cast<float>(assets.logoTex.height) },
            { 700, 60, 280, 210 }, { 0, 0 }, 0.0f, WHITE);
    } else {
        DrawRectangleRounded({ 700, 60, 280, 210 }, 0.12f, 8, Fade(DARKGREEN, 0.5f));
        DrawRectangleRoundedLines({ 700, 60, 280, 210 }, 0.12f, 8, LIME);
        float pulse = 42.0f + std::sin(timeSec * 3.0f) * 6.0f;
        DrawCircle(840, 165, pulse, Fade(SKYBLUE, 0.8f));
        DrawText("IC-26", 812, 155, 22, BLACK);
    }

    // Tombol Menu
    bool c1 = false, c2 = false, c3 = false, c4 = false, c5 = false;
    drawUiButton({ 80, 310, 320, 52 }, "MULAI CAMPAIGN (STORY)", DARKGREEN, GREEN, c1);
    drawUiButton({ 80, 378, 320, 52 }, "MODE LABIRIN ACAK", DARKBLUE, BLUE, c2);
    drawUiButton({ 80, 446, 320, 48 }, TextFormat("SKIN: %s", skinNames[selectedSkin].c_str()), DARKPURPLE, PURPLE, c3);
    drawUiButton({ 80, 510, 320, 48 }, audioMuted ? "AUDIO: MATI (KLIK)" : "AUDIO: AKTIF (KLIK)", DARKGRAY, GRAY, c4);
    drawUiButton({ 80, 574, 320, 48 }, "KELUAR", MAROON, RED, c5);

    if (c1) actionOut = 1;
    if (c2) actionOut = 2;
    if (c3) skinOut = (selectedSkin + 1) % JUMLAH_SKIN;
    if (c4) toggleAudioOut = true;
    if (c5) actionOut = 3;

    // Papan High Score (Array 1D highScores[5])
    DrawRectangleRounded({ 660, 310, 360, 312 }, 0.1f, 8, Fade(BLACK, 0.65f));
    DrawRectangleRoundedLines({ 660, 310, 360, 312 }, 0.1f, 8, GOLD);
    DrawText("TOP 5 HIGH SCORES", 730, 330, 22, GOLD);
    for (int i = 0; i < JUMLAH_HIGHSCORE; i++) {
        DrawText(TextFormat("%d.  %d pts", i + 1, highScores[i]), 710, 375 + i * 42, 20, (i == 0) ? YELLOW : WHITE);
    }
}

void drawStoryDialogScreen(const StoryChapter& chapter, int visibleChars, bool isEnding, const Player& player, float timeSec, bool& nextClicked) {
    nextClicked = false;
    DrawRectangleRounded({ 110, 120, SCREEN_WIDTH - 220.0f, 460 }, 0.08f, 8, Fade(BLACK, 0.82f));
    DrawRectangleRoundedLines({ 110, 120, SCREEN_WIDTH - 220.0f, 460 }, 0.08f, 8, isEnding ? GOLD : SKYBLUE);

    if (isEnding) {
        DrawText("MISI SELESAI! SISTEM PCB STABIL!", 160, 160, 34, GOLD);
        DrawText(TextFormat("Skor Akhir: %d  |  Sisa Tegangan: %d mV", player.score, player.energy), 160, 220, 22, LIME);
        DrawText("Selamat! Paket elektron berhasil melewati seluruh sektor sirkuit\ndan menstabilkan Inti IC Processor tanpa korsleting fatal.", 160, 280, 20, WHITE);
    } else {
        DrawText(chapter.title.c_str(), 150, 155, 30, YELLOW);
        DrawText(chapter.subtitle.c_str(), 150, 198, 20, SKYBLUE);

        std::string partial = chapter.dialogText.substr(0, static_cast<size_t>(visibleChars));
        DrawText(partial.c_str(), 150, 255, 21, WHITE);
    }

    float blink = std::sin(timeSec * 5.0f);
    Color btnCol = (blink > 0) ? DARKGREEN : GREEN;
    drawUiButton({ SCREEN_WIDTH / 2.0f - 130, 490, 260, 52 }, isEnding ? "KEMBALI KE MENU" : "LANJUTKAN", btnCol, LIME, nextClicked);
}

void drawStoreScreen(const Player& player, float timeSec, int& buyChoiceOut, bool& closeOut) {
    (void)timeSec;
    buyChoiceOut = -1;
    closeOut = false;

    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.78f));
    DrawRectangleRounded({ 180, 120, 740, 470 }, 0.08f, 8, Color{ 18, 28, 36, 255 });
    DrawRectangleRoundedLines({ 180, 120, 740, 470 }, 0.08f, 8, GOLD);

    DrawText("ELECTRO COMPONENT STORE", 340, 148, 28, GOLD);
    DrawText(TextFormat("Koin Anda: %d   |   Tegangan: %d mV", player.coins, player.energy), 320, 192, 20, WHITE);

    bool b0 = false, b1 = false, b2 = false, bClose = false;
    drawUiButton({ 240, 245, 620, 56 }, TextFormat("1. Tambah Tegangan +25 mV (%d Koin)", itemPrices[0]), DARKGREEN, GREEN, b0);
    drawUiButton({ 240, 320, 620, 56 }, TextFormat("2. Beli Kunci Gerbang [G] (%d Koin)", itemPrices[1]), DARKBLUE, BLUE, b1);
    drawUiButton({ 240, 395, 620, 56 }, TextFormat("3. Aktifkan Shield God-Mode 8 Detik (%d Koin)", itemPrices[2]), DARKPURPLE, PURPLE, b2);
    drawUiButton({ 430, 490, 240, 50 }, "TUTUP STORE", MAROON, RED, bClose);

    if (b0) buyChoiceOut = 0;
    if (b1) buyChoiceOut = 1;
    if (b2) buyChoiceOut = 2;
    if (bClose) closeOut = true;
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
    DrawText("TEGANGAN HABIS (GAME OVER)", SCREEN_WIDTH / 2 - 220, 200, 32, RED);
    DrawText(TextFormat("Skor Akhir: %d", player.score), SCREEN_WIDTH / 2 - 90, 255, 24, GOLD);
    drawUiButton({ SCREEN_WIDTH / 2.0f - 130, 320, 260, 50 }, "COBA LAGI", DARKGREEN, GREEN, retryOut);
    drawUiButton({ SCREEN_WIDTH / 2.0f - 130, 390, 260, 50 }, "MENU UTAMA", MAROON, RED, menuOut);
}
