# Dokumentasi Kode & Pemetaan Materi Kuliah C++

## 1. Alur Arsitektur Program (`main()` hingga Game Loop)
1. **Inisialisasi (`main.cpp`)**:
   - Memanggil `InitWindow()` (1100x720) dan `SetTargetFPS(60)`.
   - Memanggil `initAudioSystem()` untuk mengaktifkan `InitAudioDevice()` dan membangkitkan file `.wav` di `assets/audio/` jika belum ada.
   - Memanggil `initRendererAssets()` untuk memuat `logo.jpg`/`hud.jpg` jika tersedia.
   - Memanggil `computeChapterStats()` untuk menghitung statistik tiap babak dari peta.
2. **Game Loop (`while (!WindowShouldClose())`)**:
   - Menghitung delta time `dt = GetFrameTime()`.
   - Memperbarui audio (`updateAudioSystem()`) dan partikel (`updateParticles()`).
   - Menjalankan logika sesuai `GameState` (`MENU`, `STORY_INTRO`, `PLAYING`, `CHAPTER_TRANSITION`, `STORE`, `PAUSED`, `GAME_OVER`, `ENDING`).
   - Merender latar belakang dinamis, papan PCB, partikel, HUD, atau overlay UI di antara `BeginDrawing()` dan `EndDrawing()`.
3. **Terminasi**:
   - Memanggil `unloadRendererAssets()`, `unloadAudioSystem()`, dan `CloseWindow()`.

## 2. Tabel Pemetaan 6 Materi Dasar C++

| Materi Kuliah | File | Nama Simbol / Variabel / Fungsi | Cara Kerja di Dalam Kode |
| :--- | :--- | :--- | :--- |
| **Variabel dan Tipe Data** | `src/GameTypes.h`, `src/main.cpp` | `struct Player` (`gridX`, `visualX`, `totalPlayTime`, `isJumping`, `skinName`), `char cell` | Menyimpan skor/energi (`int`), posisi & timer (`float`), waktu presisi (`double`), status (`bool`), simbol peta (`char`), dan nama skin (`std::string`). |
| **Tipe Data (Primitif & Bentukan)** | `src/GameTypes.h` | `enum class GameState`, `struct GameConfig`, `struct Particle`, `struct StoryChapter`, `const int SCREEN_WIDTH` | `enum class` mengatur alur state game secara aman; `struct` mengelompokkan data konfigurasi, pemain, partikel, dan cerita; `const` menjaga nilai tetap. |
| **Operator dan Identifier** | `src/main.cpp`, `src/LevelData.cpp` | `updatePlayerPhysics()`, pengecekan input & collision di `main.cpp` | Menggunakan `+ - * / %` untuk fisika & skor, `== != < > <= >=` untuk batas grid & tabrakan, `&& || !` untuk input tombol & status shield, serta `+= -= ++ --`. |
| **Fungsi** | `src/main.cpp`, `src/AudioSystem.cpp`, `src/LevelData.cpp`, `src/GameRenderer.cpp` | `initPlayerForLevel()`, `updatePlayerPhysics()`, `spawnParticles()`, `linearSearchTerminal()`, `sortAndInsertHighScore()`, `generateWavFileIfMissing()` | Memecah logika menjadi fungsi `void` dan fungsi bertipe balik (`bool`, `int`, `StoryChapter`, `ThemePalette`) agar kode modular dan mudah dirawat. |
| **Array (1 Dimensi)** | `src/LevelData.h`, `src/LevelData.cpp` | `highScores[5]`, `skinNames[3]`, `itemPrices[3]`, `chapterCleared[5]` | Menyimpan 5 skor tertinggi (diurutkan dengan Bubble Sort), daftar nama skin, harga item Store, dan status kelulusan level. |
| **Array Multidimensi (2D Array)** | `src/LevelData.h`, `src/LevelData.cpp`, `src/GameRenderer.cpp` | `petaAktif[BARIS][KOLOM + 1]`, `chapterStats[3][4]` | `petaAktif` menyimpan grid papan PCB 13x25 yang dibaca dengan *nested loop* untuk rendering & collision; `chapterStats` menyimpan statistik tiap babak. |
