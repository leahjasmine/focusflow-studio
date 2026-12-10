#ifndef FOCUSFLOW_MAIN_WINDOW_H
#define FOCUSFLOW_MAIN_WINDOW_H

#include "AmbientAudio.h"
#include "StudyRoomManager.h"
#include <windows.h>
#include <gdiplus.h>
#include <string>
#include <vector>

namespace FocusFlow {

/**
 * @brief 研途伴学 (FocusFlow Studio) 主窗口类
 * 视觉与动效完整致敬参考视频：
 * - 左栏 56%：浅冷灰摄影棚柔光舞台 + 巨幅粗黑双行背景宣言叠层 + 60FPS 丝滑水平无限轮播
 *   （主视觉物件居中悬浮、相邻场景物件从左右两侧边缘自然窥视滑入，贴满荧光绿知识点贴纸）
 *   + 实时呼吸番茄钟与底部荧光绿品牌标识栏
 * - 右栏 44%：极简纯白工作台 + 顶部番茄计数/雨声白噪音/红色胶囊主按钮 + 宽幅浅灰圆角时长胶囊条
 *   + 蓝色 #考研科目 筛选标签 + 一行秒加任务输入框 + 原生操作按钮组 + 原生 SysListView32 任务/打卡列表
 */
class MainWindow {
public:
    explicit MainWindow(StudyRoomManager& manager);
    ~MainWindow();

    bool create(HINSTANCE hInstance, int nCmdShow);
    int messageLoop();

private:
    struct HitZone {
        int id;
        Gdiplus::RectF rect;
    };

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    HMENU buildMenuBar();
    void initControls(HWND hwnd);
    void layoutControls(int clientW, int clientH);
    void refreshTaskListView();

    // 定时器更新：60FPS 轮播与粒子动效 + 1Hz 番茄钟秒脉冲
    void onAnimTick();
    void onPomodoroSecondTick();
    void glideToScene(int sceneIndex, int directionHint = 1);

    // GDI+ 双缓冲渲染
    void onPaint(HDC hdc);
    void drawEditorialCarouselStage(Gdiplus::Graphics& g, const Gdiplus::RectF& stageRc);
    void drawRightWhiteWorkspace(Gdiplus::Graphics& g, const Gdiplus::RectF& rightRc);

    // 交互处理
    void onMouseMove(int x, int y);
    void onLButtonDown(int x, int y);
    void onCommand(int cmdId);
    void onListViewNotify(LPNMHDR nmhdr);

    // 业务动作
    void actionQuickAddTask();
    void actionCompleteCurrentPomodoro();
    void actionToggleTaskDone();
    void actionDeleteSelectedTask();
    void actionCustomDuration();
    void actionCustomExamDate();
    void actionImportTasks();
    void actionExportCsv();

    // 答辩现场一键异常演示（对应要求 5）
    void demoInvalidInputException();
    void demoFileOpenException();
    void demoOutOfBoundsException();
    void showAboutDialog();

    StudyRoomManager& manager_;
    AmbientAudio audio_;

    HWND hwnd_;
    HWND edtQuickTask_;
    HWND listView_;
    HWND btnAddTask_;
    HWND btnDoneTask_;
    HWND btnDelTask_;
    HWND btnSwitchList_;

    HFONT hFontUi_;
    HFONT hFontEdit_;
    HBRUSH hInputBgBrush_;

    // 60FPS 水平轮播与环境粒子动画状态
    float animTimeSec_;
    float carouselCurrentPos_; // 连续浮点轮播位置（支持无限循环与左右窥视）
    float carouselTargetPos_;
    bool autoCarouselDemo_;    // 开启后像参考视频一样每隔数秒自动丝滑水平轮播展示各场景
    float autoSlideCooldown_;

    // 右侧筛选与视图模式
    std::wstring activeTagFilter_; // 空表示全部，否则如 L"#考研数学"
    std::wstring selectedQuickTag_;
    bool showingHistoryMode_;      // false=显示考研待办任务列表, true=显示专注打卡流水列表
    int hoveredZoneId_;
    bool syncingList_;

    std::vector<HitZone> hitZones_;
};

} // namespace FocusFlow

#endif // FOCUSFLOW_MAIN_WINDOW_H
