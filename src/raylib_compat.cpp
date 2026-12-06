// ============================================================================
// Kompatibilitas toolchain
// ----------------------------------------------------------------------------
// libraylib.a bawaan proyek ini dibangun dengan MinGW-w64 versi lama yang
// memanggil simbol "stat64i32". Toolchain MinGW-w64 modern (misalnya GCC 14
// dari Code::Blocks) menyediakan simbol tersebut dengan nama "_stat64i32".
// Fungsi kecil ini menjembatani perbedaan nama simbol agar link statis
// terhadap lib/libraylib.a tetap berhasil.
//
// File ini tidak memengaruhi logika permainan dan aman diabaikan jika proyek
// dikompilasi dengan toolchain yang sudah kompatibel.
// ============================================================================
#if defined(_WIN32) && defined(__MINGW32__)

#include <sys/stat.h>

extern "C" int stat64i32(const char* path, struct _stat64i32* buffer)
{
    return _stat64i32(path, buffer);
}

#endif
