# PCB Circuit Runner (Raylib Edition)

**Pengembang:** Muhammad Riswansyah  
**NIM:** 2610819210009  
**Prodi:** S1 Rekayasa Elektro - Universitas Lambung Mangkurat (ULM)

## Sinopsis Cerita

Sistem kontrol utama pada papan PCB mengalami korsleting beruntun di 5 sektor sirkuit. Pemain berperan sebagai paket elektron (`@`) yang harus menstabilkan tegangan sistem melalui 3 babak cerita:

1. **Babak 1: Korsleting Gerbang Daya** (Level 1 & 2)
2. **Babak 2: Labirin Bus Data** (Level 3 & 4)
3. **Babak 3: Inti IC Processor** (Level 5)

## Fitur Utama

- **5 Level Campaign + Mode Labirin Acak (DFS Rekursif)**
- **Alur Cerita 3 Babak** dengan kotak dialog animasi _typewriter_ dan layar _ending_
- **Palet Warna Dinamis** yang berubah mengikuti tema setiap babak
- **Visual Prosedural Raylib & Dukungan Tekstur** (`logo.jpg` / `hud.jpg` opsional)
- **Animasi Halus Berbasis `GetFrameTime()`**: gerak interpolasi, lompat, partikel item/tabrakan, dan tombol hover/klik
- **Sistem Audio Otomatis**: membangkitkan file `.wav` (`jump.wav`, `coin.wav`, `hit.wav`, `menu.wav`, `levelup.wav`, `bgm.wav`) secara otomatis di `assets/audio/` jika belum tersedia
- **Electro Component Store** (`S` / `B`) & **Terminal Linear Search** (`T`) untuk membuka Gerbang (`G`)
- **Top 5 High Scores** dengan pengurutan _Bubble Sort_

## Kontrol Permainan

- `W / A / S / D` atau `Panah`: Menggerakkan elektron di papan PCB
- `Spasi`: Lompat visual
- `B`: Membuka Electro Component Store
- `P`: Pause / Jeda permainan
- `Enter` / Klik Tombol: Navigasi menu & lanjutkan dialog cerita

## Struktur Folder

```text
game/
├── build.bat
├── README.md
├── docs/
│   └── DOKUMENTASI_KODE_DAN_MATERI.md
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

Jalankan `build.bat` atau gunakan perintah berikut di terminal:

```bat
"C:\Program Files\CodeBlocks\MinGW\bin\g++.exe" -std=c++17 -O2 -Wall -Wextra -static -mwindows -static-libgcc -static-libstdc++ -Iinclude src\main.cpp src\AudioSystem.cpp src\LevelData.cpp src\GameRenderer.cpp src\raylib_compat.cpp -Llib -lraylib -lopengl32 -lgdi32 -lwinmm -o PCB_Circuit_Runner_Raylib.exe
```

> > > > > > > e91c3dd (init project import)
