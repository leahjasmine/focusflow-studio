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

enum class RightListMode {
    Tasks    = 0, // 考研冲刺任务清单
    History  = 1, // 专注打卡历史流水
    Playlist = 2  // 五月天音乐小木屋歌单
};

/**
 * @brief FocusFlow Studio v2.0 主窗口类
 * 融合“美式多巴胺拼贴艺术”与“Apple macOS 空间毛玻璃 Bento 卡片”高级质感：
 * - 左栏：大圆角多巴胺拼贴舞台 + 60FPS 五场景水平轮播 + 五月天小木屋 3D 推门进屋听歌交互 + 苹果毛玻璃悬浮控制舱
 * - 右栏：Apple Bento 纯白圆角卡片群 + 5 枚美式模切拼贴场景切换 Logo + iOS 分段时长器 +
 *         GDI+ 自绘圆角原生 BUTTON 按钮组 (BS_OWNERDRAW) + 34px 高行距定制化原生列表 (SysListView32)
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
    void refreshListView();

    // 60FPS 动画帧更新（轮播平滑位移 + 小木屋 3D 推门缓动 + 粒子律动）与 1Hz 秒脉冲
    void onAnimTick();
    void onPomodoroSecondTick();
    void glideToScene(int sceneIndex, int directionHint = 0);
    void toggleCabinDoor();

    // GDI+ 界面绘制
    void onPaint(HDC hdc);
    void drawStageCard(Gdiplus::Graphics& g, const Gdiplus::RectF& cardRc);
    void drawStudyFloatingDock(Gdiplus::Graphics& g, const Gdiplus::RectF& dockRc, const ScenePalette& pal);
    void drawMusicCabinFloatingDock(Gdiplus::Graphics& g, const Gdiplus::RectF& dockRc);
    void drawRightBentoWorkspace(Gdiplus::Graphics& g, const Gdiplus::RectF& rightArea);
    void drawOwnerDrawButton(const DRAWITEMSTRUCT* dis);
    LRESULT handleListViewCustomDraw(LPNMLVCUSTOMDRAW lvcd);

    // 交互与命令分发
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
    void actionImportLocalMusic();

    // 答辩现场一键异常演示（涵盖非法输入、文件打开失败、下标越界、多媒体播放异常）
    void demoInvalidInputException();
    void demoFileOpenException();
    void demoOutOfBoundsException();
    void showAboutDialog();

    StudyRoomManager& manager_;
    AmbientAudio audio_;
    MusicPlayer musicPlayer_;

    HWND hwnd_;
    HWND edtQuickTask_;
    HWND listView_;
    HIMAGELIST rowHeightImgList_;
    HWND btnAddTask_;
    HWND btnDoneTask_;
    HWND btnDelTask_;
    HWND btnSwitchList_;

    HFONT hFontUi_;
    HFONT hFontEdit_;
    HBRUSH hInputBgBrush_;

    float animTimeSec_;
    float carouselCurrentPos_;
    float carouselTargetPos_;
    bool autoCarouselDemo_;
    float autoSlideCooldown_;

    // 五月天小木屋推门状态 (0.0=门外, 1.0=推门进入屋内)
    float cabinDoorCurrent_;
    float cabinDoorTarget_;

    std::wstring activeTagFilter_;
    std::wstring selectedQuickTag_;
    RightListMode listMode_;
    int hoveredZoneId_;
    int hoveredBtnCtrlId_;
    bool syncingList_;

    std::vector<HitZone> hitZones_;
};

} // namespace FocusFlow

#endif // FOCUSFLOW_MAIN_WINDOW_H
