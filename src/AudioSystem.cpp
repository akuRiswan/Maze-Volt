#include "AudioSystem.h"
#include <cmath>
#include <cstdint>
#include <fstream>
#include <direct.h>

// Konstanta matematika PI untuk sintesis gelombang suara sinus
const double AUDIO_PI = 3.14159265358979323846;

// Fungsi internal untuk memastikan folder assets/audio tersedia
static void ensureAudioDir() {
    _mkdir("assets");
    _mkdir("assets/audio");
}

// ============================================================================
// [MATERI: Fungsi]
// Fungsi pembangkit file .wav sederhana secara prosedural menggunakan C++.
// Jika file .wav belum ada di folder assets/audio/, fungsi ini menulis
// header RIFF/WAVE standar (PCM 16-bit mono, 22050 Hz) beserta data gelombang.
// ============================================================================
static void generateWavFileIfMissing(const std::string& path, float freqStart, float freqEnd, float durationSec, float volume, bool isBgm) {
    std::ifstream checkFile(path.c_str(), std::ios::binary);
    if (checkFile.good()) {
        checkFile.close();
        return; // File sudah ada, tidak perlu dibuat ulang
    }
    checkFile.close();

    const int sampleRate = 22050;
    int numSamples = static_cast<int>(sampleRate * durationSec);
    int dataSize = numSamples * 2; // 16-bit = 2 byte per sampel
    int chunkSize = 36 + dataSize;

    std::ofstream out(path.c_str(), std::ios::binary);
    if (!out.is_open()) return;

    // Header RIFF
    out.write("RIFF", 4);
    out.write(reinterpret_cast<const char*>(&chunkSize), 4);
    out.write("WAVE", 4);

    // Subchunk1: fmt
    out.write("fmt ", 4);
    int subchunk1Size = 16;
    short audioFormat = 1; // PCM
    short numChannels = 1; // Mono
    int byteRate = sampleRate * 2;
    short blockAlign = 2;
    short bitsPerSample = 16;
    out.write(reinterpret_cast<const char*>(&subchunk1Size), 4);
    out.write(reinterpret_cast<const char*>(&audioFormat), 2);
    out.write(reinterpret_cast<const char*>(&numChannels), 2);
    out.write(reinterpret_cast<const char*>(&sampleRate), 4);
    out.write(reinterpret_cast<const char*>(&byteRate), 4);
    out.write(reinterpret_cast<const char*>(&blockAlign), 2);
    out.write(reinterpret_cast<const char*>(&bitsPerSample), 2);

    // Subchunk2: data
    out.write("data", 4);
    out.write(reinterpret_cast<const char*>(&dataSize), 4);

    // Nada arpeggio sederhana untuk BGM
    const float bgmNotes[4] = { 220.0f, 277.18f, 329.63f, 440.0f };

    for (int i = 0; i < numSamples; i++) {
        float t = static_cast<float>(i) / static_cast<float>(sampleRate);
        float progress = static_cast<float>(i) / static_cast<float>(numSamples);

        float freq = freqStart + (freqEnd - freqStart) * progress;
        float env = 1.0f - progress; // Fade out alami

        if (isBgm) {
            int noteIdx = (i / (sampleRate / 4)) % 4;
            freq = bgmNotes[noteIdx];
            env = 0.6f + 0.4f * std::sin(2.0f * static_cast<float>(AUDIO_PI) * 2.0f * t);
        }

        double sampleVal = std::sin(2.0 * AUDIO_PI * freq * t) * volume * env;
        short pcmSample = static_cast<short>(sampleVal * 32767.0);
        out.write(reinterpret_cast<const char*>(&pcmSample), 2);
    }

    out.close();
}

void initAudioSystem(AudioSystem& audio) {
    audio.audioReady = false;
    audio.muted = false;

    ensureAudioDir();

    // Buat file WAV otomatis jika belum ada di folder assets/audio/
    generateWavFileIfMissing("assets/audio/jump.wav", 320.0f, 680.0f, 0.14f, 0.35f, false);
    generateWavFileIfMissing("assets/audio/coin.wav", 780.0f, 1180.0f, 0.12f, 0.35f, false);
    generateWavFileIfMissing("assets/audio/hit.wav", 240.0f, 85.0f, 0.22f, 0.45f, false);
    generateWavFileIfMissing("assets/audio/menu.wav", 520.0f, 620.0f, 0.08f, 0.28f, false);
    generateWavFileIfMissing("assets/audio/levelup.wav", 440.0f, 880.0f, 0.35f, 0.40f, false);
    generateWavFileIfMissing("assets/audio/tick.wav", 180.0f, 120.0f, 0.05f, 0.12f, false);
    generateWavFileIfMissing("assets/audio/bgm.wav", 220.0f, 220.0f, 4.0f, 0.14f, true);

    InitAudioDevice();
    if (IsAudioDeviceReady()) {
        audio.sfxJump = LoadSound("assets/audio/jump.wav");
        audio.sfxCoin = LoadSound("assets/audio/coin.wav");
        audio.sfxHit = LoadSound("assets/audio/hit.wav");
        audio.sfxMenu = LoadSound("assets/audio/menu.wav");
        audio.sfxLevelUp = LoadSound("assets/audio/levelup.wav");
        audio.sfxTick = LoadSound("assets/audio/tick.wav");
        audio.bgmMusic = LoadMusicStream("assets/audio/bgm.wav");
        audio.bgmMusic.looping = true;
        PlayMusicStream(audio.bgmMusic);
        SetMusicVolume(audio.bgmMusic, 0.35f);
        audio.audioReady = true;
    }
}

void updateAudioSystem(AudioSystem& audio) {
    if (!audio.audioReady) return;
    if (!audio.muted) {
        UpdateMusicStream(audio.bgmMusic);
    }
}

void unloadAudioSystem(AudioSystem& audio) {
    if (!audio.audioReady) return;
    UnloadSound(audio.sfxJump);
    UnloadSound(audio.sfxCoin);
    UnloadSound(audio.sfxHit);
    UnloadSound(audio.sfxMenu);
    UnloadSound(audio.sfxLevelUp);
    UnloadSound(audio.sfxTick);
    UnloadMusicStream(audio.bgmMusic);
    CloseAudioDevice();
    audio.audioReady = false;
}

void playSfxJump(const AudioSystem& audio) {
    if (audio.audioReady && !audio.muted) PlaySound(audio.sfxJump);
}

void playSfxCoin(const AudioSystem& audio) {
    if (audio.audioReady && !audio.muted) PlaySound(audio.sfxCoin);
}

void playSfxHit(const AudioSystem& audio) {
    if (audio.audioReady && !audio.muted) PlaySound(audio.sfxHit);
}

void playSfxMenu(const AudioSystem& audio) {
    if (audio.audioReady && !audio.muted) PlaySound(audio.sfxMenu);
}

void playSfxLevelUp(const AudioSystem& audio) {
    if (audio.audioReady && !audio.muted) PlaySound(audio.sfxLevelUp);
}

void playSfxTick(const AudioSystem& audio) {
    if (audio.audioReady && !audio.muted) PlaySound(audio.sfxTick);
}
