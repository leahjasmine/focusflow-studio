#include "../include/AmbientAudio.h"
#include <windows.h>
#include <mmsystem.h>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace FocusFlow {

namespace {

void writeWavHeader(std::vector<unsigned char>& buffer, int sampleRate, int numSamples) {
    int dataBytes = numSamples * 2; // 16-bit mono PCM
    int riffSize  = 36 + dataBytes;
    buffer.resize(static_cast<size_t>(44 + dataBytes));

    auto put32 = [&](size_t offset, uint32_t val) {
        std::memcpy(&buffer[offset], &val, 4);
    };
    auto put16 = [&](size_t offset, uint16_t val) {
        std::memcpy(&buffer[offset], &val, 2);
    };

    std::memcpy(&buffer[0], "RIFF", 4);
    put32(4, static_cast<uint32_t>(riffSize));
    std::memcpy(&buffer[8], "WAVEfmt ", 8);
    put32(16, 16);
    put16(20, 1); // PCM
    put16(22, 1); // Mono
    put32(24, static_cast<uint32_t>(sampleRate));
    put32(28, static_cast<uint32_t>(sampleRate * 2));
    put16(32, 2);
    put16(34, 16);
    std::memcpy(&buffer[36], "data", 4);
    put32(40, static_cast<uint32_t>(dataBytes));
}

} // namespace

AmbientAudio::AmbientAudio() : rainPlaying_(false) {
    buildRainWaveBuffer();
    buildChimeWaveBuffer();
}

AmbientAudio::~AmbientAudio() {
    PlaySoundW(nullptr, nullptr, 0);
}

void AmbientAudio::buildRainWaveBuffer() {
    // 合成 4 秒无缝淡入淡出衔接的柔和棕/粉红滤波雨声 (22050 Hz)
    const int sampleRate = 22050;
    const int seconds    = 4;
    const int totalSamples = sampleRate * seconds;
    writeWavHeader(rainWavData_, sampleRate, totalSamples);

    int16_t* pcm = reinterpret_cast<int16_t*>(&rainWavData_[44]);
    uint32_t seed = 20261210u;
    float lp1 = 0.0f;
    float lp2 = 0.0f;

    // 先生成带额外预热的序列，首尾交叉淡化消除循环接缝咔哒声
    std::vector<float> raw(static_cast<size_t>(totalSamples + 4096), 0.0f);
    for (size_t i = 0; i < raw.size(); ++i) {
        seed = seed * 1664525u + 1013904223u;
        float white = (static_cast<float>((seed >> 8) & 0xFFFF) / 32768.0f) - 1.0f;
        // 双阶低通滤波模拟柔和窗外绵密细雨声（去掉刺耳高频嘶嘶声）
        lp1 = lp1 * 0.86f + white * 0.14f;
        lp2 = lp2 * 0.72f + lp1 * 0.28f;
        raw[i] = lp2;
    }

    const int crossLen = 2048;
    for (int i = 0; i < totalSamples; ++i) {
        float sample = raw[static_cast<size_t>(i + 2048)];
        if (i < crossLen) {
            float alpha = static_cast<float>(i) / static_cast<float>(crossLen);
            sample = sample * alpha + raw[static_cast<size_t>(totalSamples + 2048 + i)] * (1.0f - alpha);
        }
        int val = static_cast<int>(sample * 5200.0f); // 温和护耳音量
        if (val > 32000) val = 32000;
        if (val < -32000) val = -32000;
        pcm[i] = static_cast<int16_t>(val);
    }
}

void AmbientAudio::buildChimeWaveBuffer() {
    // 合成 1.1 秒温暖治愈的双音风铃提示音 (C5 523.25Hz -> G5 783.99Hz)
    const int sampleRate = 22050;
    const int totalSamples = static_cast<int>(sampleRate * 1.1);
    writeWavHeader(chimeWavData_, sampleRate, totalSamples);

    int16_t* pcm = reinterpret_cast<int16_t*>(&chimeWavData_[44]);
    const double pi2 = 6.283185307179586;

    for (int i = 0; i < totalSamples; ++i) {
        double t = static_cast<double>(i) / static_cast<double>(sampleRate);
        double env1 = std::exp(-t * 4.5);
        double wave = std::sin(pi2 * 523.25 * t) * env1 * 0.55;
        if (t > 0.18) {
            double t2 = t - 0.18;
            double env2 = std::exp(-t2 * 3.8);
            wave += std::sin(pi2 * 783.99 * t2) * env2 * 0.55;
        }
        // 渐入防爆音
        if (i < 220) {
            wave *= (static_cast<double>(i) / 220.0);
        }
        int val = static_cast<int>(wave * 12000.0);
        if (val > 32000) val = 32000;
        if (val < -32000) val = -32000;
        pcm[i] = static_cast<int16_t>(val);
    }
}

void AmbientAudio::toggleRainNoise() {
    setRainNoiseEnabled(!rainPlaying_);
}

void AmbientAudio::setRainNoiseEnabled(bool enabled) {
    rainPlaying_ = enabled;
    if (rainPlaying_ && !rainWavData_.empty()) {
        PlaySoundW(reinterpret_cast<LPCWSTR>(rainWavData_.data()),
                   nullptr, SND_MEMORY | SND_ASYNC | SND_LOOP | SND_NODEFAULT);
    } else {
        PlaySoundW(nullptr, nullptr, 0);
    }
}

void AmbientAudio::playCompletionChime() {
    if (!chimeWavData_.empty()) {
        PlaySoundW(reinterpret_cast<LPCWSTR>(chimeWavData_.data()),
                   nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
        // 若此前开着白噪音，在单次风铃后标记需用户再点或由界面定时器恢复
        rainPlaying_ = false;
    }
}

} // namespace FocusFlow
