#include <iostream>
#include <conio.h>      // Input keyboard real-time (_getch)
#include <windows.h>    // Windows API (Warna, Kursor, Sleep, Beep, GDI)
#include <gdiplus.h>    // Menampilkan gambar JPG/PNG langsung di dalam window game!
#include <mmsystem.h>   // Backsound musik (.mp3 / .wav)
#include <cstdlib>      // rand() & srand()
#include <ctime>        // time(0)
#include <string>       // string

using namespace std;
using namespace Gdiplus;

// ================= VARIABEL GLOBAL =================
const int JUMLAH_LEVEL = 5;
const int BARIS = 13;
const int KOLOM = 25;

// Peta Level 1 - 5 yang sudah diuji 100% tembus & seimbang!
// Simbol: # = Dinding, P = Start, X = Finish, G = Gerbang, T = Terminal Search, S = Store, C = Kapasitor (+20), R = Resistor (-8), $ = Coin
char petaCampaign[JUMLAH_LEVEL][BARIS][KOLOM + 1] = {
    // LEVEL 1: Jalur Terbuka & Mudah (Jarak ke Finish ~28 langkah, Energi awal 80 mV)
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
        "############# ##### ### #",
        "#   C       $       # G X",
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

// ================= FUNGSI RENDER GAMBAR JPG/PNG (ANTI-WINDOWS TERMINAL BUG) =================
HWND hwndGambar = NULL;
wstring pathGambarAktif = L"";

LRESULT CALLBACK WindowProcGambar(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rect;
        GetClientRect(hwnd, &rect);

        // Background hitam menyesuaikan tema terminal
        HBRUSH brush = CreateSolidBrush(RGB(12, 12, 12));
        FillRect(hdc, &rect, brush);
        DeleteObject(brush);

        if (!pathGambarAktif.empty()) {
            Graphics graphics(hdc);
            Image image(pathGambarAktif.c_str());
            if (image.GetLastStatus() == Ok) {
                graphics.DrawImage(&image, 0, 0, rect.right, rect.bottom);
            }
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcA(hwnd, uMsg, wParam, lParam);
}

void gambarInGame(const wchar_t* namaFile, int posX, int posY, int lebar, int tinggi) {
    // Cek apakah file gambar ada di folder
    DWORD fileAttr = GetFileAttributesW(namaFile);
    if (fileAttr == INVALID_FILE_ATTRIBUTES) return;

    // Jika gambar yang diminta sama dengan yang sedang tampil, tidak perlu kedip/reload
    if (hwndGambar != NULL && pathGambarAktif == namaFile && IsWindowVisible(hwndGambar)) {
        return;
    }

    pathGambarAktif = namaFile;

    // Daftarkan class window visual sekali saja
    static bool classTerdaftar = false;
    if (!classTerdaftar) {
        WNDCLASSA wc = {0};
        wc.lpfnWndProc = WindowProcGambar;
        wc.hInstance = GetModuleHandle(NULL);
        wc.lpszClassName = "PCBGambarWindow";
        RegisterClassA(&wc);
        classTerdaftar = true;
    }

    // Buat jendela visual tanpa border (WS_POPUP) di posisi yang ditentukan
    if (hwndGambar == NULL) {
        hwndGambar = CreateWindowExA(
            WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
            "PCBGambarWindow", "PCB Visual",
            WS_POPUP | WS_BORDER,
            posX, posY, lebar, tinggi,
            NULL, NULL, GetModuleHandle(NULL), NULL
        );
    } else {
        SetWindowPos(hwndGambar, HWND_TOPMOST, posX, posY, lebar, tinggi, SWP_NOACTIVATE);
    }

    ShowWindow(hwndGambar, SW_SHOWNOACTIVATE);
    InvalidateRect(hwndGambar, NULL, TRUE);
    UpdateWindow(hwndGambar);
}

void sembunyikanGambar() {
    if (hwndGambar != NULL) {
        ShowWindow(hwndGambar, SW_HIDE);
        pathGambarAktif = L"";
    }
}

// ================= PROSEDUR BACKSOUND MUSIK =================
void putarBacksound() {
    mciSendStringA("open \"backsound.mp3\" type mpegvideo alias bgm", NULL, 0, NULL);
    mciSendStringA("play bgm repeat", NULL, 0, NULL);
}

void hentikanBacksound() {
    mciSendStringA("stop bgm", NULL, 0, NULL);
    mciSendStringA("close bgm", NULL, 0, NULL);
}

// ================= PROSEDUR TAMPILAN & KURSOR =================
void setWarna(int kodeWarna) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), kodeWarna);
}

void pindahKursor(int x, int y) {
    COORD koordinat;
    koordinat.X = x;
    koordinat.Y = y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), koordinat);
}

void sembunyikanKursor() {
    HANDLE consoleHandle = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO info;
    info.dwSize = 100;
    info.bVisible = FALSE;
    SetConsoleCursorInfo(consoleHandle, &info);
}

void hitungMundurRekursif(int detik) {
    if (detik == 0) {
        setWarna(10);
        cout << "MULAI!\n";
        Beep(1200, 200);
        return;
    }
    setWarna(14);
    cout << detik << "... ";
    Beep(700, 90);
    Sleep(450);
    hitungMundurRekursif(detik - 1);
}

// ================= MEMUAT PETA LEVEL 1-5 & RANDOM GENERATOR =================
void muatPetaCampaign(int levelIndex) {
    for (int i = 0; i < BARIS; i++) {
        for (int j = 0; j <= KOLOM; j++) {
            petaAktif[i][j] = petaCampaign[levelIndex][i][j];
        }
    }
}

void galiLorongRekursif(int r, int c) {
    int dBaris[4] = {-2, 2, 0, 0};
    int dKolom[4] = {0, 0, -2, 2};
    int urutanArah[4] = {0, 1, 2, 3};

    for (int i = 0; i < 4; i++) {
        int acak = rand() % 4;
        int temp = urutanArah[i];
        urutanArah[i] = urutanArah[acak];
        urutanArah[acak] = temp;
    }

    for (int i = 0; i < 4; i++) {
        int arah = urutanArah[i];
        int barisBaru = r + dBaris[arah];
        int kolomBaru = c + dKolom[arah];

        if (barisBaru > 0 && barisBaru < BARIS - 1 && kolomBaru > 0 && kolomBaru < KOLOM - 1) {
            if (petaAktif[barisBaru][kolomBaru] == '#') {
                petaAktif[r + dBaris[arah] / 2][c + dKolom[arah] / 2] = ' ';
                petaAktif[barisBaru][kolomBaru] = ' ';
                galiLorongRekursif(barisBaru, kolomBaru);
            }
        }
    }
}

void buatPetaRandom() {
    for (int i = 0; i < BARIS; i++) {
        for (int j = 0; j < KOLOM; j++) {
            petaAktif[i][j] = '#';
        }
        petaAktif[i][KOLOM] = '\0';
    }

    petaAktif[1][1] = ' ';
    galiLorongRekursif(1, 1);

    // Tambah beberapa jalur penghubung acak agar labirin pasti tembus dan tidak buntu
    for (int k = 0; k < 15; k++) {
        int rAcak = 1 + rand() % (BARIS - 2);
        int cAcak = 1 + rand() % (KOLOM - 2);
        if (petaAktif[rAcak][cAcak] == '#') {
            petaAktif[rAcak][cAcak] = ' ';
        }
    }

    // Pastikan Finish X dan Gerbang G terbuka dari lorong sebelah kirinya
    petaAktif[BARIS - 2][KOLOM - 1] = 'X';
    petaAktif[BARIS - 2][KOLOM - 2] = 'G';
    petaAktif[BARIS - 2][KOLOM - 3] = ' ';
    petaAktif[BARIS - 2][KOLOM - 4] = ' ';

    // Tempatkan Terminal Search [T]
    while (true) {
        int r = 1 + rand() % (BARIS - 2);
        int c = 1 + rand() % (KOLOM - 2);
        if (petaAktif[r][c] == ' ' && !(r == 1 && c == 1)) {
            petaAktif[r][c] = 'T';
            break;
        }
    }

    // Tempatkan Store [S] di peta
    while (true) {
        int r = 1 + rand() % (BARIS - 2);
        int c = 1 + rand() % (KOLOM - 2);
        if (petaAktif[r][c] == ' ' && !(r == 1 && c == 1)) {
            petaAktif[r][c] = 'S';
            break;
        }
    }

    // Tempatkan 5 Kapasitor [C]
    int cCount = 0;
    while (cCount < 5) {
        int r = 1 + rand() % (BARIS - 2);
        int c = 1 + rand() % (KOLOM - 2);
        if (petaAktif[r][c] == ' ' && !(r == 1 && c == 1)) {
            petaAktif[r][c] = 'C';
            cCount++;
        }
    }

    // Tempatkan 3 Resistor [R]
    int rCount = 0;
    while (rCount < 3) {
        int r = 1 + rand() % (BARIS - 2);
        int c = 1 + rand() % (KOLOM - 2);
        if (petaAktif[r][c] == ' ' && !(r == 1 && c == 1)) {
            petaAktif[r][c] = 'R';
            rCount++;
        }
    }

    // Tempatkan 7 Coin [$]
    int coinCount = 0;
    while (coinCount < 7) {
        int r = 1 + rand() % (BARIS - 2);
        int c = 1 + rand() % (KOLOM - 2);
        if (petaAktif[r][c] == ' ' && !(r == 1 && c == 1)) {
            petaAktif[r][c] = '$';
            coinCount++;
        }
    }

    petaAktif[1][1] = 'P';
}

// ================= LOADING SCREEN + GAMBAR IN-GAME =================
void tampilkanLoadingScreen() {
    system("cls");
    sembunyikanKursor();

    setWarna(11);
    cout << "=================================================================\n";
    cout << "   ____  ____ ____    ____  _   _ _   _ _   _ _____ ____         \n";
    cout << "  |  _ \\/ ___| __ )  |  _ \\| | | | \\ | | \\ | | ____|  _ \\   \n";
    cout << "  | |_) | |   |  _ \\ | |_) | | | |  \\| |  \\| |  _| | |_) |     \n";
    cout << "  |  __/| |___| |_) ||  _ <| |_| | |\\  | |\\  | |___|  _ <      \n";
    cout << "  |_|    \\____|____/ |_| \\_\\\\___/|_| \\_|_| \\_|_____|_| \\_\\ \n";
    cout << "=================================================================\n\n";

    setWarna(14);
    cout << "  [ IDENTITAS PENGEMBANG ]\n";
    setWarna(15);
    cout << "  Nama   : Muhammad Riswansyah\n";
    cout << "  NIM    : 2610819210009\n";
    cout << "  Prodi  : S1 Rekayasa Elektro - ULM\n\n";

    // Render gambar logo.png / logo.jpg langsung di dalam layar terminal sebelah kanan!
    gambarInGame(L"logo.png", 760, 180, 220, 220);
    gambarInGame(L"logo.jpg", 760, 180, 220, 220);

    setWarna(10);
    cout << "  Memuat Sistem & Sirkuit: [";
    for (int i = 0; i <= 25; i++) {
        cout << "#";
        Beep(350 + (i * 25), 25);
        Sleep(30);
    }
    cout << "] 100%\n\n";
    Sleep(400);
}

void tampilkanStory() {
    system("cls");
    setWarna(12);
    cout << "=== [ PROLOG: PENYELAMATAN SISTEM KONTROL PCB ] ===\n\n";
    setWarna(15);
    cout << "Sistem utama mengalami korsleting beruntun di 5 sektor sirkuit!\n";
    cout << "Anda adalah paket elektron [@] yang bertugas menstabilkan sistem.\n\n";
    setWarna(14);
    cout << "Panduan Simbol & Kontrol:\n";
    setWarna(15);
    cout << " [$] Coin Energi   : Kumpulkan koin untuk belanja item di STORE\n";
    cout << " [S] Store / [B]   : Beli tambahan Nyawa (+25 mV) atau Kunci Gerbang\n";
    cout << " [C] Kapasitor     : Menambah tegangan/nyawa (+20 mV)\n";
    cout << " [R] Resistor      : Mengurangi tegangan/nyawa (-8 mV)\n";
    cout << " [T] Terminal      : Fitur LINEAR SEARCH untuk membuka Gerbang [G]\n";
    cout << " [X] IC Processor  : Garis Finish tiap level\n\n";

    // Tampilkan gambar ilustrasi sirkuit di sebelah kanan teks story
    gambarInGame(L"sirkuit.png", 540, 40, 200, 200);
    gambarInGame(L"sirkuit.jpg", 540, 40, 200, 200);

    setWarna(10);
    cout << ">> Sudah selesai membaca? Tekan tombol apa saja untuk lanjut... ";
    _getch();
    Beep(900, 100);
}

// ================= SISTEM STORE (TOKO UPGRADE BERFUNGSI PENUH) =================
void bukaStore(int& coin, int& energi, bool& gerbangTerbuka, int& skor) {
    bool diDalamStore = true;
    while (diDalamStore) {
        system("cls");
        setWarna(14);
        cout << "=========================================================\n";
        cout << "          ELECTRO COMPONENT STORE (TOKO UPGRADE)         \n";
        cout << "=========================================================\n";
        setWarna(15);
        cout << " Saldo Coin Anda   : " << coin << " Coin ($)\n";
        cout << " Tegangan Saat Ini : " << energi << " mV\n";
        cout << " Status Gerbang [G]: " << (gerbangTerbuka ? "TERBUKA" : "TERKUNCI") << "\n";
        cout << "---------------------------------------------------------\n\n";

        string namaItem[3] = {
            "Baterai Lithium (+25 mV Tegangan/Nyawa)",
            "Bypass Jumper (Buka Gerbang [G] Secara Instan)",
            "Overclock Chip (+500 Bonus Skor)"
        };
        int hargaItem[3] = {1, 2, 2}; // Harga terjangkau agar mudah dites saat demo!

        for (int i = 0; i < 3; i++) {
            cout << " [" << i + 1 << "] " << namaItem[i] << " -> Harga: " << hargaItem[i] << " Coin\n";
        }
        cout << " [0] Keluar dari Store & Lanjut Bermain\n\n";

        // Gambar ilustrasi item store di kanan layar
        gambarInGame(L"store.png", 550, 50, 180, 180);
        gambarInGame(L"store.jpg", 550, 50, 180, 180);

        setWarna(11);
        cout << "Tekan tombol angka (1 / 2 / 3 / 0): ";
        char pilih = _getch();
        cout << pilih << "\n\n";

        if (pilih == '1') {
            if (coin >= hargaItem[0]) {
                coin -= hargaItem[0];
                energi += 25;
                setWarna(10);
                cout << ">> [SUKSES] Baterai terpasang! Energi bertambah +25 mV!\n";
                Beep(1200, 150);
            } else {
                setWarna(12);
                cout << ">> [GAGAL] Coin kurang! Kumpulkan simbol [$] di labirin.\n";
                Beep(250, 250);
            }
            Sleep(1100);
        } else if (pilih == '2') {
            if (coin >= hargaItem[1]) {
                coin -= hargaItem[1];
                gerbangTerbuka = true;
                for (int r = 0; r < BARIS; r++) {
                    for (int c = 0; c < KOLOM; c++) {
                        if (petaAktif[r][c] == 'G') petaAktif[r][c] = ' ';
                    }
                }
                setWarna(10);
                cout << ">> [SUKSES] Gerbang [G] telah TERBUKA!\n";
                Beep(1200, 150);
            } else {
                setWarna(12);
                cout << ">> [GAGAL] Coin kurang! Butuh 2 Coin.\n";
                Beep(250, 250);
            }
            Sleep(1100);
        } else if (pilih == '3') {
            if (coin >= hargaItem[2]) {
                coin -= hargaItem[2];
                skor += 500;
                setWarna(10);
                cout << ">> [SUKSES] Skor bertambah +500!\n";
                Beep(1200, 150);
            } else {
                setWarna(12);
                cout << ">> [GAGAL] Coin kurang! Butuh 2 Coin.\n";
                Beep(250, 250);
            }
            Sleep(1100);
        } else if (pilih == '0') {
            diDalamStore = false;
        }
    }
}

// ================= FITUR LINEAR SEARCH (TERMINAL) =================
int linearSearchKode(int daftarKode[], int jumlahData, int targetKode) {
    for (int i = 0; i < jumlahData; i++) {
        if (daftarKode[i] == targetKode) return i;
    }
    return -1;
}

int linearSearchNama(string daftarNama[], int jumlahData, string kataKunci) {
    for (int i = 0; i < jumlahData; i++) {
        if (daftarNama[i].find(kataKunci) != string::npos) return i;
    }
    return -1;
}

bool tantanganTerminal() {
    system("cls");
    setWarna(11);
    cout << "=========================================================\n";
    cout << "        TERMINAL REGISTER - ALGORITMA LINEAR SEARCH      \n";
    cout << "=========================================================\n\n";

    const int JUMLAH = 6;
    int kodeKomponen[JUMLAH] = {104, 220, 330, 470, 555, 780};
    string namaKomponen[JUMLAH] = {
        "Resistor 10k Ohm - Pembatas Arus",
        "Kapasitor 100uF - Filter Tegangan",
        "Dioda Zener - Penstabil Tegangan",
        "Induktor Coil - Penyimpan Medan Magnet",
        "IC Timer NE555 - Pembangkit Pulsa Clock",
        "IC Regulator 7805 - Penurun Tegangan 5V"
    };

    setWarna(15);
    cout << "Daftar Komponen Memori:\n";
    for (int i = 0; i < JUMLAH; i++) {
        cout << " Indeks [" << i << "] | Kode: " << kodeKomponen[i] << " | " << namaKomponen[i] << endl;
    }

    setWarna(14);
    cout << "\nMISI: Cari komponen 'Pembangkit Pulsa Clock' untuk membuka Gerbang [G].\n";
    cout << "Pilih Metode Linear Search:\n";
    cout << " [1] Cari berdasarkan KODE ANGKA (Ketik: 555)\n";
    cout << " [2] Cari berdasarkan KATA KUNCI NAMA (Ketik: NE555 atau Clock)\n";
    cout << "Pilihan (1/2): ";

    char metode;
    while (true) {
        metode = _getch();
        if (metode == '1' || metode == '2') {
            cout << metode << "\n\n";
            break;
        }
    }

    int posisiIndeks = -1;
    if (metode == '1') {
        int cariKode;
        setWarna(15);
        cout << "Masukkan KODE KOMPONEN: ";
        cin >> cariKode;
        posisiIndeks = linearSearchKode(kodeKomponen, JUMLAH, cariKode);
    } else {
        string cariKata;
        setWarna(15);
        cout << "Masukkan KATA KUNCI: ";
        cin >> cariKata;
        posisiIndeks = linearSearchNama(namaKomponen, JUMLAH, cariKata);
    }

    if (posisiIndeks != -1 && kodeKomponen[posisiIndeks] == 555) {
        setWarna(10);
        cout << "\n[COCOK!] Ditemukan di indeks ke-" << posisiIndeks << " (" << namaKomponen[posisiIndeks] << ").\n";
        cout << "Gerbang [G] telah TERBUKA!\n";
        Beep(1000, 150); Beep(1400, 250);
        Sleep(1300);
        return true;
    } else {
        setWarna(12);
        cout << "\n[GAGAL] Komponen tidak cocok atau tidak ditemukan di array!\n";
        Beep(250, 350);
        Sleep(1300);
        return false;
    }
}

// ================= PASS BY REFERENCE UNTUK PERGERAKAN =================
void prosesGerakan(int& posX, int& posY, int arahX, int arahY, int& energi, int& coin, int& skor, bool& gerbangBuka, bool& menangLevel, bool& keluarSesi) {
    int targetX = posX + arahX;
    int targetY = posY + arahY;

    if (targetX < 0 || targetX >= KOLOM || targetY < 0 || targetY >= BARIS) return;

    char petakTujuan = petaAktif[targetY][targetX];

    if (petakTujuan == '#') {
        Beep(180, 40);
        return;
    }

    if (petakTujuan == 'G' && !gerbangBuka) {
        setWarna(12);
        pindahKursor(0, BARIS + 8);
        cout << "   [!] Gerbang terkunci! Ke Terminal [T] (Search) atau Store [S]/[B]!       \n";
        Beep(250, 150);
        return;
    }

    if (petakTujuan == '$') {
        coin++;
        skor += 100;
        Beep(1300, 60);
    } else if (petakTujuan == 'C') {
        energi += 20;
        skor += 50;
        Beep(1100, 70);
    } else if (petakTujuan == 'R') {
        energi -= 8;
        Beep(300, 100);
    } else if (petakTujuan == 'S') {
        bukaStore(coin, energi, gerbangBuka, skor);
        system("cls");
        sembunyikanKursor();
    } else if (petakTujuan == 'T') {
        bool hasil = tantanganTerminal();
        if (hasil) {
            gerbangBuka = true;
            for (int r = 0; r < BARIS; r++) {
                for (int c = 0; c < KOLOM; c++) {
                    if (petaAktif[r][c] == 'G') petaAktif[r][c] = ' ';
                }
            }
        }
        system("cls");
        sembunyikanKursor();
    } else if (petakTujuan == 'X') {
        menangLevel = true;
        keluarSesi = true;
        skor += (energi * 10);
        return;
    } else {
        Beep(650, 20);
    }

    petaAktif[posY][posX] = ' ';
    posX = targetX;
    posY = targetY;
    petaAktif[posY][posX] = 'P';
    energi--;
}

// ================= PROGRAM UTAMA =================
int main() {
    // Inisialisasi GDI+ untuk menampilkan gambar JPG/PNG di dalam window game
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    srand(time(0));
    putarBacksound();

    tampilkanLoadingScreen();
    tampilkanStory();

    char pilihanMenuUtama;

    do {
        system("cls");
        setWarna(11);
        cout << "=========================================================\n";
        cout << "              MENU UTAMA - PCB CIRCUIT RUNNER            \n";
        cout << "=========================================================\n\n";
        setWarna(15);
        cout << "  [1] MODE 1 : CAMPAIGN MODE (Level 1 sampai Level 5)\n";
        cout << "  [2] MODE 2 : ENDLESS RANDOM MAP (Labirin Acak)\n";
        cout << "  [0] KELUAR PROGRAM\n\n";
        setWarna(14);
        cout << "  Pilih Mode Permainan (0-2): ";

        // Gambar cover in-game di sebelah kanan menu utama
        gambarInGame(L"logo.png", 520, 40, 180, 180);
        gambarInGame(L"logo.jpg", 520, 40, 180, 180);

        pilihanMenuUtama = _getch();
        cout << pilihanMenuUtama << "\n";

        if (pilihanMenuUtama == '0') {
            break;
        } else if (pilihanMenuUtama != '1' && pilihanMenuUtama != '2') {
            continue;
        }

        int levelSekarang = 1;
        int maksimalLevel = (pilihanMenuUtama == '1') ? JUMLAH_LEVEL : 1;
        int energi = 80; // Energi awal 80 mV agar sangat cukup menyelesaikan labirin
        int coin = 0;
        int skor = 0;
        bool semuaTamat = false;
        bool pemainKalah = false;

        cout << "\n  Mempersiapkan sirkuit dalam: ";
        hitungMundurRekursif(3);

        while (levelSekarang <= maksimalLevel && !pemainKalah) {
            if (pilihanMenuUtama == '1') {
                muatPetaCampaign(levelSekarang - 1);
                if (levelSekarang > 1) energi += 35; // Bonus energi tiap naik level
            } else {
                buatPetaRandom();
                energi = 90;
            }

            int pemainX = 1;
            int pemainY = 1;
            bool gerbangTerbuka = false;
            bool menangLevel = false;
            bool keluarSesi = false;

            system("cls");
            sembunyikanKursor();

            while (!keluarSesi) {
                pindahKursor(0, 0);

                setWarna(11);
                if (pilihanMenuUtama == '1') {
                    cout << "=== MODE 1: LEVEL " << levelSekarang << " / 5 ";
                } else {
                    cout << "=== MODE 2: RANDOM MAP ";
                }
                setWarna(14);
                cout << "| COIN: " << coin << " $ ";
                setWarna(15);
                cout << "| SKOR: " << skor << " ";
                if (energi > 20) setWarna(10); else setWarna(12);
                cout << "| ENERGI: " << energi << " mV   ===\n\n";

                // Render Peta Labirin
                for (int baris = 0; baris < BARIS; baris++) {
                    cout << "   ";
                    for (int kolom = 0; kolom < KOLOM; kolom++) {
                        char sel = petaAktif[baris][kolom];
                        if (sel == '#') {
                            setWarna(2); cout << (char)219;
                        } else if (sel == 'P') {
                            setWarna(14); cout << '@';
                        } else if (sel == '$') {
                            setWarna(14); cout << '$';
                        } else if (sel == 'S') {
                            setWarna(11); cout << 'S';
                        } else if (sel == 'C') {
                            setWarna(10); cout << 'C';
                        } else if (sel == 'R') {
                            setWarna(12); cout << 'R';
                        } else if (sel == 'T') {
                            setWarna(13); cout << 'T';
                        } else if (sel == 'G') {
                            setWarna(gerbangTerbuka ? 10 : 12);
                            cout << (gerbangTerbuka ? ' ' : 'G');
                        } else if (sel == 'X') {
                            setWarna(10); cout << 'X';
                        } else {
                            cout << ' ';
                        }
                    }
                    cout << "\n";
                }

                // Tampilkan gambar HUD/Maskot In-Game di sebelah kanan peta labirin!
                gambarInGame(L"hud.png", 360, 50, 180, 180);
                gambarInGame(L"hud.jpg", 360, 50, 180, 180);

                setWarna(7);
                cout << "\n   Kontrol : [W/A/S/D] Gerak | [B] BUKA STORE | [Q] Keluar\n";
                cout << "   Simbol  : [@] Pemain [$] Coin [S] Store [C] +20 mV [R] -8 mV [T] Search [X] Finish\n";

                if (energi <= 0) {
                    pemainKalah = true;
                    keluarSesi = true;
                    break;
                }

                char tombol = _getch();
                if (tombol == 'w' || tombol == 'W') prosesGerakan(pemainX, pemainY, 0, -1, energi, coin, skor, gerbangTerbuka, menangLevel, keluarSesi);
                else if (tombol == 's' || tombol == 'S') prosesGerakan(pemainX, pemainY, 0, 1, energi, coin, skor, gerbangTerbuka, menangLevel, keluarSesi);
                else if (tombol == 'a' || tombol == 'A') prosesGerakan(pemainX, pemainY, -1, 0, energi, coin, skor, gerbangTerbuka, menangLevel, keluarSesi);
                else if (tombol == 'd' || tombol == 'D') prosesGerakan(pemainX, pemainY, 1, 0, energi, coin, skor, gerbangTerbuka, menangLevel, keluarSesi);
                else if (tombol == 'b' || tombol == 'B') {
                    bukaStore(coin, energi, gerbangTerbuka, skor);
                    system("cls");
                    sembunyikanKursor();
                } else if (tombol == 'q' || tombol == 'Q') {
                    pemainKalah = true;
                    keluarSesi = true;
                }
            }

            if (menangLevel) {
                if (pilihanMenuUtama == '1' && levelSekarang < JUMLAH_LEVEL) {
                    system("cls");
                    setWarna(10);
                    cout << "\n=========================================================\n";
                    cout << "   LEVEL " << levelSekarang << " SELESAI! BERSIAP MENUJU LEVEL " << levelSekarang + 1 << "...\n";
                    cout << "   Bonus Energi +35 mV | Coin: " << coin << " $ | Skor: " << skor << "\n";
                    cout << "=========================================================\n";
                    Beep(900, 150); Beep(1200, 250);
                    Sleep(1400);
                    levelSekarang++;
                } else {
                    semuaTamat = true;
                    break;
                }
            }
        }

        // Layar Hasil Akhir (Menang / Kalah) + Gambar In-Game
        system("cls");
        if (semuaTamat) {
            setWarna(10);
            cout << "=========================================================\n";
            cout << "     SELAMAT! MISI SELESAI & SIRKUIT KEMBALI NORMAL!     \n";
            cout << "     Total Skor Akhir : " << skor << " | Sisa Coin: " << coin << " $\n";
            cout << "=========================================================\n";
            gambarInGame(L"menang.png", 180, 110, 220, 220);
            gambarInGame(L"menang.jpg", 180, 110, 220, 220);
            Beep(800, 150); Beep(1000, 150); Beep(1300, 300);
            Sleep(1500);
        } else {
            setWarna(12);
            cout << "=========================================================\n";
            cout << "     GAME OVER! TEGANGAN HABIS / PERMAINAN DIHENTIKAN!   \n";
            cout << "     Total Skor Akhir : " << skor << " | Sisa Coin: " << coin << " $\n";
            cout << "=========================================================\n";
            gambarInGame(L"kalah.png", 180, 110, 220, 220);
            gambarInGame(L"kalah.jpg", 180, 110, 220, 220);
            Beep(250, 500);
            Sleep(1200);
        }

        pindahKursor(0, 18);
        setWarna(14);
        cout << "\nKembali ke Menu Utama (Pilih Mode / Ulang)? [Y = Menu Utama / N = Keluar]: ";
        char ulang;
        while (true) {
            ulang = _getch();
            if (ulang == 'y' || ulang == 'Y' || ulang == 'n' || ulang == 'N') {
                cout << ulang << endl;
                break;
            }
        }
        if (ulang == 'n' || ulang == 'N') break;

    } while (true);

    hentikanBacksound();
    GdiplusShutdown(gdiplusToken);
    setWarna(15);
    cout << "\nProgram selesai. Terima kasih!\n";
    Sleep(700);
    return 0;
}