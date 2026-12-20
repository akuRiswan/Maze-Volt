#ifndef AUDIO_SYSTEM_H
#define AUDIO_SYSTEM_H

#include "raylib.h"
#include <string>

// ============================================================================
// [MATERI: Fungsi]
// Deklarasi fungsi-fungsi modular untuk mengelola sistem audio (SFX & BGM)
// termasuk pembangkitan file .wav otomatis jika aset audio belum tersedia.
// ============================================================================
struct AudioSystem {
    Sound sfxJump;
    Sound sfxCoin;
    Sound sfxHit;
    Sound sfxMenu;
    Sound sfxLevelUp;
    Sound sfxTick;
    Music bgmMusic;
    bool audioReady;
    bool muted;
};

// Inisialisasi perangkat audio dan memuat/membuat file .wav
void initAudioSystem(AudioSystem& audio);

// Memperbarui stream musik latar (BGM) setiap frame
void updateAudioSystem(AudioSystem& audio);

// Membersihkan memori audio saat game ditutup
void unloadAudioSystem(AudioSystem& audio);

// Fungsi pemutar efek suara spesifik
void playSfxJump(const AudioSystem& audio);
void playSfxCoin(const AudioSystem& audio);
void playSfxHit(const AudioSystem& audio);
void playSfxMenu(const AudioSystem& audio);
void playSfxLevelUp(const AudioSystem& audio);
void playSfxTick(const AudioSystem& audio);

#endif
