#ifndef FOCUSFLOW_MAIN_WINDOW_H
#define FOCUSFLOW_MAIN_WINDOW_H

#include "AmbientAudio.h"
#include "MusicPlayer.h"
#include "StudyRoomManager.h"
#include <windows.h>
#include <commctrl.h>
#include <gdiplus.h>
#include <string>
#include <vector>

namespace FocusFlow {

/**
 * @brief 顶层页面路由枚举
 * HomeStage   = 100% 全窗口沉浸式多巴胺自习室 / 五月天音乐小木屋主界面（无右侧杂乱表单打扰）
 * SettingsHub = 点击右上角「任务与设置」按钮后滑入的 Apple 系统设置风独立控制中心界面
 */
enum class AppPage {
    HomeStage   = 0,
    SettingsHub = 1
};

/**
 * @brief 独立设置中心页内的分栏 Tab
 */
enum class SettingsTab {
    Tasks    = 0, // 考研冲刺任务管理
    Playlist = 1, // 五月天小木屋歌单与本地 MP3 导入
    History  = 2  // 专注打卡流水与番茄参数设置
};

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
    void syncChildControlsVisibility();
    void refreshListView();

    // 页面丝滑切换（主界面 <-> 独立设置页）
    void navigateToPage(AppPage targetPage, SettingsTab targetTab = SettingsTab::Tasks);

    // 60FPS 动画脉冲 + 1Hz 番茄钟秒脉冲
    void onAnimTick();
    void onPomodoroSecondTick();
    void glideToScene(int sceneIndex, int directionHint = 0);
    void toggleCabinDoor();

    // GDI+ 双缓冲渲染
    void onPaint(HDC hdc);
    void drawFullImmersiveHome(Gdiplus::Graphics& g, int w, int h, float slideOffsetX);
    void drawHomeStudyDock(Gdiplus::Graphics& g, const Gdiplus::RectF& dockRc, const ScenePalette& pal);
    void drawHomeCabinMusicDock(Gdiplus::Graphics& g, const Gdiplus::RectF& dockRc);

    void drawFullSettingsPage(Gdiplus::Graphics& g, int w, int h, float slideOffsetX);
    void drawOwnerDrawButton(const DRAWITEMSTRUCT* dis);
    LRESULT handleListViewCustomDraw(LPNMLVCUSTOMDRAW lvcd);

    // 交互分发
    void onMouseMove(int x, int y);
    void onLButtonDown(int x, int y);
    void onCommand(int cmdId);
    void onListViewNotify(LPNMHDR nmhdr);

    // 业务操作
    void actionQuickAddTask();
    void actionCompleteCurrentPomodoro();
    void actionToggleTaskDone();
    void actionDeleteSelectedTask();
    void actionCustomDuration();
    void actionCustomExamDate();
    void actionImportTasks();
    void actionExportCsv();
    void actionImportLocalMusic();

    // 答辩异常一键演示
    void demoInvalidInputException();
    void demoFileOpenException();
    void demoOutOfBoundsException();
    void showAboutDialog();

    StudyRoomManager& manager_;
    AmbientAudio audio_;
    MusicPlayer musicPlayer_;

    HWND hwnd_;
    // 以下原生控件仅在 SettingsHub（独立设置页）激活时显示，主界面保持 100% 纯净画布！
    HWND edtQuickTask_;
    HWND listView_;
    HIMAGELIST rowHeightImgList_;
    HWND btnAddTask_;
    HWND btnDoneTask_;
    HWND btnDelTask_;
    HWND btnExtraAction_;

    HFONT hFontUi_;
    HFONT hFontEdit_;
    HBRUSH hInputBgBrush_;

    // 页面路由与平滑转场进度 (0.0 = HomeStage, 1.0 = SettingsHub)
    AppPage currentPage_;
    SettingsTab settingsTab_;
    float pageTransition_;

    // 舞台轮播与小木屋推门动画状态
    float animTimeSec_;
    float carouselCurrentPos_;
    float carouselTargetPos_;
    bool autoCarouselDemo_;
    float autoSlideCooldown_;
    float cabinDoorCurrent_;
    float cabinDoorTarget_;

    std::wstring activeTagFilter_;
    std::wstring selectedQuickTag_;
    int hoveredZoneId_;
    bool syncingList_;

    std::vector<HitZone> hitZones_;
};

} // namespace FocusFlow

#endif // FOCUSFLOW_MAIN_WINDOW_H
