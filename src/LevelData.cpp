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
    "Elektron Biru (Standar)",
    "Plasma Emas (Overclock)",
    "Kuantum Ungu (Stealth)"
};
int itemPrices[3] = { 3, 5, 8 }; // 0: +25mV (3 koin), 1: Kunci Gerbang (5 koin), 2: Shield 8s (8 koin)
bool chapterCleared[JUMLAH_LEVEL] = { false, false, false, false, false };

// ============================================================================
// [MATERI: Array Multidimensi (2D Array)]
// Peta 5 level campaign yang diwarisi dari versi konsol PCB Circuit Runner.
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
    // LEVEL 2: Dua Jalur Cabang & Store di Tengah
    {
        "#########################",
        "#P  #   $   #   C   $   #",
        "# # # ##### # ######### #",
        "# #   #   $ # #   S   # #",
        "# ##### ### # # ##### # #",
        "#   $   #T#   #     #   #",
        "####### # ######### #####",
        "#   C   #     $     #   #",
        "# ####### ########### # #",
        "# #   R       $       # #",
        "# # ################# # #",
        "#   $       C       # G X",
        "#########################"
    },
    // LEVEL 3: Labirin Sirkuit Menengah
    {
        "#########################",
        "#P  $   R   #   C   $   #",
        "# ######### # ######### #",
        "# #   $     #     S   # #",
        "# # ############# ### # #",
        "# # #   C   $   # #T# # #",
        "# # # ######### # # # # #",
        "#        R     #   #   #",
        "######### ############# #",
        "#   $   #     C     $   #",
        "# ##### ############### #",
        "#   C       $       # G X",
        "#########################"
    },
    // LEVEL 4: Jalur Padat dengan Banyak Koin & Kapasitor
    {
        "#########################",
        "#P#   $   #   R   #   C #",
        "# # ##### # ##### # ### #",
        "#   #   #   #   $ #   # #",
        "##### # ##### ### ### # #",
        "#   $ # #   # #T#   S   #",
        "# ### # # # # # ### #####",
        "# #C#   # #   #   R   $ #",
        "# # ##### ####### ##### #",
        "#   #   $     #   C   # #",
        "##### ####### # ##### # #",
        "#   C       $       # G X",
        "#########################"
    },
    // LEVEL 5: Tantangan Akhir Inti Processor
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
        "# # ####### # ######### #",
        "#   C   $   #       # G X",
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
}

// ============================================================================
// [MATERI: Array Multidimensi (2D Array)]
// Membaca seluruh sel peta pada setiap babak menggunakan nested loop untuk
// mengisi tabel statistik chapterStats[3][4].
// ============================================================================
void computeChapterStats() {
    const int repLevel[JUMLAH_CHAPTER] = { 0, 2, 4 };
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
    if (levelIndex <= 1) return 0;
    if (levelIndex <= 3) return 1;
    return 2;
}

StoryChapter getStoryChapter(int chapterIndex) {
    StoryChapter chapters[JUMLAH_CHAPTER] = {
        {
            1,
            "BABAK 1: KORSLETING GERBANG DAYA",
            "Sektor Power Supply - Level 1 & 2",
            "Sistem kontrol PCB mengalami lonjakan tegangan!\n"
            "Sebagai paket elektron, kumpulkan Koin [$] dan Kapasitor [C],\n"
            "hindari Resistor [R], dan aktifkan Terminal [T] untuk membuka Gerbang [G].",
            1
        },
        {
            2,
            "BABAK 2: LABIRIN BUS DATA",
            "Sektor Jalur Data - Level 3 & 4",
            "Arus data semakin padat dan hambatan resistor meningkat.\n"
            "Gunakan Electro Store [S] untuk membeli Shield atau Kunci Gerbang\n"
            "agar kamu bisa menembus jalur menuju inti prosesor!",
            3
        },
        {
            3,
            "BABAK 3: INTI IC PROCESSOR",
            "Sektor Final Core - Level 5",
            "Ini adalah sektor terakhir! Stabilkan inti IC Processor [X]\n"
            "sebelum tegangan turun ke 0 mV. Seluruh sistem bergantung padamu!",
            5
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