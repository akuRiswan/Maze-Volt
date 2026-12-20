#include "LevelData.h"
#include <cstdlib>
#include <cstring>
#include <fstream>

// ============================================================================
// [MATERI: Array (1 Dimensi)]
// Inisialisasi array 1D untuk High Score, nama skin, harga item Store,
// dan status penyelesaian setiap level.
// ============================================================================
int highScores[JUMLAH_HIGHSCORE] = { 0, 0, 0, 0, 0 };
std::string skinNames[JUMLAH_SKIN] = {
    "IC-26 Classic",
    "Gold SMD-99",
    "Neon Cyber Core",
    "Quantum Plasma",
    "Crimson Overclock"
};
int itemPrices[3] = { 10, 14, 12 }; // Isi energi, kunci gerbang, shield sementara
bool chapterCleared[JUMLAH_LEVEL] = { false, false, false, false, false, false, false, false, false, false };

// ============================================================================
// [MATERI: Array Multidimensi (2D Array)]
// Peta 10 level campaign Maze-Volt.
// Simbol: # = Dinding, P = Start, X = IC Processor (Finish), G = Gerbang,
//         T = Terminal Search, S = Store, C = Kapasitor, R = Resistor, $ = Coin
// ============================================================================
static const char petaCampaign[JUMLAH_LEVEL][BARIS][KOLOM + 1] = {
    // LEVEL 1: Jalur Terbuka & Mudah
    {
        "#########################",
        "#P  $   #   C   #   $   #",
        "# ##### # ##### # ##### #",
        "#   $   #   #   #   #   #",
        "### ####### # ##### # ###",
        "#   #   T   #   S   #   #",
        "# # # ############# ### #",
        "# #       $   #   C     #",
        "# ########### # ####### #",
        "#     R       #     $   #",
        "############# ##### #####",
        "#   C       $         G X",
        "#########################"
    },
    // LEVEL 2: Store wajib untuk membuka gerbang; terminal tidak tersedia
    {
        "#########################",
        "#P  #   $   #   C   $   #",
        "# # # ##### # ######### #",
        "# #   #   $ # #   S   # #",
        "# ##### ### # # ##### # #",
        "#   $   # #   #     #   #",
        "####### # ######### #####",
        "#   C   #  C  $     #   #",
        "# ####### ########### # #",
        "# #   R       $       # #",
        "# # ################# ###",
        "#   $               # G X",
        "#########################"
    },
    // LEVEL 3: Persimpangan sirkuit dengan kapasitor awal
    {
        "#########################",
        "#P  $ C R   #   C   $   #",
        "# ######### # ######### #",
        "# #   $     #     S   # #",
        "# # ######### ### # # # #",
        "# # #   C   $   # #T# # #",
        "# # # ########### ### # #",
        "#   #    R              #",
        "######### ############# #",
        "#   $         C     $   #",
        "# ##### #################",
        "#   C       $         G X",
        "#########################"
    },
    // LEVEL 4: Jalur Padat dengan Banyak Koin & Kapasitor
    {
        "#########################",
        "#P#   $   #   R   #   C #",
        "# # ## ## # ##### # ### #",
        "#   #   #   #   $ #   # #",
        "##### # ##### ### ### # #",
        "#   $ # #   # #T#   S   #",
        "# ### # # # # # ### #####",
        "# #C#   # #   #   R   $ #",
        "# # ##### ####### ##### #",
        "#       $     #   C   # #",
        "##### ####### # ##### ###",
        "#   C       $       # G X",
        "#########################"
    },
    // LEVEL 5 (MEDIUM): Labirin Bus Data
    {
        "#########################",
        "#P  #   $   C   #   S   #",
        "# # # ######### # ##### #",
        "# #   #   $   R # #   # #",
        "# ##### ##### ### # # # #",
        "#   $   #   #   # #T#   #",
        "####### # # ### # #######",
        "#   C   # #   # #   R   #",
        "# ####### ### # ####### #",
        "# #   $     # #   C   $ #",
        "# # ####### # #########G#",
        "#   C   $   #       #   X",
        "#########################"
    },
    // LEVEL 6 (MEDIUM): Jalur Ganda & Resistor Rapat
    {
        "#########################",
        "#P  $ #   R   #   C   $ #",
        "# ### # ##### # ####### #",
        "# #   #   $   #   R   # #",
        "# # ##### ####### ### # #",
        "# $   R   #  T  #  S  # #",
        "##### ### # ### # ### # #",
        "#   C   #   R   #   $   #",
        "# ##### ######### ##### #",
        "# # R   $   #   C   R   #",
        "# # ####### # ###########",
        "#   $   C   #   R   # G X",
        "#########################"
    },
    // LEVEL 7 (MEDIUM): Store wajib untuk membuka gerbang; terminal tidak tersedia
    {
        "#########################",
        "#P  R   $   #       R   #",
        "# ######### # ######### #",
        "#   $   #   #   $   #   #",
        "####### # ##### # ### ###",
        "#   C   #     S #   R   #",
        "# ##### ####### # ##### #",
        "# #   R  C$   # #       #",
        "# # ######### # # ##### #",
        "# # $   RC  #   #   $   #",
        "# ######### #############",
        "#       R   $ C C     G X",
        "#########################"
    },
    // LEVEL 8 (HARD): Labirin Gerbang Logika
    {
        "#########################",
        "#P $ R  #   C   #  R  $ #",
        "### ### # ##### # ### ###",
        "#   #   R   $   R   #   #",
        "# ### ############# ### #",
        "# $   #  T  #  S  #   R #",
        "# ### # ### # ### # ### #",
        "# # R   #   C   #   R # #",
        "# # ##### ##### ##### # #",
        "#   $   R   $   R   $   #",
        "####### ######### #######",
        "#   C   R   $   C   # G X",
        "#########################"
    },
    // LEVEL 9 (HARD): Zona Overclock Kritis
    {
        "#########################",
        "#P R $  #  R  C #  $  R #",
        "# ##### # ##### # ##### #",
        "#   C   R   $   R   C   #",
        "### ######### ###########",
        "# $   R #  T  S # R   $ #",
        "# ##### # ##### # ##### #",
        "# #   $   R   R   $   # #",
        "# # ################# # #",
        "# R   C   $   R   C   R #",
        "# ######### # #########G#",
        "#   $   R   #   C   #   X",
        "#########################"
    },
    // LEVEL 10 (HARD): Inti Prosesor Utama (Final)
    {
        "#########################",
        "#P $ R C #  R  $ # C R $#",
        "# ###### # ##### # ######",
        "# R   $  R   C   R  $   #",
        "### ######## # ##########",
        "# $  R  # T  #  S #  R  #",
        "# ##### # ## # ## # #####",
        "# # C   R  $ # $  R   C #",
        "# # ###### # # # ###### #",
        "# R   $    R   R    $   #",
        "######### ####### #######",
        "#   C   R   $   R   # G X",
        "#########################"
    }
};

char petaAktif[BARIS][KOLOM + 1];
float chapterStats[JUMLAH_CHAPTER][4] = { 0 };

// ============================================================================
// [MATERI: Fungsi] & [MATERI: Array Multidimensi (2D Array)]
// Menyalin peta dari petaCampaign ke petaAktif menggunakan nested loop,
// sekaligus menemukan koordinat awal pemain 'P'.
// ============================================================================
// [MATERI: Pathfinding (BFS)]
// Helper BFS untuk mengecek keterjangkauan sel target pada petaAktif
static bool bfsReach(int sx, int sy, char targetChar, bool blockGate) {
    bool visited[BARIS][KOLOM] = { false };
    int qx[BARIS * KOLOM], qy[BARIS * KOLOM];
    int head = 0, tail = 0;
    qx[tail] = sx; qy[tail] = sy; tail++;
    visited[sy][sx] = true;
    int dirs[4][2] = { {1,0}, {-1,0}, {0,1}, {0,-1} };
    while (head < tail) {
        int cx = qx[head], cy = qy[head]; head++;
        if (petaAktif[cy][cx] == targetChar) return true;
        for (int d = 0; d < 4; d++) {
            int nx = cx + dirs[d][0], ny = cy + dirs[d][1];
            if (nx >= 0 && nx < KOLOM && ny >= 0 && ny < BARIS && !visited[ny][nx] && petaAktif[ny][nx] != '#') {
                if (blockGate && petaAktif[ny][nx] == 'G') continue;
                visited[ny][nx] = true;
                qx[tail] = nx; qy[tail] = ny; tail++;
            }
        }
    }
    return false;
}

void loadCampaignLevel(int levelIndex, int& startX, int& startY) {
    if (levelIndex < 0) levelIndex = 0;
    if (levelIndex >= JUMLAH_LEVEL) levelIndex = JUMLAH_LEVEL - 1;

    startX = 1;
    startY = 1;

    for (int r = 0; r < BARIS; r++) {
        for (int c = 0; c < KOLOM; c++) {
            petaAktif[r][c] = petaCampaign[levelIndex][r][c];
            if (petaAktif[r][c] == 'P') {
                startX = c;
                startY = r;
                petaAktif[r][c] = ' '; // Kosongkan titik start setelah dicatat
            }
        }
        petaAktif[r][KOLOM] = '\0';
    }

    // Validasi 2 rute: (1) P -> T tanpa melewati G, (2) P -> G -> X

    int termX = -1, termY = -1;
    for (int r = 0; r < BARIS; r++) {
        for (int c = 0; c < KOLOM; c++) {
            if (petaAktif[r][c] == 'T') { termX = c; termY = r; }
        }
    }
    if (termX != -1 && !bfsReach(startX, startY, 'T', true)) {
        int stepC = (termX > startX) ? 1 : -1;
        for (int c = startX; c != termX; c += stepC) if (petaAktif[startY][c] == '#') petaAktif[startY][c] = ' ';
        int stepR = (termY > startY) ? 1 : -1;
        for (int r = startY; r != termY; r += stepR) if (petaAktif[r][termX] == '#') petaAktif[r][termX] = ' ';
    }
    if (!bfsReach(startX, startY, 'X', false)) {
        for (int c = startX; c < KOLOM - 3; c++) if (petaAktif[BARIS - 2][c] == '#') petaAktif[BARIS - 2][c] = ' ';
    }
}

// Fungsi rekursif internal untuk menggali lorong labirin acak
static void galiLorongRekursif(int r, int c) {
    int dirs[4][2] = { {-2, 0}, {2, 0}, {0, -2}, {0, 2} };
    for (int i = 0; i < 4; i++) {
        int j = rand() % 4;
        int tr = dirs[i][0];
        int tc = dirs[i][1];
        dirs[i][0] = dirs[j][0];
        dirs[i][1] = dirs[j][1];
        dirs[j][0] = tr;
        dirs[j][1] = tc;
    }

    for (int i = 0; i < 4; i++) {
        int nr = r + dirs[i][0];
        int nc = c + dirs[i][1];
        if (nr > 0 && nr < BARIS - 1 && nc > 0 && nc < KOLOM - 1 && petaAktif[nr][nc] == '#') {
            petaAktif[r + dirs[i][0] / 2][c + dirs[i][1] / 2] = ' ';
            petaAktif[nr][nc] = ' ';
            galiLorongRekursif(nr, nc);
        }
    }
}

void generateRandomMaze(int& startX, int& startY) {
    bool valid = false;
    do {
        for (int r = 0; r < BARIS; r++) {
            for (int c = 0; c < KOLOM; c++) {
                petaAktif[r][c] = '#';
            }
            petaAktif[r][KOLOM] = '\0';
        }

        galiLorongRekursif(1, 1);
        startX = 1;
        startY = 1;
        petaAktif[1][1] = ' ';

        // Pastikan jalur menuju Finish [X] dan Gerbang [G] terbuka
        petaAktif[BARIS - 2][KOLOM - 1] = 'X';
        petaAktif[BARIS - 2][KOLOM - 2] = ' ';
        petaAktif[BARIS - 2][KOLOM - 3] = 'G';
        petaAktif[BARIS - 2][KOLOM - 4] = ' ';

        // Sebar item secara acak di lorong kosong
        for (int r = 1; r < BARIS - 1; r++) {
            for (int c = 1; c < KOLOM - 1; c++) {
                if (petaAktif[r][c] == ' ' && !(r == 1 && c == 1)) {
                    int roll = rand() % 100;
                    if (roll < 12) petaAktif[r][c] = '$';
                    else if (roll < 16) petaAktif[r][c] = 'C';
                    else if (roll < 21) petaAktif[r][c] = 'R';
                }
            }
        }
        petaAktif[3][3] = 'T';
        petaAktif[5][5] = 'S';

        valid = bfsReach(startX, startY, 'T', true)
             && !bfsReach(startX, startY, 'X', true)
             && bfsReach(startX, startY, 'X', false);
    } while (!valid);
}

// ============================================================================
// [MATERI: Array Multidimensi (2D Array)]
// Membaca peta pembuka tiap babak menggunakan nested loop untuk
// mengisi tabel statistik chapterStats[JUMLAH_CHAPTER][4].
// ============================================================================
void computeChapterStats() {
    const int repLevel[JUMLAH_CHAPTER] = { 0, 3, 7 };
    for (int ch = 0; ch < JUMLAH_CHAPTER; ch++) {
        int lvl = repLevel[ch];
        int coins = 0, caps = 0, res = 0;
        for (int r = 0; r < BARIS; r++) {
            for (int c = 0; c < KOLOM; c++) {
                char cell = petaCampaign[lvl][r][c];
                if (cell == '$') coins++;
                else if (cell == 'C') caps++;
                else if (cell == 'R') res++;
            }
        }
        chapterStats[ch][0] = static_cast<float>((ch + 1) * 300); // Target skor babak
        chapterStats[ch][1] = static_cast<float>(coins);
        chapterStats[ch][2] = static_cast<float>(caps);
        chapterStats[ch][3] = static_cast<float>(res);
    }
}

// ============================================================================
// [MATERI: Fungsi] & [MATERI: Array (1 Dimensi)]
// Linear Search mencari kode akses pada array 1D database terminal sirkuit.
// ============================================================================
bool linearSearchTerminal(int targetKey) {
    const int databaseKode[6] = { 101, 204, 309, 404, 512, 777 };
    for (int i = 0; i < 6; i++) {
        if (databaseKode[i] == targetKey) {
            return true;
        }
    }
    return false;
}

// ============================================================================
// [MATERI: Fungsi] & [MATERI: Array (1 Dimensi)]
// Menyisipkan skor baru dan mengurutkan highScores[5] secara menurun (Bubble Sort).
// ============================================================================
void sortAndInsertHighScore(int newScore) {
    if (newScore <= highScores[JUMLAH_HIGHSCORE - 1]) return;

    highScores[JUMLAH_HIGHSCORE - 1] = newScore;
    for (int i = 0; i < JUMLAH_HIGHSCORE - 1; i++) {
        for (int j = 0; j < JUMLAH_HIGHSCORE - 1 - i; j++) {
            if (highScores[j] < highScores[j + 1]) {
                int temp = highScores[j];
                highScores[j] = highScores[j + 1];
                highScores[j + 1] = temp;
            }
        }
    }
    saveHighScores();
}

int getChapterForLevel(int levelIndex) {
    if (levelIndex <= 2) return 0; // Babak 1: Level 1-3
    if (levelIndex <= 6) return 1; // Babak 2: Level 4-7
    return 2;                      // Babak 3: Level 8-10
}

StoryChapter getStoryChapter(int chapterIndex) {
    StoryChapter chapters[JUMLAH_CHAPTER] = {
        {
            1,
            "BABAK 1: KALIBRASI TEGANGAN",
            "Sektor Power Supply - Level 1-3",
            "Jaga energi karena sisa tegangan dibawa ke level berikutnya.\n"
            "Kumpulkan Koin [$], isi ulang lewat Kapasitor [C], dan hindari Resistor [R].\n"
            "Di Level 2, sisihkan koin untuk membeli Kunci Gerbang di Store [S].",
            1
        },
        {
            2,
            "BABAK 2: LABIRIN BUS DATA",
            "Sektor Jalur Data - Level 4-7",
            "Arus data semakin padat dan resistor makin berbahaya.\n"
            "Atur koin untuk membeli bantuan seperlunya dan simpan energi.\n"
            "Di Level 7, Terminal [T] tidak tersedia: beli Kunci Gerbang di Store [S].",
            4
        },
        {
            3,
            "BABAK 3: INTI IC PROCESSOR",
            "Sektor Final Core - Level 8-10",
            "Ini adalah sektor terakhir! Stabilkan inti IC Processor [X]\n"
            "sebelum tegangan turun ke 0 mV. Kapasitor [C] dan rute aman jadi kunci!",
            8
        }
    };

    if (chapterIndex < 0) chapterIndex = 0;
    if (chapterIndex >= JUMLAH_CHAPTER) chapterIndex = JUMLAH_CHAPTER - 1;
    return chapters[chapterIndex];
}

ThemePalette getThemeForChapter(int chapterIndex) {
    ThemePalette themes[JUMLAH_CHAPTER] = {
        // Babak 1: Hijau PCB Klasik
        {
            Color{ 10, 28, 22, 255 },
            Color{ 6, 14, 12, 255 },
            Color{ 24, 92, 62, 255 },
            Color{ 46, 204, 113, 255 },
            Color{ 14, 34, 26, 255 },
            Color{ 28, 70, 50, 255 },
            Color{ 46, 204, 113, 255 }
        },
        // Babak 2: Biru Sirkuit Data
        {
            Color{ 12, 24, 48, 255 },
            Color{ 6, 10, 24, 255 },
            Color{ 30, 68, 128, 255 },
            Color{ 52, 152, 219, 255 },
            Color{ 14, 24, 44, 255 },
            Color{ 28, 54, 96, 255 },
            Color{ 52, 152, 219, 255 }
        },
        // Babak 3: Ungu/Merah Inti Processor
        {
            Color{ 38, 14, 44, 255 },
            Color{ 16, 6, 20, 255 },
            Color{ 104, 34, 116, 255 },
            Color{ 231, 76, 60, 255 },
            Color{ 26, 12, 32, 255 },
            Color{ 64, 24, 74, 255 },
            Color{ 241, 196, 15, 255 }
        }
    };

    if (chapterIndex < 0) chapterIndex = 0;
    if (chapterIndex >= JUMLAH_CHAPTER) chapterIndex = JUMLAH_CHAPTER - 1;
    return themes[chapterIndex];
}

// Simpan high score ke file
void saveHighScores() {
    std::ofstream out("highscore.txt");
    if (!out.is_open()) return;  // gagal buka = skip (jangan crash)
    for (int i = 0; i < JUMLAH_HIGHSCORE; i++) {
        out << highScores[i] << "\n";  // tulis 1 skor per baris
    }
    out.close();
}

// Load high score dari file
void loadHighScores() {
    std::ifstream in("highscore.txt");
    if (!in.is_open()) return;  // file belum ada = pakai default
    for (int i = 0; i < JUMLAH_HIGHSCORE; i++) {
        if (!(in >> highScores[i])) break;  // baca per baris
    }
    in.close();
}

// ============================================================================
// [MATERI: Array & Fungsi]
// Kesulitan bertahap untuk 10 level (Easy 1-3, Medium 4-7, Hard 8-10).
// ============================================================================
LevelConfig getLevelConfig(int levelIndex) {
    static const LevelConfig configs[JUMLAH_LEVEL] = {
        { 1,  "EASY",   120, 0.135f, 12, 100, 12, 4.0f, 2.0f, 4.0f, 1.0f },
        { 2,  "EASY",   120, 0.128f, 14, 220,  9, 4.0f, 2.0f, 4.0f, 1.0f },
        { 3,  "EASY",   120, 0.120f, 16, 350, 10, 4.0f, 2.0f, 4.0f, 1.0f },
        { 4, "MEDIUM", 120, 0.112f, 18, 500, 12, 3.0f, 1.5f, 3.0f, 0.75f },
        { 5, "MEDIUM", 120, 0.105f, 20, 680, 14, 3.0f, 1.5f, 3.0f, 0.75f },
        { 6, "MEDIUM", 120, 0.098f, 22, 880, 16, 3.0f, 1.5f, 3.0f, 0.75f },
        { 7, "MEDIUM", 120, 0.092f, 25, 1100, 18, 3.0f, 1.5f, 3.0f, 0.75f },
        { 8, "HARD",   120, 0.086f, 28, 1350, 20, 2.5f, 1.0f, 2.5f, 0.5f },
        { 9, "HARD",   120, 0.080f, 32, 1650, 23, 2.5f, 1.0f, 2.5f, 0.5f },
        { 10, "HARD",  120, 0.075f, 35, 2000, 26, 2.5f, 1.0f, 2.5f, 0.5f }
    };
    if (levelIndex < 0) levelIndex = 0;
    if (levelIndex >= JUMLAH_LEVEL) levelIndex = JUMLAH_LEVEL - 1;
    return configs[levelIndex];
}

// ============================================================================
// [MATERI: Array & Ekonomi Game (Coin Sink)]
// Mengisi daftar item Electro Store (instant, tier upgrade 1-5, & consumable).
// ============================================================================
void getStoreCatalog(const Player& player, StoreItem outItems[], int& outCount) {
    outCount = JUMLAH_STORE_ITEM;
    outItems[0] = { 0, "Tambah Tegangan +25 mV", "Pulihkan energi hingga +25 mV", getStoreItemPrice(player, 0), false };
    outItems[1] = { 1, "Kunci Gerbang [G]", "Buka gerbang level saat ini", getStoreItemPrice(player, 1), false };
    outItems[2] = { 2, "Shield God-Mode 8 Detik", "Kebal penuh selama 8 detik", getStoreItemPrice(player, 2), false };
    outItems[3] = { 3, TextFormat("Kapasitas Baterai (Lv.%d/5)", player.tierBattery), "Permanen: +25 mV max energi", getStoreItemPrice(player, 3), false };
    const char* motorDescription = player.tierMotor < 5
        ? TextFormat("Hemat energi: -1 tiap %d langkah setelah upgrade", player.tierMotor + 2)
        : "Tier maksimum";
    outItems[4] = { 4, TextFormat("Efisiensi Motor (Lv.%d/5)", player.tierMotor), motorDescription, getStoreItemPrice(player, 4), false };
    outItems[5] = { 5, TextFormat("Bonus Koin (Lv.%d/5)", player.tierCoinBonus), "Permanen: +1 koin ekstra per koin [$]", getStoreItemPrice(player, 5), false };

    outItems[6] = { 6, "Battery Recharge", "Pakai [1]: pulihkan hingga +35 mV", getStoreItemPrice(player, 6), true };
    outItems[7] = { 7, "Overclock Shield", "Pakai [2]: Kebal 1x tabrakan", getStoreItemPrice(player, 7), true };
    outItems[8] = { 8, "Volt Magnet", "Pakai [3]: Tarik koin 8 detik", getStoreItemPrice(player, 8), true };
    outItems[9] = { 9, "Mystery Circuit Box", "Gacha buff acak (harga dinamis)", getStoreItemPrice(player, 9), true };

    for (int s = 0; s < 4; s++) {
        int sIdx = s + 1;
        const char* desc = player.ownedSkins[sIdx]
            ? ((player.activeSkinIndex == sIdx) ? "Skin sedang AKTIF" : "Klik untuk EQUIP skin ini")
            : "Beli skin karakter permanen";
        outItems[10 + s] = { 10 + s, TextFormat("Skin: %s", skinNames[sIdx].c_str()), desc, getStoreItemPrice(player, 10 + s), false };
    }
}

int getStoreItemPrice(const Player& player, int itemId) {
    switch (itemId) {
        case 0: return itemPrices[0];
        case 1: return itemPrices[1];
        case 2: return itemPrices[2];
        case 3: return 22 + player.tierBattery * 10;
        case 4: return 18 + player.tierMotor * 8;
        case 5: return 24 + player.tierCoinBonus * 10;
        case 6: return 12;
        case 7: return 14;
        case 8: return 10;
        case 9: return 18 + player.mysteryBoxBuyCount * 5;
        case 10: return player.ownedSkins[1] ? 0 : 50;
        case 11: return player.ownedSkins[2] ? 0 : 70;
        case 12: return player.ownedSkins[3] ? 0 : 90;
        case 13: return player.ownedSkins[4] ? 0 : 110;
        default: return 0;
    }
}

// ============================================================================
// [MATERI: Searching (Linear Search)]
// Mencari item di Store yang namanya mengandung kata kunci (case-insensitive).
// ============================================================================
void linearSearchStore(const StoreItem items[], int count, const std::string& query, StoreItem outFiltered[], int& outFilteredCount) {
    outFilteredCount = 0;
    if (query.empty()) {
        for (int i = 0; i < count; i++) {
            outFiltered[outFilteredCount++] = items[i];
        }
        return;
    }

    std::string qLower = query;
    for (size_t k = 0; k < qLower.size(); k++) {
        if (qLower[k] >= 'A' && qLower[k] <= 'Z') qLower[k] = (char)(qLower[k] + 32);
    }

    for (int i = 0; i < count; i++) {
        std::string nameLower = items[i].name;
        for (size_t k = 0; k < nameLower.size(); k++) {
            if (nameLower[k] >= 'A' && nameLower[k] <= 'Z') nameLower[k] = (char)(nameLower[k] + 32);
        }
        if (nameLower.find(qLower) != std::string::npos) {
            outFiltered[outFilteredCount++] = items[i];
        }
    }
}

// ============================================================================
// [MATERI: Sorting (Bubble Sort)]
// Mengurutkan katalog item Store berdasarkan harga atau abjad nama A-Z.
// ============================================================================
void sortStoreItems(StoreItem items[], int count, StoreSortMode mode) {
    if (mode == StoreSortMode::DEFAULT || count <= 1) return;

    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            bool shouldSwap = false;
            if (mode == StoreSortMode::PRICE_ASC) {
                shouldSwap = (items[j].price > items[j + 1].price);
            } else if (mode == StoreSortMode::PRICE_DESC) {
                shouldSwap = (items[j].price < items[j + 1].price);
            } else if (mode == StoreSortMode::NAME_AZ) {
                shouldSwap = (items[j].name > items[j + 1].name);
            }
            if (shouldSwap) {
                StoreItem temp = items[j];
                items[j] = items[j + 1];
                items[j + 1] = temp;
            }
        }
    }
}

// ============================================================================
// [MATERI: File I/O]
// Menyimpan & memuat data ekonomi pemain (koin, stok consumable, tier upgrade)
// ke file savedata.txt agar progres tidak hilang saat Game Over atau ke Menu.
// ============================================================================
void savePlayerData(const Player& player) {
    std::ofstream file("savedata.txt");
    if (file.is_open()) {
        file << player.coins << " "
             << player.stockBattery << " "
             << player.stockShield << " "
             << player.stockMagnet << " "
             << player.mysteryBoxBuyCount << " "
             << player.tierBattery << " "
             << player.tierMotor << " "
             << player.tierCoinBonus << " "
             << player.activeSkinIndex;
        for (int i = 0; i < JUMLAH_SKIN; i++) {
            file << " " << (player.ownedSkins[i] ? 1 : 0);
        }
        file << " " << (player.randomModeIdleDrain ? 1 : 0);
        file << "\n";
        file.close();
    }
}

void loadPlayerData(Player& player) {
    player.coins = 0;
    player.randomModeIdleDrain = false;
    player.ownedSkins[0] = true;
    for (int i = 1; i < JUMLAH_SKIN; i++) player.ownedSkins[i] = false;

    std::ifstream file("savedata.txt");
    if (file.is_open()) {
        file >> player.coins
             >> player.stockBattery
             >> player.stockShield
             >> player.stockMagnet
             >> player.mysteryBoxBuyCount
             >> player.tierBattery
             >> player.tierMotor
             >> player.tierCoinBonus
             >> player.activeSkinIndex;
        for (int i = 0; i < JUMLAH_SKIN; i++) {
            int owned = (i == 0) ? 1 : 0;
            if (file >> owned) {
                player.ownedSkins[i] = (owned != 0);
            }
        }
        int idleDrainPref = 0;
        if (file >> idleDrainPref) {
            player.randomModeIdleDrain = (idleDrainPref != 0);
        }
        if (player.activeSkinIndex < 0 || player.activeSkinIndex >= JUMLAH_SKIN || !player.ownedSkins[player.activeSkinIndex]) {
            player.activeSkinIndex = 0;
        }
        file.close();
    }
}
