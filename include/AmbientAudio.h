#ifndef FOCUSFLOW_AMBIENT_AUDIO_H
#define FOCUSFLOW_AMBIENT_AUDIO_H

#include <vector>

namespace FocusFlow {

/**
 * @brief 原生程序化环境白噪音与风铃提示音合成器 (AmbientAudio)
 * 无需任何外部音频文件，纯 C++ 内存合成平滑滤波雨声白噪音与大三和弦提示音，
 * 通过 Windows 标准多媒体库 winmm.lib (PlaySoundW) 异步循环播放
 */
class AmbientAudio {
public:
    AmbientAudio();
    ~AmbientAudio();

    void toggleRainNoise();
    void setRainNoiseEnabled(bool enabled);
    bool isRainNoisePlaying() const { return rainPlaying_; }

    // 播放清脆柔和的番茄钟完成提示和弦（播放完若原本开启雨声则自动恢复雨声）
    void playCompletionChime();

private:
    void buildRainWaveBuffer();
    void buildChimeWaveBuffer();

    std::vector<unsigned char> rainWavData_;
    std::vector<unsigned char> chimeWavData_;
    bool rainPlaying_;
};

} // namespace FocusFlow

#endif // FOCUSFLOW_AMBIENT_AUDIO_H
