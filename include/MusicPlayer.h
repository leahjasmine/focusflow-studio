#ifndef FOCUSFLOW_MUSIC_PLAYER_H
#define FOCUSFLOW_MUSIC_PLAYER_H

#include <string>
#include <vector>

namespace FocusFlow {

struct MusicTrack {
    std::wstring title;     // 曲目名称
    std::wstring subtitle;  // 专辑/氛围描述
    std::wstring filePath;  // 空表示内置合成伴奏曲，非空表示用户导入的本地 MP3/WAV 绝对路径
    int builtinPreset = 0;  // 0~3 内置和弦伴奏编号
};

/**
 * @brief 五月天音乐小木屋播放器类 (MusicPlayer)
 * 职责清晰：
 * 1. 内置 4 首温暖多声部木吉他/电钢琴和弦分解伴奏（开箱即听，无需外部音频文件）
 * 2. 支持通过 Windows MCI 引擎导入并播放用户本地真实的 .mp3 / .wav / .wma 歌曲
 * 3. 提供播放/暂停/上一首/下一首状态管理，对损坏或不支持的音频路径抛出异常
 */
class MusicPlayer {
public:
    MusicPlayer();
    ~MusicPlayer();

    void setPlaylist(const std::vector<MusicTrack>& tracks);
    const std::vector<MusicTrack>& getPlaylist() const { return tracks_; }

    // 导入本地真实音频文件 (.mp3 / .wav / .wma)，校验存在性与扩展名，违规抛出异常
    int addLocalTrack(const std::wstring& fullPath);

    void playTrackAt(int index);
    void play();
    void pause();
    void stop();
    void togglePlayPause();
    void nextTrack();
    void prevTrack();

    bool isPlaying() const { return playing_; }
    int getCurrentIndex() const { return currentIndex_; }
    const MusicTrack* getCurrentTrack() const;
    std::wstring getNowPlayingDisplay() const;

private:
    void buildBuiltinAcousticWaves();
    void synthesizeProgression(std::vector<unsigned char>& outWav,
                               const double chords[4][4],
                               double tempoSecPerChord,
                               int instrumentStyle);
    void closeMciDevice();
    void playLocalMci(const std::wstring& path);

    std::vector<MusicTrack> tracks_;
    std::vector<unsigned char> builtinWavs_[4];
    int currentIndex_;
    bool playing_;
    bool mciOpened_;
};

} // namespace FocusFlow

#endif // FOCUSFLOW_MUSIC_PLAYER_H
