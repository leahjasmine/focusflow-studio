#ifndef FOCUSFLOW_EXCEPTIONS_H
#define FOCUSFLOW_EXCEPTIONS_H

#include <stdexcept>
#include <string>

namespace FocusFlow {

/**
 * @brief 专注自习室系统自定义异常基类（继承自 std::runtime_error）
 */
class FocusException : public std::runtime_error {
public:
    FocusException(const std::string& category, const std::string& detail)
        : std::runtime_error("[" + category + "] " + detail),
          category_(category),
          detail_(detail) {}

    virtual ~FocusException() noexcept = default;

    const std::string& getCategory() const noexcept { return category_; }
    const std::string& getDetail() const noexcept { return detail_; }
    virtual std::string getErrorCode() const noexcept { return "ERR_FOCUS_BASE"; }

private:
    std::string category_;
    std::string detail_;
};

/**
 * @brief 非法输入异常（如空任务名、倒计时分钟数 <=0 或 >240、非数字输入、非法考研日期格式、不支持的音频格式）
 */
class InvalidInputException : public FocusException {
public:
    explicit InvalidInputException(const std::string& detail)
        : FocusException("非法输入异常", detail) {}

    std::string getErrorCode() const noexcept override { return "ERR_INVALID_INPUT"; }
};

/**
 * @brief 文件流读写异常（如存档文件打开失败、损坏字段列数不匹配、CSV 文件被占用、歌曲文件不存在）
 */
class FileStorageException : public FocusException {
public:
    explicit FileStorageException(const std::string& detail)
        : FocusException("文件流持久化异常", detail) {}

    std::string getErrorCode() const noexcept override { return "ERR_FILE_STORAGE"; }
};

/**
 * @brief 越界访问异常（如访问不存在的任务下标、空歌单越界索引）
 */
class OutOfBoundsException : public FocusException {
public:
    explicit OutOfBoundsException(const std::string& detail)
        : FocusException("越界访问异常", detail) {}

    std::string getErrorCode() const noexcept override { return "ERR_OUT_OF_BOUNDS"; }
};

/**
 * @brief 音乐播放异常（MCI 多媒体设备打开失败、解码器不支持、播放命令执行失败）
 */
class MediaPlaybackException : public FocusException {
public:
    explicit MediaPlaybackException(const std::string& detail)
        : FocusException("音乐播放异常", detail) {}

    std::string getErrorCode() const noexcept override { return "ERR_MEDIA_PLAYBACK"; }
};

} // namespace FocusFlow

#endif // FOCUSFLOW_EXCEPTIONS_H
