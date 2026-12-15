# Penjelasan Kode & Penerapan Materi C++ — PCB Circuit Runner

Dokumen ini merangkum struktur file, alur fungsi utama, serta penerapan konsep dasar C++ pada seluruh fitur terbaru di **PCB Circuit Runner (Raylib Edition)**.

---

## 1. Struktur File (`src/`)

- **`src/GameTypes.h`**: Definisi konstanta grid (`BARIS`, `KOLOM`), `enum class GameState`, `struct Player`, `struct StoreItem`, `struct VisualAssets`, dan `struct LevelConfig`.
- **`src/LevelData.h` & `src/LevelData.cpp`**: Menyimpan 10 level campaign, generator labirin acak (DFS Rekursif), validasi jalur dengan **BFS (Breadth-First Search)**, data katalog Store, fungsi **Linear Search** & **Bubble Sort**, serta **File I/O** (`savedata.txt` dan `highscore.txt`).
- **`src/GameRenderer.h` & `src/GameRenderer.cpp`**: Mengelola pemuatan/pembuatan aset visual (`Texture2D` untuk 5 skin elektron di `assets/skins/`), rendering papan PCB, animasi karakter, HUD, dialog cerita 2 tahap, serta **Electro Store** (kotak pencarian berbasis fokus, tombol `[X]`, dan preview sprite/ikon komposit).
- **`src/AudioSystem.h` & `src/AudioSystem.cpp`**: Pembangkitan otomatis efek suara `.wav` dan musik latar (`assets/audio/`).
- **`src/main.cpp`**: Game loop utama, state machine (`MENU`, `STORY_INTRO`, `PLAYING`, `STORE`, `PAUSED`, `GAME_OVER`, `CHAPTER_TRANSITION`, `ENDING`), input **Delayed Auto Shift (DAS)**, serta interaksi gameplay.

---

## 2. Alur Fungsi & Penerapan Materi C++

### A. File I/O (`savedata.txt` & `highscore.txt`)
- Menggunakan `<fstream>` (`std::ifstream` dan `std::ofstream`) di `LevelData.cpp` (`loadPlayerData`, `savePlayerData`, `loadHighScores`, `saveHighScore`).
- Menyimpan progres koin, upgrade permanen (`tierBattery`, `tierMotor`, `tierCoinBonus`), stok consumable, kepemilikan 5 skin, serta daftar skor tertinggi.

### B. Linear Search & Bubble Sort (Electro Store & High Score)
- **Linear Search** (`linearSearchStore`): Melakukan pencarian kata kunci secara sekuensial (case-insensitive) pada array `StoreItem` berdasarkan `searchQuery` yang diketik pemain.
- **Bubble Sort** (`sortStoreItems` & `saveHighScore`): Mengurutkan item Store berdasarkan harga termurah, termahal, atau abjad `A-Z`, serta mengurutkan Top 5 High Scores secara menurun.

### C. Validasi Peta dengan BFS (Breadth-First Search)
- Menggunakan antrean (`std::queue`) dan array `visited` pada `LevelData.cpp` untuk memastikan setiap level atau labirin acak memiliki jalur valid dari posisi awal pemain (`@`) menuju pintu keluar (`X`).

### D. Input Delayed Auto Shift (DAS) (`src/main.cpp`)
- Menggunakan dua timer bertipe `float`: `moveDelayTimer` (`0.20f` detik) dan `moveRepeatTimer` (`0.09f` detik).
- `IsKeyPressed`: Menggerakkan pemain langsung **1 blok** untuk belokan presisi dan mengaktifkan jeda awal `0.20s`.
- `IsKeyDown`: Setelah jeda awal habis, menggerakkan pemain secara berulang tiap `0.09s` agar meluncur mulus di lorong lurus.
- Saat semua tombol arah dilepas, kedua timer di-reset ke `0.0f`.

### E. Input Search Berbasis Fokus & Hapus Cepat (`src/GameRenderer.cpp`)
- State `bool isSearchFocused` mencegah ketikan keyboard (seperti shortcut `S`) langsung masuk ke kotak pencarian saat Store baru dibuka.
- Karakter (`GetCharPressed()`) hanya diterima saat kotak diklik (`isSearchFocused = true`), dan fokus otomatis mati saat klik di luar kotak atau menekan `ENTER`/`ESC`.
- Tombol `[X]` menghapus seluruh teks sekali klik, sedangkan `IsKeyDown(KEY_BACKSPACE)` menghapus karakter secara berkelanjutan tiap `0.05s` setelah delay awal `0.30s`.

### F. Animasi `Texture2D` & Preview Ikon Store (`src/GameRenderer.cpp`)
- 5 skin elektron dimuat sebagai `Texture2D` dan dirender dengan `DrawTexturePro` serta efek denyut/animasi berbasis `GetTime()` (`sinf`).
- Setiap kartu di Electro Store menampilkan kotak preview di sisi kiri (`drawStoreItemPreview`): sprite `Texture2D` untuk kategori Skin, dan gambar vektor komposit Raylib untuk kategori Upgrade, Consumable, serta Mystery Box.
