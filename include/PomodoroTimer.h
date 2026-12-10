#ifndef FOCUSFLOW_POMODORO_TIMER_H
#define FOCUSFLOW_POMODORO_TIMER_H

#include <string>

namespace FocusFlow {

enum class TimerPhase {
    FocusSession = 0, // 专注刷题阶段
    ShortBreak   = 1  // 课间小憩阶段
};

/**
 * @brief 番茄钟核心状态机类 (PomodoroTimer)
 * 负责倒计时秒数推进、专注/休息阶段切换、时长合法性异常校验与进度百分比计算
 */
class PomodoroTimer {
public:
    explicit PomodoroTimer(int defaultMinutes = 25);

    // 设置专注时长（分钟），必须在 1~240 分钟内，否则抛出 InvalidInputException
    void setFocusDurationMinutes(int minutes);
    void setBreakDurationMinutes(int minutes);

    void start();
    void pause();
    void toggleStartPause();
    void resetCurrentPhase();
    void switchPhase(TimerPhase newPhase);

    /**
     * @brief 每秒脉冲推进一次
     * @return 若本次脉冲恰好使当前阶段倒计时归零，返回 true（通知外部结算番茄钟！）
     */
    bool tickOneSecond();

    bool isRunning() const { return running_; }
    TimerPhase getPhase() const { return phase_; }
    int getFocusDurationMinutes() const { return focusMinutes_; }
    int getRemainingSeconds() const { return remainingSeconds_; }
    int getTotalPhaseSeconds() const { return totalPhaseSeconds_; }

    // 获取经过的专注分钟数（用于提前完成打卡或正常完成结算）
    int getElapsedMinutesAtLeastOne() const;

    // 格式化输出 "25:00"
    std::wstring formatRemainingMMSS() const;

    // 进度比例 0.0f ~ 1.0f
    float getProgressRatio() const;

    std::wstring getPhaseLabel() const;

private:
    int focusMinutes_;
    int breakMinutes_;
    TimerPhase phase_;
    int totalPhaseSeconds_;
    int remainingSeconds_;
    bool running_;
};

} // namespace FocusFlow

#endif // FOCUSFLOW_POMODORO_TIMER_H
