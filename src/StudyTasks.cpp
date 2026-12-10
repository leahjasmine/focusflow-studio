#include "../include/StudyTasks.h"
#include "../include/Exceptions.h"
#include "../include/StringUtils.h"

namespace FocusFlow {

int StudyTask::nextId_ = 101;
int StudyTask::globalCompletedPomodoros_ = 0;

StudyTask::StudyTask(const std::wstring& title,
                     const std::wstring& subjectTag,
                     int targetPomodoros,
                     int completedPomodoros,
                     int totalMinutes,
                     bool finished)
    : id_(nextId_++),
      title_(StringUtils::trim(title)),
      subjectTag_(StringUtils::trim(subjectTag).empty() ? L"#考研冲刺" : StringUtils::trim(subjectTag)),
      targetPomodoros_(targetPomodoros),
      completedPomodoros_(completedPomodoros),
      totalMinutes_(totalMinutes),
      finished_(finished) {}

void StudyTask::assignPersistedId(int persistedId) {
    id_ = persistedId;
    if (persistedId >= nextId_) {
        nextId_ = persistedId + 1;
    }
}

void StudyTask::resetNextId(int startId) {
    nextId_ = startId;
}

void StudyTask::validateCommon() const {
    if (title_.empty()) {
        throw InvalidInputException("学习任务名称不能为空，请输入具体刷题或背诵内容！");
    }
    if (title_.size() > 50) {
        throw InvalidInputException("学习任务名称过长（请控制在 50 字以内）！");
    }
    if (targetPomodoros_ < 1 || targetPomodoros_ > 50) {
        throw InvalidInputException("目标番茄数必须在 1~50 个之间！");
    }
}

std::ostream& operator<<(std::ostream& os, const StudyTask& task) {
    os << "[Task #" << task.id_ << "] " << StringUtils::toUtf8(task.title_)
       << " (" << task.completedPomodoros_ << "/" << task.targetPomodoros_ << ")";
    return os;
}

// ==================== 1. 考研科目专项 (ExamSubjectTask) ====================

ExamSubjectTask::ExamSubjectTask(const std::wstring& title,
                                 const std::wstring& subjectTag,
                                 int targetPomodoros,
                                 const std::wstring& textbookName,
                                 int completedPomodoros,
                                 int totalMinutes,
                                 bool finished)
    : StudyTask(title, subjectTag, targetPomodoros, completedPomodoros, totalMinutes, finished),
      textbookName_(StringUtils::trim(textbookName).empty() ? L"核心习题" : StringUtils::trim(textbookName)) {}

void ExamSubjectTask::validate() const {
    validateCommon();
}

std::wstring ExamSubjectTask::onPomodoroCompleted(int focusedMinutes) {
    ++completedPomodoros_;
    totalMinutes_ += focusedMinutes;
    addGlobalCompletedPomodoro(1);
    if (completedPomodoros_ >= targetPomodoros_) {
        finished_ = true;
    }
    return L"【考研科目多态结算】「" + title_ + L"」已完成 " +
           std::to_wstring(completedPomodoros_) + L"/" + std::to_wstring(targetPomodoros_) +
           L" 个番茄（累计投入 " + std::to_wstring(totalMinutes_) + L" 分钟）！";
}

std::wstring ExamSubjectTask::getProgressSummary() const {
    return std::to_wstring(completedPomodoros_) + L"/" + std::to_wstring(targetPomodoros_) +
           L" 番茄 · " + textbookName_;
}

std::string ExamSubjectTask::serializeExtra() const {
    return StringUtils::escapeField(textbookName_);
}

// ==================== 2. 每日打卡习惯 (DailyHabitTask) ====================

DailyHabitTask::DailyHabitTask(const std::wstring& title,
                               const std::wstring& subjectTag,
                               int targetPomodoros,
                               int streakDays,
                               int completedPomodoros,
                               int totalMinutes,
                               bool finished)
    : StudyTask(title, subjectTag, targetPomodoros, completedPomodoros, totalMinutes, finished),
      streakDays_(streakDays < 0 ? 0 : streakDays) {}

void DailyHabitTask::validate() const {
    validateCommon();
    if (streakDays_ < 0 || streakDays_ > 3650) {
        throw InvalidInputException("每日打卡连续天数超出合理范围（0~3650 天）！");
    }
}

std::wstring DailyHabitTask::onPomodoroCompleted(int focusedMinutes) {
    ++completedPomodoros_;
    totalMinutes_ += focusedMinutes;
    addGlobalCompletedPomodoro(1);
    if (!finished_ && completedPomodoros_ >= targetPomodoros_) {
        finished_ = true;
        ++streakDays_;
    }
    return L"【每日打卡多态结算】「" + title_ + L"」达成今日专注，当前连续坚持 " +
           std::to_wstring(streakDays_) + L" 天！";
}

std::wstring DailyHabitTask::getProgressSummary() const {
    return L"连胜 " + std::to_wstring(streakDays_) + L" 天 · " +
           std::to_wstring(completedPomodoros_) + L"/" + std::to_wstring(targetPomodoros_);
}

std::string DailyHabitTask::serializeExtra() const {
    return std::to_string(streakDays_);
}

// ==================== 3. 真题限时模考 (MockPaperTask) ====================

MockPaperTask::MockPaperTask(const std::wstring& title,
                             const std::wstring& subjectTag,
                             int targetPomodoros,
                             int targetScore,
                             int completedPomodoros,
                             int totalMinutes,
                             bool finished)
    : StudyTask(title, subjectTag, targetPomodoros, completedPomodoros, totalMinutes, finished),
      targetScore_(targetScore) {}

void MockPaperTask::validate() const {
    validateCommon();
    if (targetScore_ < 10 || targetScore_ > 300) {
        throw InvalidInputException("真题模考目标分数须在 10~300 分之间！");
    }
}

std::wstring MockPaperTask::onPomodoroCompleted(int focusedMinutes) {
    ++completedPomodoros_;
    totalMinutes_ += focusedMinutes;
    addGlobalCompletedPomodoro(1);
    if (completedPomodoros_ >= targetPomodoros_) {
        finished_ = true;
    }
    return L"【真题模考多态结算】套卷「" + title_ + L"」推进一轮（目标分 " +
           std::to_wstring(targetScore_) + L" 分，已计时 " + std::to_wstring(totalMinutes_) + L" 分钟）！";
}

std::wstring MockPaperTask::getProgressSummary() const {
    return L"目标 " + std::to_wstring(targetScore_) + L"分 · 已刷 " +
           std::to_wstring(totalMinutes_) + L"m";
}

std::string MockPaperTask::serializeExtra() const {
    return std::to_string(targetScore_);
}

} // namespace FocusFlow
