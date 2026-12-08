#include "audio3d.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace caro::view3d {
namespace {
constexpr int RATE = 22050;
constexpr float TAU = 6.28318530718f;

float midiHz(int note) { return 440.0f * std::pow(2.0f, (note - 69) / 12.0f); }
float square(float phase, float duty = 0.5f) { return std::fmod(phase, 1.0f) < duty ? 1.0f : -1.0f; }
float triangle(float phase) { float p = std::fmod(phase, 1.0f); return 4.0f * std::fabs(p - 0.5f) - 1.0f; }

struct Noise { std::uint32_t s{0x1234567u}; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s & 0xFFFF) / 32768.0f - 1.0f; } };

// Ghi một nốt vào buffer với bao hình ADSR đơn giản.
void addTone(std::vector<float>& buf, float start, float dur, float hz, float vol, int wave, float duty = 0.5f,
             float slide = 0.0f) {
    const int a = static_cast<int>(start * RATE), n = static_cast<int>(dur * RATE);
    float phase = 0.0f;
    for (int i = 0; i < n && a + i < static_cast<int>(buf.size()); ++i) {
        const float t = static_cast<float>(i) / RATE;
        const float f = hz * (1.0f + slide * t / std::max(dur, 0.001f));
        phase += f / RATE;
        const float att = std::min(1.0f, t / 0.005f);
        const float rel = std::min(1.0f, (dur - t) / 0.03f);
        const float env = att * std::max(0.0f, rel) * (1.0f - 0.35f * t / dur);
        const float v = wave == 0 ? square(phase, duty) : wave == 1 ? triangle(phase) : std::sin(phase * TAU);
        buf[a + i] += v * vol * env;
    }
}
void addNoise(std::vector<float>& buf, float start, float dur, float vol, float decay, Noise& nz) {
    const int a = static_cast<int>(start * RATE), n = static_cast<int>(dur * RATE);
    for (int i = 0; i < n && a + i < static_cast<int>(buf.size()); ++i) {
        const float t = static_cast<float>(i) / RATE;
        buf[a + i] += nz.next() * vol * std::exp(-t * decay);
    }
}
void addKick(std::vector<float>& buf, float start, float vol) {
    const int a = static_cast<int>(start * RATE), n = static_cast<int>(0.16f * RATE);
    float phase = 0.0f;
    for (int i = 0; i < n && a + i < static_cast<int>(buf.size()); ++i) {
        const float t = static_cast<float>(i) / RATE;
        phase += (55.0f + 110.0f * std::exp(-t * 35.0f)) / RATE;
        buf[a + i] += std::sin(phase * TAU) * vol * std::exp(-t * 18.0f);
    }
}

std::vector<short> toPcm(const std::vector<float>& f) {
    float peak = 0.0001f;
    for (float v : f) peak = std::max(peak, std::fabs(v));
    const float gain = peak > 0.95f ? 0.95f / peak : 1.0f;
    std::vector<short> pcm(f.size());
    for (std::size_t i = 0; i < f.size(); ++i) pcm[i] = static_cast<short>(std::clamp(f[i] * gain, -1.0f, 1.0f) * 32000.0f);
    return pcm;
}

Sound makeSound(const std::vector<float>& f) {
    std::vector<short> pcm = toPcm(f);
    Wave w{};
    w.frameCount = static_cast<unsigned int>(pcm.size());
    w.sampleRate = RATE;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = pcm.data();
    return LoadSoundFromWave(w); // raylib sao chép dữ liệu
}

void put32(std::vector<unsigned char>& v, std::uint32_t x) { for (int i = 0; i < 4; ++i) v.push_back((x >> (8 * i)) & 0xFF); }
void put16(std::vector<unsigned char>& v, std::uint16_t x) { v.push_back(x & 0xFF); v.push_back(x >> 8); }

std::vector<unsigned char> wavBytes(const std::vector<short>& pcm) {
    std::vector<unsigned char> v;
    const std::uint32_t dataBytes = static_cast<std::uint32_t>(pcm.size() * 2);
    v.insert(v.end(), {'R', 'I', 'F', 'F'}); put32(v, 36 + dataBytes);
    v.insert(v.end(), {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '}); put32(v, 16);
    put16(v, 1); put16(v, 1); put32(v, RATE); put32(v, RATE * 2); put16(v, 2); put16(v, 16);
    v.insert(v.end(), {'d', 'a', 't', 'a'}); put32(v, dataBytes);
    const std::size_t at = v.size();
    v.resize(at + dataBytes);
    std::memcpy(v.data() + at, pcm.data(), dataBytes);
    return v;
}

// Nhạc nền 8-bit: 8 ô nhịp Am - F - C - G, 112 BPM, móc đơn. Giai điệu do nhóm tự soạn.
std::vector<float> composeMusic() {
    const float eighth = 60.0f / 112.0f / 2.0f;
    static const int melody[64] = {
        69, 72, 76, 72, 74, 72, 69, 0,  69, 72, 76, 79, 76, 74, 72, 0,
        65, 69, 72, 69, 72, 74, 72, 69, 77, 76, 74, 72, 69, 0,  72, 0,
        72, 76, 79, 76, 74, 76, 72, 0,  67, 72, 76, 74, 72, 69, 67, 0,
        71, 74, 79, 74, 76, 74, 71, 0,  74, 76, 79, 81, 79, 76, 74, 0};
    static const int roots[8] = {45, 45, 41, 41, 48, 48, 43, 43};
    std::vector<float> buf(static_cast<std::size_t>(64 * eighth * RATE) + RATE / 4, 0.0f);
    Noise nz;
    for (int i = 0; i < 64; ++i) {
        const float t = i * eighth;
        if (melody[i]) addTone(buf, t, eighth * 0.92f, midiHz(melody[i]), 0.16f, 0, 0.25f);
        const int root = roots[i / 8];
        addTone(buf, t, eighth * 0.85f, midiHz(i % 2 ? root + 12 : root), 0.26f, 1);
        if (i % 4 == 0) addKick(buf, t, 0.45f);
        if (i % 2 == 1) addNoise(buf, t, 0.05f, 0.06f, 90.0f, nz);
        if (i % 8 == 4) addNoise(buf, t, 0.12f, 0.12f, 30.0f, nz); // snare
        // Hợp âm rải nhẹ ở quãng cao làm nền.
        if (i % 2 == 0) addTone(buf, t, eighth * 0.5f, midiHz(root + 24 + (i % 4 ? 7 : 3)), 0.05f, 0, 0.5f);
    }
    buf.resize(static_cast<std::size_t>(64 * eighth * RATE)); // lặp liền mạch
    return buf;
}
} // namespace

void Audio::init() {
    InitAudioDevice();
    ok = IsAudioDeviceReady();
    if (!ok) return;
    Noise nz;
    auto len = [](float s) { return std::vector<float>(static_cast<std::size_t>(s * RATE), 0.0f); };

    // Tiếng "cộc" gỗ khi đặt quân: sin trầm + nhiễu ngắn. X và O khác cao độ.
    for (int k = 0; k < 2; ++k) {
        auto b = len(0.22f);
        addTone(b, 0, 0.2f, k == 0 ? 330.0f : 262.0f, 0.7f, 2, 0.5f, -0.4f);
        addTone(b, 0, 0.06f, k == 0 ? 990.0f : 784.0f, 0.18f, 0, 0.5f);
        addNoise(b, 0, 0.05f, 0.35f, 120.0f, nz);
        sounds[k] = makeSound(b);
    }
    { auto b = len(0.07f); addTone(b, 0, 0.06f, 1320.0f, 0.35f, 0, 0.5f); sounds[2] = makeSound(b); }
    { auto b = len(0.04f); addTone(b, 0, 0.03f, 1760.0f, 0.12f, 1); sounds[3] = makeSound(b); }
    { // Thắng: hợp âm rải đi lên + nốt dài.
        auto b = len(1.3f);
        const int notes[] = {72, 76, 79, 84, 79, 84};
        for (int i = 0; i < 4; ++i) addTone(b, i * 0.11f, 0.14f, midiHz(notes[i]), 0.35f, 0, 0.5f);
        addTone(b, 0.48f, 0.7f, midiHz(88), 0.32f, 0, 0.25f);
        addTone(b, 0.48f, 0.7f, midiHz(76), 0.25f, 1);
        sounds[4] = makeSound(b);
    }
    { // Thua: đi xuống, giảm dần.
        auto b = len(1.2f);
        const int notes[] = {67, 63, 60};
        for (int i = 0; i < 3; ++i) addTone(b, i * 0.22f, 0.24f, midiHz(notes[i]), 0.35f, 0, 0.5f);
        addTone(b, 0.66f, 0.5f, midiHz(55), 0.4f, 1, 0.5f, -0.06f);
        sounds[5] = makeSound(b);
    }
    { auto b = len(0.7f); addTone(b, 0, 0.2f, midiHz(67), 0.3f, 0); addTone(b, 0.24f, 0.4f, midiHz(67), 0.3f, 1); sounds[6] = makeSound(b); }
    { auto b = len(0.3f); addTone(b, 0, 0.08f, 880.0f, 0.3f, 0, 0.5f); addTone(b, 0.12f, 0.08f, 880.0f, 0.3f, 0, 0.5f); sounds[7] = makeSound(b); }
    { auto b = len(0.2f); addTone(b, 0, 0.18f, 660.0f, 0.3f, 1, 0.5f, -0.5f); sounds[8] = makeSound(b); }
    { auto b = len(0.9f); addNoise(b, 0, 0.9f, 0.6f, 5.0f, nz); addKick(b, 0, 0.5f); sounds[9] = makeSound(b); }

    musicWav = wavBytes(toPcm(composeMusic()));
    music = LoadMusicStreamFromMemory(".wav", musicWav.data(), static_cast<int>(musicWav.size()));
    musicLoaded = IsMusicValid(music);
    if (musicLoaded) {
        music.looping = true;
        SetMusicVolume(music, 0.35f);
        PlayMusicStream(music);
    }
}

void Audio::update() {
    if (!ok || !musicLoaded) return;
    if (musicOn) {
        if (!IsMusicStreamPlaying(music)) ResumeMusicStream(music);
        UpdateMusicStream(music);
    } else if (IsMusicStreamPlaying(music)) {
        PauseMusicStream(music);
    }
}

void Audio::play(Sfx s, float pitch) {
    if (!ok || !sfxOn) return;
    Sound& snd = sounds[static_cast<int>(s)];
    SetSoundPitch(snd, pitch);
    PlaySound(snd);
}

void Audio::shutdown() {
    if (!ok) return;
    if (musicLoaded) UnloadMusicStream(music);
    for (auto& s : sounds) UnloadSound(s);
    CloseAudioDevice();
    ok = false;
}

} // namespace caro::view3d
