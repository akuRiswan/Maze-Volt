#ifndef GAME_TYPES_H
#define GAME_TYPES_H

#include "raylib.h"
#include <string>

// ============================================================================
// [MATERI: Tipe Data (Primitif & Bentukan)]
// Penggunaan 'const' untuk nilai tetap (konstanta) agar tidak berubah saat
// program berjalan, serta menjaga konsistensi ukuran layar dan grid peta.
// ============================================================================
const int SCREEN_WIDTH = 1100;
const int SCREEN_HEIGHT = 720;
const int JUMLAH_LEVEL = 5;
const int BARIS = 13;
const int KOLOM = 25;
const int TILE_SIZE = 36;
const int MAP_OFFSET_X = 100;
const int MAP_OFFSET_Y = 140;
const int MAX_PARTICLES = 120;
const int JUMLAH_HIGHSCORE = 5;
const int JUMLAH_SKIN = 3;
const int JUMLAH_CHAPTER = 3;

// ============================================================================
// [MATERI: Tipe Data (Primitif & Bentukan)]
// 'enum class' digunakan untuk merepresentasikan state/alur permainan secara
// aman (type-safe) sehingga tidak tertukar dengan angka biasa.
// ============================================================================
enum class GameState {
    MENU,
    STORY_INTRO,
    PLAYING,
    CHAPTER_TRANSITION,
    STORE,
    PAUSED,
    GAME_OVER,
    ENDING
};

// ============================================================================
// [MATERI: Tipe Data (Primitif & Bentukan)]
// 'struct GameConfig' menyimpan konfigurasi fisika dan aturan dasar permainan.
// ============================================================================
struct GameConfig {
    float moveCooldown;     // Jeda antar langkah grid (detik)
    float jumpGravity;      // Gravitasi untuk efek loncatan visual elektron
    float jumpVelocity;     // Kecepatan awal loncatan visual
    int startEnergy;        // Energi awal pemain (mV)
    int capacitorGain;      // Tambahan energi dari Kapasitor [C]
    int resistorDamage;     // Pengurangan energi dari Resistor [R]
};

// ============================================================================
// [MATERI: Variabel dan Tipe Data]
// 'struct Player' menggabungkan berbagai tipe data primitif & bentukan:
// - int    : posisi grid, energi (mV), koin, skor, skin aktif
// - float  : posisi visual halus (interpolasi), timer, animasi loncat
// - double : waktu bermain presisi (totalTime)
// - bool   : status gerbang terbuka, god-mode/shield, status lompat
// - std::string : nama skin elektron yang sedang dipakai
// ============================================================================
struct Player {
    int gridX;
    int gridY;
    float visualX;
    float visualY;
    float jumpOffsetY;
    float jumpVelY;
    bool isJumping;

    int energy;
    int coins;
    int score;
    int steps;
    int activeSkinIndex;
    std::string skinName;

    bool gateUnlocked;
    bool godMode;
    float godModeTimer;
    float hitFlashTimer;
    float animTimer;
    double totalPlayTime;
};

// ============================================================================
// [MATERI: Tipe Data (Primitif & Bentukan)]
// 'struct Particle' digunakan untuk efek visual partikel saat mengambil koin,
// kapasitor, atau menabrak resistor.
// ============================================================================
struct Particle {
    float x;
    float y;
    float vx;
    float vy;
    float life;
    float maxLife;
    float size;
    Color color;
    bool active;
};

// ============================================================================
// [MATERI: Tipe Data (Primitif & Bentukan)]
// 'struct StoryChapter' menyimpan data alur cerita per babak (minimal 3 babak).
// ============================================================================
struct StoryChapter {
    int chapterNumber;
    std::string title;
    std::string subtitle;
    std::string dialogText;
    int targetLevel;
};

// ============================================================================
// [MATERI: Tipe Data (Primitif & Bentukan)]
// 'struct ThemePalette' menyimpan palet warna dinamis untuk setiap babak cerita
// agar suasana latar belakang, dinding PCB, dan UI berubah mengikuti progres.
// ============================================================================
struct ThemePalette {
    Color bgTop;
    Color bgBottom;
    Color wallColor;
    Color wallBorder;
    Color floorColor;
    Color traceColor;
    Color accentColor;
};

#endif
