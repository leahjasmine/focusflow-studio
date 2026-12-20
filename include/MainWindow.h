#ifndef FOCUSFLOW_MAIN_WINDOW_H
#define FOCUSFLOW_MAIN_WINDOW_H

#include "AmbientAudio.h"
#include "MusicPlayer.h"
#include "StudyRoomManager.h"
#include <windows.h>
#include <gdiplus.h>
#include <memory>
#include <string>
#include <vector>

namespace FocusFlow {

enum class AppPage {
    HomeStage   = 0, // 全屏复古画报沉浸主舞台
    SettingsHub = 1  // Ins 独立杂志手账网格设置页
};

enum class SettingsTab {
    Tasks    = 0, // 01 冲刺任务
    Playlist = 1, // 02 木屋歌单
    History  = 2  // 03 专注汇总
};

/**
 * @brief FocusFlow Studio 主窗口类
 * 1. 全屏沉浸主舞台：保留美式多巴胺拼贴贴纸 Logo、场景多态动效与五月天 5525 小木屋 3D 推门主视觉
 * 2. Ins 独立杂志网格设置页：暖棉纸 + 实黑墨线建筑分格 + 原生自绘手账本列表 (LBS_OWNERDRAWFIXED LISTBOX)
 * 3. 性能优化：持久化双缓冲 HBITMAP + 预烘焙场景静态底图缓存 + 按需启停 60FPS 动画定时器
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

    struct ListRowData {
        int entityId;          // taskId 或 trackIndex 或 -1
        bool checkedOrActive;  // 已完成 或 正在播放
        bool isCurrentBound;   // 当前绑定专注中
        std::wstring badgeTag; // 科目或状态短签
        std::wstring mainText; // 主标题
        std::wstring rightMeta;// 右侧多态摘要
    };

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    HMENU buildMenuBar();
    void initControls(HWND hwnd);
    void layoutControls(int clientW, int clientH);
    void syncChildControlsVisibility();
    void refreshListBox();

    // 极速缓存与按需动画调度
    void ensureBackBuffer(HDC refDC, int w, int h);
    void rebuildStageBackdropCache(int w, int h);
    void rebuildSettingsBackdropCache(int w, int h);
    void invalidateBackdropCaches();
    void startAnimTimer();
    void stopAnimTimerIfSettled();

    void navigateToPage(AppPage targetPage, SettingsTab targetTab = SettingsTab::Tasks);
    void switchSettingsTab(SettingsTab targetTab);
    void onAnimTick();
    void onPomodoroSecondTick();
    bool confirmLeaveRunningScene(int targetSceneIndex);
    void glideToScene(int sceneIndex, int directionHint = 0);
    void toggleCabinDoor();

    // GDI+ 绘制
    void onPaint(HDC hdc);
    void drawFullImmersiveHome(Gdiplus::Graphics& g, int w, int h, float slideOffsetX);
    void drawHomeStudyDock(Gdiplus::Graphics& g, const Gdiplus::RectF& dockRc, const ScenePalette& pal);
    void drawHomeCabinMusicDock(Gdiplus::Graphics& g, const Gdiplus::RectF& dockRc);
    void drawHomeSummaryDock(Gdiplus::Graphics& g, const Gdiplus::RectF& dockRc);

    void drawInsEditorialSettings(Gdiplus::Graphics& g, int w, int h, float slideOffsetX);
    void drawFocusSummarySection(Gdiplus::Graphics& g, float left, float top, float width);
    void drawOwnerDrawButton(const DRAWITEMSTRUCT* dis);
    void drawOwnerDrawListBoxRow(const DRAWITEMSTRUCT* dis);

    // 交互处理
    void onMouseMove(int x, int y);
    void onLButtonDown(int x, int y);
    void onCommand(int cmdId, int notifyCode);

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

    // 答辩异常演示
    void demoInvalidInputException();
    void demoFileOpenException();
    void demoOutOfBoundsException();
    void showAboutDialog();

    StudyRoomManager& manager_;
    AmbientAudio audio_;
    MusicPlayer musicPlayer_;

    HWND hwnd_;
    HWND edtQuickTask_;
    HWND listBox_; // 原生自绘手账本列表控件 (LISTBOX + LBS_OWNERDRAWFIXED)
    HWND btnAddTask_;
    HWND btnDoneTask_;
    HWND btnDelTask_;
    HWND btnExtraAction_;

    HFONT hFontUi_;
    HFONT hFontEdit_;
    HBRUSH hPaperInputBrush_;

    // 持久化窗口后备缓冲（仅在 WM_SIZE 变化时分配，消除每帧内存抖动）
    HDC backDC_;
    HBITMAP backBmp_;
    HBITMAP backOldBmp_;
    int bufW_;
    int bufH_;

    // 预烘焙主舞台与设置中心静态底图（仅在切场景或改窗口大小时重绘一次！）
    std::unique_ptr<Gdiplus::Bitmap> stageBackdropCache_;
    int cachedBackdropScene_;
    int cachedBackdropW_;
    int cachedBackdropH_;

    std::unique_ptr<Gdiplus::Bitmap> settingsBackdropCache_;
    int cachedSettingsScene_;
    int cachedSettingsW_;
    int cachedSettingsH_;

    bool animTimerActive_;
    AppPage currentPage_;
    SettingsTab settingsTab_;
    float pageTransition_;

    float animTimeSec_;
    float carouselCurrentPos_;
    float carouselTargetPos_;
    float carouselVelocity_;
    bool autoCarouselDemo_;
    float autoSlideCooldown_;
    float cabinDoorCurrent_;
    float cabinDoorTarget_;
    float mouseNormX_;
    float mouseNormY_;
    float smoothTiltX_;
    float smoothTiltY_;
    float modelClickPulse_;

    std::wstring activeTagFilter_;
    std::wstring selectedQuickTag_;
    int hoveredZoneId_;

    std::vector<HitZone> hitZones_;
    std::vector<ListRowData> listRows_;
};

} // namespace FocusFlow

#endif // FOCUSFLOW_MAIN_WINDOW_H
