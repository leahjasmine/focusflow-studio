#include "../include/MusicPlayer.h"
#include "../include/Exceptions.h"
#include "../include/StringUtils.h"
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cwctype>

namespace FocusFlow {

namespace {

void initWavBuffer(std::vector<unsigned char>& buffer, int sampleRate, int numSamples) {
    int dataBytes = numSamples * 2;
    int riffSize  = 36 + dataBytes;
    buffer.resize(static_cast<size_t>(44 + dataBytes));

    auto put32 = [&](size_t off, uint32_t v) { std::memcpy(&buffer[off], &v, 4); };
    auto put16 = [&](size_t off, uint16_t v) { std::memcpy(&buffer[off], &v, 2); };

    std::memcpy(&buffer[0], "RIFF", 4);
    put32(4, static_cast<uint32_t>(riffSize));
    std::memcpy(&buffer[8], "WAVEfmt ", 8);
    put32(16, 16);
    put16(20, 1);
    put16(22, 1);
    put32(24, static_cast<uint32_t>(sampleRate));
    put32(28, static_cast<uint32_t>(sampleRate * 2));
    put16(32, 2);
    put16(34, 16);
    std::memcpy(&buffer[36], "data", 4);
    put32(40, static_cast<uint32_t>(dataBytes));
}

std::wstring extractFileStem(const std::wstring& path) {
    size_t slash = path.find_last_of(L"\\/");
    std::wstring name = (slash != std::wstring::npos) ? path.substr(slash + 1) : path;
    size_t dot = name.find_last_of(L'.');
    if (dot != std::wstring::npos && dot > 0) {
        name = name.substr(0, dot);
    }
    return name;
}

std::wstring extractLowerExt(const std::wstring& path) {
    size_t dot = path.find_last_of(L'.');
    if (dot == std::wstring::npos) return L"";
    std::wstring ext = path.substr(dot);
    for (wchar_t& c : ext) c = static_cast<wchar_t>(std::towlower(c));
    return ext;
}

} // namespace

MusicPlayer::MusicPlayer()
    : currentIndex_(0),
      playing_(false),
      mciOpened_(false) {
    buildBuiltinAcousticWaves();

    // 默认内置 4 首五月天氛围治愈纯享曲目
    tracks_.push_back({L"知足 · 星空木吉他指弹",   L"MojoCabin Acoustic · 温柔晚风", L"", 0});
    tracks_.push_back({L"倔强 · 破晓电钢琴伴奏",   L"Mayday 5525 · 满血充电",        L"", 1});
    tracks_.push_back({L"突然好想你 · 暖木八音盒", L"StayReal Lofi · 深夜疗愈",       L"", 2});
    tracks_.push_back({L"干杯 · 小木屋营火律动",   L"MojoFamily Party · 轻松摇摆",   L"", 3});
}

MusicPlayer::~MusicPlayer() {
    stop();
}

void MusicPlayer::synthesizeProgression(std::vector<unsigned char>& outWav,
                                        const double chords[4][4],
                                        double tempoSecPerChord,
                                        int instrumentStyle) {
    // 合成 4 小节无缝循环的温暖多声部木吉他/电钢琴分解和弦 (22050 Hz)
    const int sr = 22050;
    const double totalSec = tempoSecPerChord * 4.0;
    const int totalSamples = static_cast<int>(sr * totalSec);
    initWavBuffer(outWav, sr, totalSamples);

    int16_t* pcm = reinterpret_cast<int16_t*>(&outWav[44]);
    std::vector<float> mix(static_cast<size_t>(totalSamples), 0.0f);
    const double pi2 = 6.283185307179586;

    // 8 拍分解音型顺序：根音 -> 五音 -> 三音 -> 高八度音 -> 三音 -> 五音 -> 高音 -> 三音
    const int pattern[8] = {0, 1, 2, 3, 2, 1, 3, 2};

    for (int bar = 0; bar < 4; ++bar) {
        double barStart = bar * tempoSecPerChord;
        double stepSec  = tempoSecPerChord / 8.0;

        // 温暖低音根音铺底 Pad
        double bassFreq = chords[bar][0] * 0.5;
        int bStartIdx = static_cast<int>(barStart * sr);
        int bEndIdx   = (std::min)(totalSamples, static_cast<int>((barStart + tempoSecPerChord) * sr));
        for (int s = bStartIdx; s < bEndIdx; ++s) {
            double lt = static_cast<double>(s - bStartIdx) / sr;
            double padEnv = std::sin(3.14159265 * (lt / tempoSecPerChord));
            double bassWave = std::sin(pi2 * bassFreq * lt) * 0.16 * padEnv;
            mix[static_cast<size_t>(s)] += static_cast<float>(bassWave);
        }

        // 分解拨弦颗粒
        for (int step = 0; step < 8; ++step) {
            double noteFreq = chords[bar][pattern[step]];
            double noteStart = barStart + step * stepSec;
            double ringDur = stepSec * 2.4; // 余音自然交叠，模拟木屋混响

            int nSamples = static_cast<int>(ringDur * sr);
            int startSample = static_cast<int>(noteStart * sr);

            for (int k = 0; k < nSamples; ++k) {
                double nt = static_cast<double>(k) / sr;
                double attack = (k < 180) ? (static_cast<double>(k) / 180.0) : 1.0;
                double decayRate = (instrumentStyle == 2) ? 3.2 : 2.3;
                double env = attack * std::exp(-nt * decayRate);

                double tone = 0.0;
                if (instrumentStyle == 0 || instrumentStyle == 3) {
                    // 温暖木吉他泛音叠加
                    tone = 0.65 * std::sin(pi2 * noteFreq * nt) +
                           0.24 * std::sin(pi2 * noteFreq * 2.0 * nt) * std::exp(-nt * 3.5) +
                           0.08 * std::sin(pi2 * noteFreq * 3.0 * nt) * std::exp(-nt * 5.0);
                } else if (instrumentStyle == 1) {
                    // Rhodes 暖心电钢琴音色
                    tone = 0.72 * std::sin(pi2 * noteFreq * nt + 0.25 * std::sin(pi2 * noteFreq * nt)) +
                           0.18 * std::sin(pi2 * noteFreq * 2.0 * nt);
                } else {
                    // 清澈八音盒泛音
                    tone = 0.75 * std::sin(pi2 * noteFreq * nt) +
                           0.20 * std::sin(pi2 * noteFreq * 4.0 * nt) * std::exp(-nt * 6.0);
                }

                // 跨循环边界尾音无缝回卷到开头，彻底消除 Loop 接缝断音！
                int dstIdx = (startSample + k) % totalSamples;
                mix[static_cast<size_t>(dstIdx)] += static_cast<float>(tone * env * 0.26);
            }
        }
    }

    for (int i = 0; i < totalSamples; ++i) {
        float v = mix[static_cast<size_t>(i)];
        if (v > 0.95f) v = 0.95f;
        if (v < -0.95f) v = -0.95f;
        pcm[i] = static_cast<int16_t>(v * 18000.0f);
    }
}

void MusicPlayer::buildBuiltinAcousticWaves() {
    // 1. 《知足》风 C - G - Am7 - F 温暖大调指弹
    const double c1[4][4] = {
        {261.63, 329.63, 392.00, 523.25}, // C
        {246.94, 293.66, 392.00, 493.88}, // G/B
        {220.00, 261.63, 329.63, 392.00}, // Am7
        {174.61, 261.63, 349.23, 440.00}  // Fadd9
    };
    synthesizeProgression(builtinWavs_[0], c1, 2.0, 0);

    // 2. 《倔强》风 D - A - Bm7 - G 昂扬电钢琴
    const double c2[4][4] = {
        {293.66, 369.99, 440.00, 587.33}, // D
        {220.00, 329.63, 440.00, 554.37}, // A
        {246.94, 293.66, 369.99, 440.00}, // Bm7
        {196.00, 293.66, 392.00, 587.33}  // G
    };
    synthesizeProgression(builtinWavs_[1], c2, 1.85, 1);

    // 3. 《突然好想你》风 F - C/E - Dm7 - Bb 治愈八音盒
    const double c3[4][4] = {
        {174.61, 261.63, 349.23, 523.25}, // F
        {164.81, 261.63, 329.63, 523.25}, // C/E
        {293.66, 349.23, 440.00, 523.25}, // Dm7
        {233.08, 293.66, 349.23, 466.16}  // Bb
    };
    synthesizeProgression(builtinWavs_[2], c3, 2.1, 2);

    // 4. 《干杯》风 G - D/F# - Em7 - Cadd9 轻快营火吉他
    const double c4[4][4] = {
        {196.00, 293.66, 392.00, 587.33}, // G
        {185.00, 293.66, 369.99, 587.33}, // D/F#
        {164.81, 246.94, 392.00, 587.33}, // Em7
        {261.63, 329.63, 392.00, 587.33}  // Cadd9
    };
    synthesizeProgression(builtinWavs_[3], c4, 1.65, 3);
}

void MusicPlayer::setPlaylist(const std::vector<MusicTrack>& tracks) {
    stop();
    if (!tracks.empty()) {
        tracks_ = tracks;
        currentIndex_ = 0;
    }
}

int MusicPlayer::addLocalTrack(const std::wstring& fullPath) {
    std::wstring clean = StringUtils::trim(fullPath);
    if (clean.empty()) {
        throw InvalidInputException("所选音频文件路径不能为空！");
    }

    DWORD attr = GetFileAttributesW(clean.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY)) {
        throw FileStorageException("本地音频文件不存在或无法读取: " + StringUtils::toUtf8(clean));
    }

    std::wstring ext = extractLowerExt(clean);
    if (ext != L".mp3" && ext != L".wav" && ext != L".wma" && ext != L".mid") {
        throw InvalidInputException("不支持的音频格式 (" + StringUtils::toUtf8(ext) +
                                    ")，请选择 .mp3 / .wav / .wma 音乐文件！");
    }

    MusicTrack tr;
    tr.title         = extractFileStem(clean);
    tr.subtitle      = L"本地导入单曲 (" + ext + L")";
    tr.filePath      = clean;
    tr.builtinPreset = -1;

    tracks_.push_back(tr);
    return static_cast<int>(tracks_.size()) - 1;
}

void MusicPlayer::closeMciDevice() {
    if (mciOpened_) {
        mciSendStringW(L"stop focusflow_cabin_bgm", nullptr, 0, nullptr);
        mciSendStringW(L"close focusflow_cabin_bgm", nullptr, 0, nullptr);
        mciOpened_ = false;
    }
}

void MusicPlayer::playLocalMci(const std::wstring& path) {
    closeMciDevice();
    PlaySoundW(nullptr, nullptr, 0);

    std::wstring openCmd = L"open \"" + path + L"\" alias focusflow_cabin_bgm";
    MCIERROR err = mciSendStringW(openCmd.c_str(), nullptr, 0, nullptr);
    if (err != 0) {
        wchar_t errDesc[256] = {0};
        mciGetErrorStringW(err, errDesc, 255);
        throw MediaPlaybackException("无法解码或打开本地音乐文件: " + StringUtils::toUtf8(errDesc));
    }
    mciOpened_ = true;

    // 优先尝试循环播放，若部分 WAV 驱动不支持 repeat 参数则自动降级普通播放
    if (mciSendStringW(L"play focusflow_cabin_bgm repeat", nullptr, 0, nullptr) != 0) {
        if (mciSendStringW(L"play focusflow_cabin_bgm", nullptr, 0, nullptr) != 0) {
            closeMciDevice();
            throw MediaPlaybackException("启动音频播放失败: " + StringUtils::toUtf8(path));
        }
    }
}

void MusicPlayer::playTrackAt(int index) {
    if (tracks_.empty()) {
        throw OutOfBoundsException("当前音乐小木屋歌单为空！");
    }
    if (index < 0 || index >= static_cast<int>(tracks_.size())) {
        throw OutOfBoundsException("歌单切歌下标越界: index=" + std::to_string(index));
    }

    currentIndex_ = index;
    const MusicTrack& tr = tracks_[static_cast<size_t>(currentIndex_)];

    if (!tr.filePath.empty()) {
        playLocalMci(tr.filePath);
    } else {
        closeMciDevice();
        int preset = tr.builtinPreset;
        if (preset < 0 || preset > 3) preset = 0;
        PlaySoundW(reinterpret_cast<LPCWSTR>(builtinWavs_[preset].data()),
                   nullptr, SND_MEMORY | SND_ASYNC | SND_LOOP | SND_NODEFAULT);
    }
    playing_ = true;
}

void MusicPlayer::play() {
    if (tracks_.empty()) return;
    if (currentIndex_ < 0 || currentIndex_ >= static_cast<int>(tracks_.size())) {
        currentIndex_ = 0;
    }
    playTrackAt(currentIndex_);
}

void MusicPlayer::pause() {
    if (!playing_) return;
    if (mciOpened_) {
        mciSendStringW(L"pause focusflow_cabin_bgm", nullptr, 0, nullptr);
    } else {
        PlaySoundW(nullptr, nullptr, 0);
    }
    playing_ = false;
}

void MusicPlayer::stop() {
    closeMciDevice();
    PlaySoundW(nullptr, nullptr, 0);
    playing_ = false;
}

void MusicPlayer::togglePlayPause() {
    if (playing_) {
        pause();
    } else {
        if (mciOpened_) {
            if (mciSendStringW(L"resume focusflow_cabin_bgm", nullptr, 0, nullptr) == 0) {
                playing_ = true;
                return;
            }
        }
        play();
    }
}

void MusicPlayer::nextTrack() {
    if (tracks_.empty()) return;
    int next = (currentIndex_ + 1) % static_cast<int>(tracks_.size());
    playTrackAt(next);
}

void MusicPlayer::prevTrack() {
    if (tracks_.empty()) return;
    int n = static_cast<int>(tracks_.size());
    int prev = (currentIndex_ - 1 + n) % n;
    playTrackAt(prev);
}

const MusicTrack* MusicPlayer::getCurrentTrack() const {
    if (tracks_.empty() || currentIndex_ < 0 || currentIndex_ >= static_cast<int>(tracks_.size())) {
        return nullptr;
    }
    return &tracks_[static_cast<size_t>(currentIndex_)];
}

std::wstring MusicPlayer::getNowPlayingDisplay() const {
    const MusicTrack* tr = getCurrentTrack();
    if (!tr) return L"暂无曲目";
    return (playing_ ? L"♪ 正在播放: " : L"❚❚ 已暂停: ") + tr->title;
}

} // namespace FocusFlow
