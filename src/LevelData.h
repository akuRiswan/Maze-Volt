#ifndef LEVEL_DATA_H
#define LEVEL_DATA_H

#include "GameTypes.h"

// ============================================================================
// [MATERI: Array (1 Dimensi)]
// Array 1 dimensi menyimpan data berurutan seperti daftar 5 skor tertinggi,
// nama-nama skin elektron, harga item di Store, dan status kelulusan level.
// ============================================================================
extern int highScores[JUMLAH_HIGHSCORE];
extern std::string skinNames[JUMLAH_SKIN];
extern int itemPrices[3];
extern bool chapterCleared[JUMLAH_LEVEL];

// ============================================================================
// [MATERI: Array Multidimensi (2D Array)]
// Array 2D 'petaAktif[BARIS][KOLOM + 1]' menyimpan grid papan PCB aktif.
// Array 2D 'chapterStats[JUMLAH_CHAPTER][4]' menyimpan statistik tiap babak
// (kolom 0: target skor, 1: jumlah koin, 2: jumlah kapasitor, 3: jumlah resistor).
// ============================================================================
extern char petaAktif[BARIS][KOLOM + 1];
extern float chapterStats[JUMLAH_CHAPTER][4];

// Memuat peta campaign ke petaAktif dan mencari posisi awal 'P'
void loadCampaignLevel(int levelIndex, int& startX, int& startY);

// Generator labirin acak menggunakan algoritma rekursif (DFS)
void generateRandomMaze(int& startX, int& startY);

// Menghitung statistik peta tiap babak menggunakan nested loop (perulangan bersarang)
void computeChapterStats();

// Fitur Linear Search pada Terminal [T] untuk mencari kode akses gerbang [G]
bool linearSearchTerminal(int targetKey);

// Mengurutkan dan memasukkan skor baru ke array highScores[5] (Bubble Sort)
void sortAndInsertHighScore(int newScore);

// Menentukan babak cerita (0..2) berdasarkan level saat ini (0..9)
int getChapterForLevel(int levelIndex);

// Mengambil konfigurasi skala kesulitan dan hadiah koin untuk level (0..9)
LevelConfig getLevelConfig(int levelIndex);

// Mengisi katalog Store beserta harga tier upgrade & Mystery Circuit Box
void getStoreCatalog(const Player& player, StoreItem outItems[], int& outCount);
int getStoreItemPrice(const Player& player, int itemId);

// [MATERI: Searching (Linear Search)]
// Mencari item di Store berdasarkan kata kunci nama secara berurutan.
void linearSearchStore(const StoreItem items[], int count, const std::string& query, StoreItem outFiltered[], int& outFilteredCount);

// [MATERI: Sorting (Bubble Sort)]
// Mengurutkan item di Store berdasarkan Harga Termurah, Termahal, atau Nama A-Z.
void sortStoreItems(StoreItem items[], int count, StoreSortMode mode);

// Mengambil data cerita untuk babak tertentu
StoryChapter getStoryChapter(int chapterIndex);

// Mengambil palet warna tema sesuai babak cerita
ThemePalette getThemeForChapter(int chapterIndex);

void saveHighScores();
void loadHighScores();
void savePlayerData(const Player& player);
void loadPlayerData(Player& player);

#endif
