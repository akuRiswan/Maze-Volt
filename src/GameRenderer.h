#ifndef GAME_RENDERER_H
#define GAME_RENDERER_H

#include "GameTypes.h"
#include <string>

// Menyimpan tekstur opsional dari folder kerja / assets
struct RendererAssets {
    Texture2D logoTex;
    Texture2D hudTex;
    Texture2D skinTex[JUMLAH_SKIN];
    bool hasLogo;
    bool hasHud;
    bool hasSkinTex[JUMLAH_SKIN];
};

// Memuat tekstur eksternal jika tersedia (fallback prosedural jika tidak ada)
void initRendererAssets(RendererAssets& assets);
void unloadRendererAssets(RendererAssets& assets);

// Fungsi pembantu tombol UI dengan efek hover & klik
bool drawUiButton(Rectangle rect, const char* text, Color baseColor, Color hoverColor, bool& clickedOut);

// Menggambar latar belakang gradasi dinamis sesuai tema babak
void drawDynamicBackground(const ThemePalette& theme, float timeSec);

// Menggambar peta PCB, item, rintangan, dan pemain
void drawPcbBoard(const ThemePalette& theme, const Player& player, const RendererAssets& assets, float timeSec);

// Menggambar partikel aktif
void drawParticles(const Particle particles[], int maxCount);

// Menggambar HUD selama gameplay
void drawGameplayHud(const Player& player, int currentLevel, bool isRandomMode, bool randomModeIdleDrain, const ThemePalette& theme, const std::string& statusMsg, float statusAlpha);

// Menggambar layar Menu Utama (mempertahankan identitas Riswan / NIM 2610819210009)
void drawMenuScreen(const RendererAssets& assets, int selectedSkin, const bool ownedSkins[JUMLAH_SKIN], int playerCoins, bool audioMuted, bool randomModeIdleDrain, float timeSec, int selectedIndex, bool inputEnabled, int& actionOut, int& skinOut, bool& toggleAudioOut);

// Menggambar & memproses pop-up pilihan mode Idle Drain untuk Mode Labirin Acak
// Return: 0 = belum memilih, 1 = DRAIN OFF, 2 = DRAIN ON, -1 = batal
int drawRandomModePopup(int& focusIdx);

// Menggambar kotak dialog cerita dengan animasi ketik (typewriter)
void drawStoryDialogScreen(const StoryChapter& chapter, int visibleChars, bool isEnding, const Player& player, float timeSec, bool& nextClicked);

// Menggambar layar Toko Komponen (Electro Store) dengan Searching & Sorting
bool drawStoreScreen(const Player& player, const RendererAssets& assets, bool fromMenu, float timeSec, std::string& searchQuery, bool& isSearchFocused, StoreSortMode& sortMode, int& buyChoiceOut, bool& closeOut, bool resetScroll);

// Menggambar overlay Pause & Game Over
void drawPauseOverlay(bool& resumeOut, bool& menuOut);
void drawGameOverOverlay(const Player& player, bool& retryOut, bool& menuOut);

#endif
