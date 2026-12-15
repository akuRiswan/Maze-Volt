# Maze-Volt (Raylib Edition)

**Pengembang:** Muhammad Riswansyah  
**NIM:** 2610819210009  
**Prodi:** S1 Rekayasa Elektro - Universitas Lambung Mangkurat (ULM)

## Sinopsis Cerita

Sistem kontrol utama pada papan PCB mengalami korsleting beruntun di 10 sektor sirkuit. Pemain berperan sebagai paket elektron (`@`) yang harus menstabilkan tegangan sistem melalui 3 babak:

1. **Babak 1: Kalibrasi Tegangan** (Level 1-3)
2. **Babak 2: Labirin Bus Data** (Level 4-7)
3. **Babak 3: Inti IC Processor** (Level 8-10)

Energi awal campaign adalah **120 mV** dan sisa energi dibawa ke level berikutnya, bukan diisi ulang. Kapasitor `[C]` memulihkan hingga **35 mV** (tidak melebihi kapasitas baterai); resistor `[R]` mengurangi energi. Koin awal adalah **0**. Gerbang Level 2 dan 7 hanya dapat dibuka dengan membeli kunci di Electro Store `[S]`; level lain menyediakan Terminal `[T]` sebagai jalur pembuka gerbang.

Jika energi habis dan pemain memilih **Retry**, level dimulai ulang dengan **60 mV** (kapasitas maksimum tetap mengikuti upgrade baterai).

Upgrade **Efisiensi Motor** tidak mengubah jarak gerak: karakter tetap bergerak satu petak tiap langkah, tetapi tiap tier membuat biaya 1 energi berlaku lebih jarang (Tier 1: 1 energi per 2 langkah). **Bonus Koin** menambah 1 koin untuk setiap tier setiap kali mengambil koin `[$]`, termasuk yang dikumpulkan Volt Magnet. HUD menampilkan jumlah stok item, level upgrade, serta countdown God Mode dan Magnet.

## Fitur Utama

- **10 Level Campaign + Mode Labirin Acak (DFS Rekursif)**
- **Alur Cerita 3 Babak** dengan kotak dialog animasi _typewriter_ dan layar _ending_
- **Palet Warna Dinamis** yang berubah mengikuti tema setiap babak
- **Visual Prosedural Raylib & Dukungan Tekstur** (`logo.jpg` / `hud.jpg` opsional)
- **Animasi Halus Berbasis `GetFrameTime()`**: gerak interpolasi, lompat, partikel item/tabrakan, dan tombol hover/klik
- **Sistem Audio Otomatis**: membangkitkan file `.wav` (`jump.wav`, `coin.wav`, `hit.wav`, `menu.wav`, `levelup.wav`, `bgm.wav`) secara otomatis di `assets/audio/` jika belum tersedia
- **Electro Component Store** (tile `S` saat bermain, atau tombol `S` di menu) dengan **Search Bar berbasis fokus** (klik kotak untuk mengetik, tombol `[X]`, hapus tahan `Backspace`), **Sorting** (Default, Termurah, Termahal, A-Z), dan **Preview Sprite/Ikon** di setiap kartu item
- **Kontrol Grid Presisi (DAS / Delayed Auto Shift)**: 1 ketukan (`Tap`) berpindah tepat 1 blok, sedangkan menahan tombol (`Hold`) meluncur mulus setelah jeda awal `0.20s`
- **Top 5 High Scores** dengan pengurutan _Bubble Sort_ & penyimpanan permanen (`savedata.txt`, `highscore.txt`)

### Ekonomi campaign

- Hadiah koin level meningkat dari 9-26 koin, kecuali Level 1 yang memberi 12 koin untuk menyiapkan pembelian kunci Level 2.
- Isi energi +25 mV: 10 koin; Kunci Gerbang: 14 koin; Shield 8 detik: 12 koin.
- Battery Recharge: 12 koin; Overclock Shield: 14 koin; Volt Magnet: 10 koin.
- Upgrade permanen dan skin lebih mahal; harga upgrade meningkat tiap tier dan Mystery Circuit Box naik 5 koin tiap pembelian.

## Kontrol Permainan

- `W / A / S / D` atau `Panah`: Menggerakkan elektron di papan PCB
- `1`, `2`, `3`: Mengaktifkan item consumable (Battery Recharge, Overclock Shield, Volt Magnet)
- `S` (di menu): Membuka Electro Component Store
- `P` / `ESC`: Pause / Lanjut permainan (atau tutup Store)
- `Enter` / Klik Tombol: Navigasi menu & lanjutkan dialog cerita

## Struktur Folder

```text
game/
├── build.bat
├── README.md
├── docs/
│   ├── DOKUMENTASI_KODE_DAN_MATERI.md
│   └── PENJELASAN_KODE.md
├── include/          (Header Raylib)
├── lib/              (Library statis Raylib)
└── src/
    ├── main.cpp
    ├── GameTypes.h
    ├── AudioSystem.h / AudioSystem.cpp
    ├── LevelData.h / LevelData.cpp
    ├── GameRenderer.h / GameRenderer.cpp
    └── raylib_compat.cpp
```

## Perintah Kompilasi (MinGW / VS Code)

Jalankan `build.bat` atau gunakan perintah berikut di terminal. Hasil kompilasi bernama `Maze-Volt.exe`:

```bat
"C:\Program Files\CodeBlocks\MinGW\bin\g++.exe" -std=c++17 -O2 -Wall -Wextra -static -mwindows -static-libgcc -static-libstdc++ -Iinclude src\main.cpp src\AudioSystem.cpp src\LevelData.cpp src\GameRenderer.cpp src\raylib_compat.cpp -Llib -lraylib -lopengl32 -lgdi32 -lwinmm -o Maze-Volt.exe
```

### Reset data pengujian

Tutup game, lalu hapus `savedata.txt` dan `highscore.txt` di folder kerja game. Saat dijalankan kembali, progres dimulai dengan 0 koin, skin awal, dan seluruh high score 0.
