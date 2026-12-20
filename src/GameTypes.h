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
const int JUMLAH_LEVEL = 10;
const int BARIS = 13;
const int KOLOM = 25;
const int TILE_SIZE = 36;
const int MAP_OFFSET_X = 100;
const int MAP_OFFSET_Y = 140;
const int MAX_PARTICLES = 120;
const int JUMLAH_HIGHSCORE = 5;
const int JUMLAH_SKIN = 5;
const int JUMLAH_CHAPTER = 3;
const int JUMLAH_STORE_ITEM = 14;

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
    int maxEnergy;
    int coins;
    int score;
    int steps;
    int motorStepCounter;
    int activeSkinIndex;
    std::string skinName;

    bool gateUnlocked;
    bool godMode;
    float godModeTimer;
    float hitFlashTimer;
    float animTimer;
    double totalPlayTime;

    // [MATERI: Variabel & Tipe Data] Timer 2 tahap (Standby -> Overheat) Idle Energy Drain
    float idleTimer;
    float idleDrainAcc;
    bool isIdleDraining;
    bool idleActiveStarted;
    bool everDrainedThisLevel;
    int prevR;
    int prevC;
    float idleFloatTimer;

    // Preferensi Mode Acak: Idle Drain ON/OFF (default OFF), disimpan ke savedata
    bool randomModeIdleDrain;

    // Ringkasan Game Over
    std::string gameOverReason;
    int gameOverLevel;
    int gameOverRank;
    bool gameOverRandom;

    // [MATERI: Tipe Data & Ekonomi Game (Consumable Buffs)]
    int stockBattery;       // Stok Battery Recharge (+35 mV)
    int stockShield;        // Stok Overclock Shield (kebal 1x tabrakan)
    int stockMagnet;        // Stok Volt Magnet (tarik koin otomatis 8 detik)
    bool hasOneHitShield;   // Status aktif Overclock Shield (1x tabrakan)
    float magnetTimer;      // Sisa waktu aktif Volt Magnet
    int mysteryBoxBuyCount; // Penghitung pembelian Mystery Box untuk harga dinamis

    // [MATERI: Tipe Data & Ekonomi Game (Tier Upgrade Permanen)]
    int tierBattery;        // Tier 0..5: +25 mV kapasitas baterai awal tiap level
    int tierMotor;          // Tier 0..5: bayar 1 energi tiap tier + 1 langkah
    int tierCoinBonus;      // Tier 0..5: +1 koin per tier tiap mengambil koin
    bool ownedSkins[JUMLAH_SKIN]; // Status kepemilikan skin
};

// ============================================================================
// [MATERI: Tipe Data (Primitif & Bentukan)]
// 'struct LevelConfig' menyimpan skala kesulitan dan hadiah tiap level (1-10).
// ============================================================================
struct LevelConfig {
    int levelNumber;
    const char* difficultyLabel; // "EASY", "MEDIUM", "HARD"
    int maxEnergy;               // Energi awal level (mV)
    float moveCooldown;          // Kecepatan gerak (makin kecil makin cepat)
    int resistorDamage;          // Damage rintangan [R]
    int targetScore;             // Target skor referensi level
    int coinReward;              // Hadiah koin saat menyelesaikan level
    float idleGrace;             // Grace period sebelum Standby drain (detik)
    float idleStandbyInterval;   // Interval drain tahap Standby (detik/mV)
    float idleOverheatDelay;     // Tambahan waktu setelah grace sebelum Overheat
    float idleOverheatInterval;  // Interval drain tahap Overheat (detik/mV)
};

// ============================================================================
// [MATERI: Tipe Data (Searching & Sorting)]
// 'struct StoreItem' merepresentasikan item di Electro Store agar mudah
// dicari dengan Linear Search dan diurutkan dengan Bubble/Selection Sort.
// ============================================================================
enum class StoreSortMode {
    DEFAULT = 0,
    PRICE_ASC,
    PRICE_DESC,
    NAME_AZ
};

struct StoreItem {
    int id;
    std::string name;
    std::string description;
    int price;
    bool isConsumable;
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
