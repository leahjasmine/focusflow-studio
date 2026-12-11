#ifndef FOCUSFLOW_FILE_STORAGE_H
#define FOCUSFLOW_FILE_STORAGE_H

#include "MusicPlayer.h"
#include "StudyTasks.h"
#include <memory>
#include <string>
#include <vector>

namespace FocusFlow {

struct FocusSessionRecord {
    std::wstring finishedAt;  // "YYYY-MM-DD HH:MM"
    std::wstring sceneName;   // 自习室场景名
    std::wstring taskTitle;   // 专注的考研任务标题
    std::wstring subjectTag;  // 科目 #标签
    int durationMinutes = 25; // 专注分钟数
    int earnedPoints    = 30; // 场景多态加成后获得的专注积分
};

struct UserRoomConfig {
    int activeSceneIndex     = 0;
    int defaultFocusMinutes  = 25;
    int totalFocusPoints     = 120;
    int totalPomodoroCount   = 6;
    std::wstring examDate    = L"2026-12-20"; // 默认考研初试目标日
};

/**
 * @brief 文件流数据持久化类 (FileStorage)
 * 基于标准 C++ <fstream> (std::ifstream / std::ofstream) 实现：
 * 1. 多态学习任务列表的保存与工厂恢复 (tasks.dat)
 * 2. 专注历史打卡记录的读写 (history.dat)
 * 3. 用户自习室场景与考研目标日配置的读写 (config.dat)
 * 4. 五月天音乐小木屋自定义歌单的持久化读写 (playlist.dat)
 * 5. 考研专注打卡统计周报导出 (.csv，UTF-8 BOM 兼容 Excel)
 */
class FileStorage {
public:
    static void saveTasks(const std::string& path,
                          const std::vector<std::unique_ptr<StudyTask>>& tasks);
    static std::vector<std::unique_ptr<StudyTask>> loadTasks(const std::string& path);

    static void saveHistory(const std::string& path,
                            const std::vector<FocusSessionRecord>& records);
    static std::vector<FocusSessionRecord> loadHistory(const std::string& path);

    static void saveConfig(const std::string& path, const UserRoomConfig& cfg);
    static UserRoomConfig loadConfig(const std::string& path);

    static void savePlaylist(const std::string& path,
                             const std::vector<MusicTrack>& tracks);
    static std::vector<MusicTrack> loadPlaylist(const std::string& path);

    static void exportReportCsv(const std::string& csvPath,
                                const std::vector<std::unique_ptr<StudyTask>>& tasks,
                                const std::vector<FocusSessionRecord>& records);

    static bool fileExists(const std::string& path);
    static void ensureParentDir(const std::string& path);
};

} // namespace FocusFlow

#endif // FOCUSFLOW_FILE_STORAGE_H
