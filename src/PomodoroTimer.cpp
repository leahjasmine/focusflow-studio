#include "../include/PomodoroTimer.h"
#include "../include/Exceptions.h"

namespace FocusFlow {

PomodoroTimer::PomodoroTimer(int defaultMinutes)
    : focusMinutes_(defaultMinutes),
      breakMinutes_(5),
      phase_(TimerPhase::FocusSession),
      totalPhaseSeconds_(defaultMinutes * 60),
      remainingSeconds_(defaultMinutes * 60),
      running_(false) {}

void PomodoroTimer::setFocusDurationMinutes(int minutes) {
    if (minutes < 1 || minutes > 240) {
        throw InvalidInputException(
            "番茄钟专注时长必须在 1 ~ 240 分钟之间（当前输入: " +
            std::to_string(minutes) + " 分钟）！");
    }
    focusMinutes_ = minutes;
    phase_ = TimerPhase::FocusSession;
    totalPhaseSeconds_ = focusMinutes_ * 60;
    remainingSeconds_  = totalPhaseSeconds_;
    running_ = false;
}

void PomodoroTimer::setBreakDurationMinutes(int minutes) {
    if (minutes < 1 || minutes > 60) {
        throw InvalidInputException("休息时长必须在 1 ~ 60 分钟之间！");
    }
    breakMinutes_ = minutes;
    if (phase_ == TimerPhase::ShortBreak) {
        totalPhaseSeconds_ = breakMinutes_ * 60;
        remainingSeconds_  = totalPhaseSeconds_;
        running_ = false;
    }
}

void PomodoroTimer::start() {
    if (remainingSeconds_ <= 0) {
        resetCurrentPhase();
    }
    running_ = true;
}

void PomodoroTimer::pause() {
    running_ = false;
}

void PomodoroTimer::toggleStartPause() {
    if (running_) pause();
    else start();
}

void PomodoroTimer::resetCurrentPhase() {
    running_ = false;
    totalPhaseSeconds_ = (phase_ == TimerPhase::FocusSession ? focusMinutes_ : breakMinutes_) * 60;
    remainingSeconds_  = totalPhaseSeconds_;
}

void PomodoroTimer::switchPhase(TimerPhase newPhase) {
    phase_ = newPhase;
    resetCurrentPhase();
}

bool PomodoroTimer::tickOneSecond() {
    if (!running_) return false;
    if (remainingSeconds_ > 0) {
        --remainingSeconds_;
    }
    if (remainingSeconds_ <= 0) {
        remainingSeconds_ = 0;
        running_ = false;
        return true;
    }
    return false;
}

int PomodoroTimer::getElapsedMinutesAtLeastOne() const {
    int elapsedSec = totalPhaseSeconds_ - remainingSeconds_;
    int mins = (elapsedSec + 30) / 60;
    if (mins < 1) {
        // 如果是刚开启或一键快速模拟打卡演示，按当前设定番茄时长或至少 1 分钟计入
        return focusMinutes_;
    }
    return mins;
}

std::wstring PomodoroTimer::formatRemainingMMSS() const {
    int mins = remainingSeconds_ / 60;
    int secs = remainingSeconds_ % 60;
    wchar_t buf[24];
    swprintf(buf, 24, L"%02d:%02d", mins, secs);
    return buf;
}

float PomodoroTimer::getProgressRatio() const {
    if (totalPhaseSeconds_ <= 0) return 0.0f;
    float done = static_cast<float>(totalPhaseSeconds_ - remainingSeconds_);
    float ratio = done / static_cast<float>(totalPhaseSeconds_);
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;
    return ratio;
}

std::wstring PomodoroTimer::getPhaseLabel() const {
    if (phase_ == TimerPhase::FocusSession) {
        if (running_) {
            int pct = static_cast<int>(getProgressRatio() * 100.0f + 0.5f);
            return L"沉浸专注中 (" + std::to_wstring(pct) + L"%)";
        }
        if (remainingSeconds_ < totalPhaseSeconds_ && remainingSeconds_ > 0) {
            return L"专注已暂停";
        }
        return L"准备开始专注";
    }
    return running_ ? L"课间休息放松中" : L"课间休息待命";
}

} // namespace FocusFlow
