#ifndef FOCUSFLOW_STUDY_TASKS_H
#define FOCUSFLOW_STUDY_TASKS_H

#include <iostream>
#include <memory>
#include <string>

namespace FocusFlow {

enum class TaskKind {
    ExamSubject = 0, // 考研科目专项（政治/英语/数学/专业课，按目标番茄数推进）
    DailyHabit  = 1, // 每日背词/复盘打卡习惯（记录连续坚持天数 streak）
    MockPaper   = 2  // 限时真题模考卷（记录套卷目标分与模考限时）
};

/**
 * @brief 学习专注任务抽象基类 (StudyTask)
 * 体现继承与多态核心考点 2：
 * 不同类型的考研任务在完成番茄钟时拥有各自独立的多态结算逻辑、进度展示与序列化字段。
 * 同时结合静态数据成员 nextId_ / totalFocusedMinutes_ 与 friend 友元输出运算符重载。
 */
class StudyTask {
public:
    StudyTask(const std::wstring& title,
              const std::wstring& subjectTag,
              int targetPomodoros,
              int completedPomodoros = 0,
              int totalMinutes = 0,
              bool finished = false);

    virtual ~StudyTask() = default;

    void assignPersistedId(int persistedId);

    int getId() const { return id_; }
    const std::wstring& getTitle() const { return title_; }
    const std::wstring& getSubjectTag() const { return subjectTag_; }
    int getTargetPomodoros() const { return targetPomodoros_; }
    int getCompletedPomodoros() const { return completedPomodoros_; }
    int getTotalMinutes() const { return totalMinutes_; }
    bool isFinished() const { return finished_; }

    void toggleFinished() { finished_ = !finished_; }
    void validateCommon() const;

    // ================= 核心多态纯虚函数 =================
    virtual TaskKind getKind() const = 0;
    virtual std::wstring getKindName() const = 0;

    /** @brief 多态输入校验（子类验证各自专属属性合法性） */
    virtual void validate() const = 0;

    /** @brief 多态番茄钟完成结算钩子（累加番茄数并更新子类专属状态：如打卡连胜或模考达标） */
    virtual std::wstring onPomodoroCompleted(int focusedMinutes) = 0;

    /** @brief 多态生成列表展示进度摘要（如 "3/6 番茄 · 数学一" / "连胜 14 天" / "真题 180min"） */
    virtual std::wstring getProgressSummary() const = 0;

    /** @brief 多态序列化子类专有字段供 <fstream> 持久化保存 */
    virtual std::string serializeExtra() const = 0;

    // 静态成员函数
    static int peekNextId() { return nextId_; }
    static void resetNextId(int startId = 1);
    static int getGlobalCompletedPomodoros() { return globalCompletedPomodoros_; }
    static void addGlobalCompletedPomodoro(int count = 1) { globalCompletedPomodoros_ += count; }
    static void setGlobalCompletedPomodoros(int count) { globalCompletedPomodoros_ = count; }

    // 友元函数：输出任务简要信息流
    friend std::ostream& operator<<(std::ostream& os, const StudyTask& task);

protected:
    int id_;
    std::wstring title_;
    std::wstring subjectTag_;
    int targetPomodoros_;
    int completedPomodoros_;
    int totalMinutes_;
    bool finished_;

private:
    static int nextId_;
    static int globalCompletedPomodoros_;
};

/**
 * @brief 派生任务 1：考研科目刷题专项 (ExamSubjectTask)
 * 专有属性：章节/资料来源（如 "张宇1000题" / "黄皮书阅读"）
 */
class ExamSubjectTask : public StudyTask {
public:
    ExamSubjectTask(const std::wstring& title,
                    const std::wstring& subjectTag,
                    int targetPomodoros,
                    const std::wstring& textbookName,
                    int completedPomodoros = 0,
                    int totalMinutes = 0,
                    bool finished = false);

    TaskKind getKind() const override { return TaskKind::ExamSubject; }
    std::wstring getKindName() const override { return L"考研科目"; }
    void validate() const override;
    std::wstring onPomodoroCompleted(int focusedMinutes) override;
    std::wstring getProgressSummary() const override;
    std::string serializeExtra() const override;

private:
    std::wstring textbookName_;
};

/**
 * @brief 派生任务 2：每日高频打卡习惯 (DailyHabitTask)
 * 专有属性：连续坚持打卡天数 streakDays_
 */
class DailyHabitTask : public StudyTask {
public:
    DailyHabitTask(const std::wstring& title,
                   const std::wstring& subjectTag,
                   int targetPomodoros,
                   int streakDays,
                   int completedPomodoros = 0,
                   int totalMinutes = 0,
                   bool finished = false);

    int getStreakDays() const { return streakDays_; }

    TaskKind getKind() const override { return TaskKind::DailyHabit; }
    std::wstring getKindName() const override { return L"每日打卡"; }
    void validate() const override;
    std::wstring onPomodoroCompleted(int focusedMinutes) override;
    std::wstring getProgressSummary() const override;
    std::string serializeExtra() const override;

private:
    int streakDays_;
};

/**
 * @brief 派生任务 3：全真限时模考套卷 (MockPaperTask)
 * 专有属性：套卷年份与目标分数 targetScore_
 */
class MockPaperTask : public StudyTask {
public:
    MockPaperTask(const std::wstring& title,
                  const std::wstring& subjectTag,
                  int targetPomodoros,
                  int targetScore,
                  int completedPomodoros = 0,
                  int totalMinutes = 0,
                  bool finished = false);

    int getTargetScore() const { return targetScore_; }

    TaskKind getKind() const override { return TaskKind::MockPaper; }
    std::wstring getKindName() const override { return L"真题模考"; }
    void validate() const override;
    std::wstring onPomodoroCompleted(int focusedMinutes) override;
    std::wstring getProgressSummary() const override;
    std::string serializeExtra() const override;

private:
    int targetScore_;
};

} // namespace FocusFlow

#endif // FOCUSFLOW_STUDY_TASKS_H
