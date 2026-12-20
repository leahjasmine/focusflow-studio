#ifndef FOCUSFLOW_STUDY_ROOM_MANAGER_H
#define FOCUSFLOW_STUDY_ROOM_MANAGER_H

#include "FileStorage.h"
#include "PomodoroTimer.h"
#include "StudyScenes.h"
#include "StudyTasks.h"
#include <memory>
#include <string>
#include <vector>

namespace FocusFlow {

struct SubjectFocusSummary {
    std::wstring subject;
    int minutes;
    int sessions;
};

/**
 * @brief 考研自习室与番茄钟核心业务控制器 (StudyRoomManager)
 * 聚合多态场景列表、多态考研任务列表、番茄钟状态机及专注打卡流水，
 * 所有修改均通过 FileStorage 自动持久化至本地磁盘
 */
class StudyRoomManager {
public:
    explicit StudyRoomManager(const std::string& dataDir);

    void initialize();
    void saveAll() const;

    // ================= 自习室场景多态调度 =================
    size_t getSceneCount() const { return scenes_.size(); }
    const StudyScene& getSceneAt(size_t index) const;
    const StudyScene& getActiveScene() const;
    const StudyScene& getActiveStudyScene() const;
    int getActiveSceneIndex() const { return config_.activeSceneIndex; }
    int getLastStudySceneIndex() const { return lastStudySceneIndex_; }
    void setActiveSceneIndex(int index);

    // ================= 考研任务多态管理 =================
    int quickAddTask(const std::wstring& rawInput, const std::wstring& defaultSubjectTag);
    int addPolymorphicTask(std::unique_ptr<StudyTask> task);
    void toggleTaskFinishedById(int taskId);
    void deleteTaskById(int taskId);

    // 带严格越界保护的下标读取（对应实验要求 5：越界访问异常处理）
    const StudyTask& getTaskAt(size_t index) const;
    StudyTask* findTaskById(int taskId);
    const StudyTask* findTaskById(int taskId) const;

    std::vector<const StudyTask*> queryTasks(const std::wstring& tagFilter = L"") const;

    int getSelectedTaskId() const { return selectedTaskId_; }
    void setSelectedTaskId(int taskId) { selectedTaskId_ = taskId; }

    // ================= 番茄钟与专注打卡结算（各场景独立计时器） =================
    PomodoroTimer& getTimer();
    const PomodoroTimer& getTimer() const;
    PomodoroTimer& getSceneTimer(size_t sceneIndex);
    const PomodoroTimer& getSceneTimer(size_t sceneIndex) const;
    bool hasRunningStudyTimer(std::wstring* outSceneName = nullptr) const;

    void applyCustomFocusMinutes(int minutes);
    int getSceneFocusedMinutes(size_t sceneIndex) const;
    void syncAllScenesLiveStats();

    /**
     * @brief 完成一轮专注（自动倒计时归零或用户点击“提前打卡完成”时调用）
     * 触发当前绑定任务的多态 onPomodoroCompleted() + 当前自习室场景的多态积分倍率结算，并写入文件流
     */
    std::wstring completeCurrentFocusSession(bool manualEarlyFinish = false);

    // ================= 统计、考研倒计时与外部文件导入导出 =================
    const UserRoomConfig& getConfig() const { return config_; }
    void setExamTargetDate(const std::wstring& dateStr);
    int getDaysUntilExam() const;

    int getTodayFocusedMinutes() const;
    int getTotalFocusedMinutes() const;
    int getActiveStudyDaysCount() const;
    std::vector<SubjectFocusSummary> getSubjectFocusBreakdown() const;
    const std::vector<FocusSessionRecord>& getHistory() const { return history_; }

    void importTasksFromFile(const std::string& externalFile);
    void exportStudyCsv(const std::string& csvPath) const;

    // ================= 五月天音乐小木屋歌单持久化 =================
    const std::string& getPlaylistPath() const { return playlistPath_; }
    void saveMusicPlaylist(const std::vector<MusicTrack>& tracks) const;
    std::vector<MusicTrack> loadMusicPlaylist() const;

private:
    void initPolymorphicScenes();
    void seedDefaultExamTasks();
    void seedDefaultHistory();

    std::string tasksPath_;
    std::string historyPath_;
    std::string configPath_;
    std::string playlistPath_;

    std::vector<std::unique_ptr<StudyScene>> scenes_;
    std::vector<PomodoroTimer> sceneTimers_;
    std::vector<std::unique_ptr<StudyTask>> tasks_;
    std::vector<FocusSessionRecord> history_;
    UserRoomConfig config_;
    PomodoroTimer fallbackTimer_;
    int lastStudySceneIndex_;
    int selectedTaskId_;
};

} // namespace FocusFlow

#endif // FOCUSFLOW_STUDY_ROOM_MANAGER_H
