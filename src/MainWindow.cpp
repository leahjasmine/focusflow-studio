#include "../include/MainWindow.h"
#include "../include/CollageArt.h"
#include "../include/Exceptions.h"
#include "../include/InputDialog.h"
#include "../include/StringUtils.h"
#include <commdlg.h>
#include <shellapi.h>
#include <windowsx.h>
#include <algorithm>
#include <cmath>
#include <sstream>

namespace FocusFlow {

namespace {

enum CmdIds {
    IDM_FILE_IMPORT       = 4001,
    IDM_FILE_EXPORT_CSV   = 4002,
    IDM_FILE_IMPORT_MP3   = 4003,
    IDM_FILE_SAVE         = 4004,
    IDM_FILE_EXIT         = 4005,

    IDM_VIEW_HOME         = 4008,
    IDM_VIEW_SETTINGS     = 4009,

    IDM_SCENE_0           = 4010,
    IDM_SCENE_1           = 4011,
    IDM_SCENE_2           = 4012,
    IDM_SCENE_3           = 4013,
    IDM_SCENE_4_MAYDAY    = 4014,
    IDM_SCENE_AUTO_GLIDE  = 4015,
    IDM_SCENE_RAIN_AUDIO  = 4016,
    IDM_SCENE_PUSH_DOOR   = 4017,
    IDM_SCENE_5_SUMMARY   = 4018,
    IDM_SCENE_THREEJS_3D  = 4019,

    IDM_TIMER_25          = 4020,
    IDM_TIMER_50          = 4021,
    IDM_TIMER_90          = 4022,
    IDM_TIMER_CUSTOM      = 4023,
    IDM_TIMER_EXAM_DATE   = 4024,

    IDM_DEMO_EX_INPUT     = 4030,
    IDM_DEMO_EX_FILE      = 4031,
    IDM_DEMO_EX_BOUNDS    = 4032,

    IDM_HELP_ABOUT        = 4040,

    // 手账设置页原生控件 ID
    IDC_QUICK_TASK_EDIT   = 4101,
    IDC_JOURNAL_LISTBOX   = 4102,
    IDC_BTN_ADD_TASK      = 4103,
    IDC_BTN_DONE_TASK     = 4104,
    IDC_BTN_DEL_TASK      = 4105,
    IDC_BTN_EXTRA_ACTION  = 4106
};

enum ZoneIds {
    ZONE_HOME_OPEN_SETTINGS = 5001,
    ZONE_HOME_OPEN_PLAYLIST = 5002,
    ZONE_HOME_RAIN_TOGGLE   = 5003,
    ZONE_HOME_EXAM_PILL     = 5004,
    ZONE_HOME_OPEN_SUMMARY  = 5005,

    ZONE_STAGE_PREV         = 5010,
    ZONE_STAGE_NEXT         = 5011,
    ZONE_STAGE_HERO_CENTER  = 5012,
    ZONE_STAGE_START_PAUSE  = 5013,
    ZONE_STAGE_FINISH_NOW   = 5014,
    ZONE_STAGE_RESET        = 5015,
    ZONE_STAGE_AUTOGLIDE    = 5016,
    ZONE_STAGE_TASK_JUMP    = 5017,
    ZONE_STAGE_QUICK_25     = 5018,
    ZONE_STAGE_QUICK_50     = 5019,
    ZONE_STAGE_QUICK_90     = 5020,

    ZONE_CABIN_DOOR_BTN     = 5021,
    ZONE_MUSIC_PREV         = 5022,
    ZONE_MUSIC_PLAY_PAUSE   = 5023,
    ZONE_MUSIC_NEXT         = 5024,
    ZONE_MUSIC_IMPORT       = 5025,
    ZONE_SUMMARY_GO_STUDY   = 5026,

    ZONE_SCENE_LOGO_BASE    = 5040,

    ZONE_SET_BACK_HOME      = 5101,
    ZONE_SET_TAB_TASKS      = 5102,
    ZONE_SET_TAB_PLAYLIST   = 5103,
    ZONE_SET_TAB_HISTORY    = 5104,

    ZONE_SET_DUR_25         = 5110,
    ZONE_SET_DUR_50         = 5111,
    ZONE_SET_DUR_90         = 5112,
    ZONE_SET_DUR_CUSTOM     = 5113,
    ZONE_SET_EXAM_DATE      = 5114,
    ZONE_SET_RAIN_SWITCH    = 5115,
    ZONE_SET_EXPORT_CSV     = 5116,

    ZONE_TAG_ALL            = 5120,
    ZONE_TAG_MATH           = 5121,
    ZONE_TAG_ENG            = 5122,
    ZONE_TAG_POL            = 5123,
    ZONE_TAG_PRO            = 5124
};

const UINT_PTR kTimerAnim60Fps = 1;
const UINT_PTR kTimerOneSec    = 2;

// 格式化累计专注时长（例如 4 小时 35 分 / 45 分钟）
std::wstring formatFocusDurationLong(int totalMinutes) {
    if (totalMinutes < 60) {
        return std::to_wstring(totalMinutes) + L" 分钟";
    }
    int h = totalMinutes / 60;
    int m = totalMinutes % 60;
    if (m == 0) return std::to_wstring(h) + L" 小时";
    return std::to_wstring(h) + L" 小时 " + std::to_wstring(m) + L" 分";
}

// 紧凑型小时分钟显示（例如 4h35m / 45m，用于主页顶栏与汇总胶囊）
std::wstring formatFocusDurationCompact(int totalMinutes) {
    if (totalMinutes < 60) {
        return std::to_wstring(totalMinutes) + L"m";
    }
    int h = totalMinutes / 60;
    int m = totalMinutes % 60;
    if (m == 0) return std::to_wstring(h) + L"h";
    return std::to_wstring(h) + L"h" + std::to_wstring(m) + L"m";
}

// 图2 iOS Core 胶囊按钮（苹果加粗字 + 柔和弥散投影 + 1px 细发丝描边，无卡通粗黑边/硬影）
void drawDopamineStickerBtn(Gdiplus::Graphics& g,
                            const Gdiplus::RectF& rc,
                            const std::wstring& label,
                            const Gdiplus::Color& fillCol,
                            const Gdiplus::Color& textCol,
                            float fontPx = 12.0f,
                            float radius = -1.0f,
                            float shadowOff = 2.6f,
                            CollageArt::FontRole role = CollageArt::FontRole::Poster) {
    if (radius < 0.0f) radius = rc.Height * 0.5f;
    if (shadowOff > 0.2f) {
        CollageArt::softShadow(g, rc, radius, 3.0f + shadowOff * 1.6f, 34);
    }
    Gdiplus::SolidBrush bg(fillCol);
    CollageArt::fillRound(g, bg, rc, radius);
    Gdiplus::Pen border(Gdiplus::Color(34, 15, 20, 35), 1.0f);
    CollageArt::strokeRound(g, border, rc, radius);

    auto f = CollageArt::createCjkFont(role, fontPx, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush fg(textCol);
    Gdiplus::StringFormat fmt;
    fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    g.DrawString(label.c_str(), -1, f.get(), rc, &fmt, &fg);
}

void drawDopamineStickerCard(Gdiplus::Graphics& g,
                             const Gdiplus::RectF& rc,
                             const Gdiplus::Color& fillCol,
                             float radius = 14.0f,
                             float shadowOff = 3.2f) {
    CollageArt::iosCard(g, rc, radius, fillCol, 6.0f + shadowOff * 2.0f, 36);
}

// 图2 Apple Music 时间戳 (2:00 / -1:06)
std::wstring formatMMSS(int secs) {
    if (secs < 0) secs = 0;
    wchar_t buf[16];
    swprintf(buf, 16, L"%d:%02d", secs / 60, secs % 60);
    return buf;
}

} // namespace

MainWindow::MainWindow(StudyRoomManager& manager)
    : manager_(manager),
      hwnd_(nullptr),
      edtQuickTask_(nullptr),
      listBox_(nullptr),
      btnAddTask_(nullptr),
      btnDoneTask_(nullptr),
      btnDelTask_(nullptr),
      btnExtraAction_(nullptr),
      hFontUi_(nullptr),
      hFontEdit_(nullptr),
      hPaperInputBrush_(CreateSolidBrush(RGB(255, 255, 255))),
      backDC_(nullptr),
      backBmp_(nullptr),
      backOldBmp_(nullptr),
      bufW_(0),
      bufH_(0),
      cachedBackdropScene_(-1),
      cachedBackdropW_(0),
      cachedBackdropH_(0),
      cachedSettingsScene_(-1),
      cachedSettingsW_(0),
      cachedSettingsH_(0),
      animTimerActive_(false),
      currentPage_(AppPage::HomeStage),
      settingsTab_(SettingsTab::Tasks),
      pageTransition_(0.0f),
      animTimeSec_(0.0f),
      carouselCurrentPos_(static_cast<float>(manager.getActiveSceneIndex())),
      carouselTargetPos_(static_cast<float>(manager.getActiveSceneIndex())),
      carouselVelocity_(0.0f),
      autoCarouselDemo_(false),
      autoSlideCooldown_(3.2f),
      cabinDoorCurrent_(0.0f),
      cabinDoorTarget_(0.0f),
      mouseNormX_(0.0f),
      mouseNormY_(0.0f),
      smoothTiltX_(0.0f),
      smoothTiltY_(0.0f),
      modelClickPulse_(0.0f),
      activeTagFilter_(L""),
      selectedQuickTag_(L"#考研数学"),
      hoveredZoneId_(-1) {
    hFontUi_ = CreateFontW(-15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS,
                           CollageArt::gdiFontName(CollageArt::FontRole::Poster));
    hFontEdit_ = CreateFontW(-16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS,
                             CollageArt::gdiFontName(CollageArt::FontRole::Poster));

    auto savedTracks = manager_.loadMusicPlaylist();
    if (!savedTracks.empty()) {
        musicPlayer_.setPlaylist(savedTracks);
    }
}

MainWindow::~MainWindow() {
    if (backDC_) {
        if (backOldBmp_) SelectObject(backDC_, backOldBmp_);
        if (backBmp_) DeleteObject(backBmp_);
        DeleteDC(backDC_);
    }
    if (hFontUi_) DeleteObject(hFontUi_);
    if (hFontEdit_) DeleteObject(hFontEdit_);
    if (hPaperInputBrush_) DeleteObject(hPaperInputBrush_);
}

void MainWindow::ensureBackBuffer(HDC refDC, int w, int h) {
    if (w <= 0 || h <= 0) return;
    if (backDC_ && bufW_ == w && bufH_ == h) return;

    if (backDC_) {
        if (backOldBmp_) SelectObject(backDC_, backOldBmp_);
        if (backBmp_) DeleteObject(backBmp_);
        DeleteDC(backDC_);
    }
    backDC_     = CreateCompatibleDC(refDC);
    backBmp_    = CreateCompatibleBitmap(refDC, w, h);
    backOldBmp_ = static_cast<HBITMAP>(SelectObject(backDC_, backBmp_));
    bufW_ = w;
    bufH_ = h;
}

void MainWindow::rebuildStageBackdropCache(int w, int h) {
    int activeIdx = manager_.getActiveSceneIndex();
    if (stageBackdropCache_ &&
        cachedBackdropScene_ == activeIdx &&
        cachedBackdropW_ == w &&
        cachedBackdropH_ == h) {
        return;
    }

    cachedBackdropScene_ = activeIdx;
    cachedBackdropW_     = w;
    cachedBackdropH_     = h;
    stageBackdropCache_  = std::make_unique<Gdiplus::Bitmap>(w, h, PixelFormat32bppPARGB);

    Gdiplus::Graphics g(stageBackdropCache_.get());
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

    const StudyScene& sc = manager_.getActiveScene();
    ScenePalette pal = sc.getPalette();

    // 1. Apple 空间银白底色 + 圆角 Bento 舞台大卡柔和弥散投影
    Gdiplus::SolidBrush appleCanvas(Dopamine::AppleBg());
    g.FillRectangle(&appleCanvas, 0, 0, w, h);

    Gdiplus::RectF cardRc(14.0f, 12.0f,
                          static_cast<float>((std::max)(400, w - 28)),
                          static_cast<float>((std::max)(300, h - 24)));
    CollageArt::softShadow(g, cardRc, 28.0f, 16.0f, 56);

    Gdiplus::GraphicsState clipSt = g.Save();
    Gdiplus::GraphicsPath cardClip;
    CollageArt::addRoundRect(cardClip, cardRc, 28.0f);
    g.SetClip(&cardClip, Gdiplus::CombineModeIntersect);

    // 2. 全屏多巴胺色彩舞台渐变底
    Gdiplus::LinearGradientBrush bgGrad(
        Gdiplus::PointF(cardRc.X, cardRc.Y),
        Gdiplus::PointF(cardRc.X, cardRc.GetBottom()),
        CollageArt::lerp(pal.stageBaseBg, Gdiplus::Color(255, 255, 255, 255), 0.12f),
        CollageArt::darker(pal.stageBaseBg, 0.86f));
    g.FillRectangle(&bgGrad, cardRc);

    // 3. 一次性烘焙多态场景环境底纹与装饰（消除每帧绘制上千个半调网点导致的卡顿）
    sc.renderAmbientMotion(g, cardRc, 0.0f);

    // 4. 一次性烘焙宽银幕美式气泡贴纸大标题
    CollageArt::bubbleText(g, sc.getPosterLine1(), CollageArt::bubbleFamily(),
                           Gdiplus::FontStyleBold, 52.0f,
                           Gdiplus::PointF(cardRc.X + cardRc.Width * 0.5f, cardRc.Y + 90.0f), -2.2f,
                           pal.secondaryPop, Gdiplus::Color(255, 255, 255, 255), 7.5f,
                           Dopamine::Ink(210), Gdiplus::PointF(4.0f, 5.0f), cardRc.Width - 160.0f);
    CollageArt::bubbleText(g, sc.getPosterLine2(), CollageArt::bubbleFamily(),
                           Gdiplus::FontStyleBold, 48.0f,
                           Gdiplus::PointF(cardRc.X + cardRc.Width * 0.5f, cardRc.Y + 144.0f), 1.8f,
                           Gdiplus::Color(255, 255, 255, 255), Dopamine::Ink(), 6.5f,
                           pal.primaryPop, Gdiplus::PointF(4.0f, 5.0f), cardRc.Width - 160.0f);

    g.Restore(clipSt);
}

void MainWindow::rebuildSettingsBackdropCache(int w, int h) {
    int activeIdx = manager_.getActiveSceneIndex();
    if (settingsBackdropCache_ &&
        cachedSettingsScene_ == activeIdx &&
        cachedSettingsW_ == w &&
        cachedSettingsH_ == h) {
        return;
    }

    cachedSettingsScene_ = activeIdx;
    cachedSettingsW_     = w;
    cachedSettingsH_     = h;
    settingsBackdropCache_ = std::make_unique<Gdiplus::Bitmap>(w, h, PixelFormat32bppPARGB);

    Gdiplus::Graphics g(settingsBackdropCache_.get());
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

    const StudyScene& sc = manager_.getActiveScene();
    ScenePalette pal = sc.getPalette();

    // 1. 与主页统一的 Apple 空间银白外底 + 圆角多巴胺拼贴舞台底框
    Gdiplus::SolidBrush appleCanvas(Dopamine::AppleBg());
    g.FillRectangle(&appleCanvas, 0, 0, w, h);

    Gdiplus::RectF stageRc(14.0f, 12.0f,
                           static_cast<float>((std::max)(400, w - 28)),
                           static_cast<float>((std::max)(300, h - 24)));
    CollageArt::softShadow(g, stageRc, 28.0f, 12.0f, 42);

    Gdiplus::GraphicsState clipSt = g.Save();
    Gdiplus::GraphicsPath stageClip;
    CollageArt::addRoundRect(stageClip, stageRc, 28.0f);
    g.SetClip(&stageClip, Gdiplus::CombineModeIntersect);

    Gdiplus::LinearGradientBrush bgGrad(
        Gdiplus::PointF(stageRc.X, stageRc.Y),
        Gdiplus::PointF(stageRc.X, stageRc.GetBottom()),
        CollageArt::lerp(pal.stageBaseBg, Gdiplus::Color(255, 255, 255, 255), 0.16f),
        CollageArt::darker(pal.stageBaseBg, 0.90f));
    g.FillRectangle(&bgGrad, stageRc);
    CollageArt::halftone(g, stageRc, 28.0f, 1.7f, Gdiplus::Color(26, 255, 255, 255));

    // 外围贴纸装饰点缀（爆炸星 + 贴角和纸胶带，强化美式拼贴一体感）
    CollageArt::starburst(g, Gdiplus::PointF(stageRc.X + 46.0f, stageRc.Y + 66.0f),
                          26.0f, 13.0f, 8, -12.0f, Dopamine::Sunny(), Dopamine::Ink(), 2.2f);
    CollageArt::starburst(g, Gdiplus::PointF(stageRc.GetRight() - 48.0f, stageRc.GetBottom() - 62.0f),
                          28.0f, 14.0f, 9, 14.0f, Dopamine::Pink(), Dopamine::Ink(), 2.2f);
    g.Restore(clipSt);

    // 2. 居中纯白模切大主卡（圆角 22px + 粗墨描边 + 偏移硬影）
    float sheetW = static_cast<float>((std::min)(1040, w - 56));
    if (sheetW < 560.0f) sheetW = static_cast<float>(w - 28);
    float sx = (w - sheetW) * 0.5f;
    Gdiplus::RectF sheetRc(sx, 20.0f, sheetW, static_cast<float>((std::max)(320, h - 40)));

    // 图2「New message」纯白 macOS/iOS Sheet：柔和弥散投影 + 1px 发丝描边（无粗黑边/硬影）
    CollageArt::iosCard(g, sheetRc, 22.0f, Gdiplus::Color(255, 255, 255, 255), 18.0f, 52);

    // 顶栏 1px #E5E5EA 分隔线
    Gdiplus::Pen hair(Dopamine::Hairline(), 1.0f);
    g.DrawLine(&hair, sheetRc.X + 18.0f, 86.0f, sheetRc.GetRight() - 18.0f, 86.0f);

    // 苹果加粗标题 + iMessage 蓝 iOS Core 小胶囊
    Gdiplus::SolidBrush inkBr(Dopamine::Ink());
    auto titleF = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 19.0f, Gdiplus::FontStyleBold);
    g.DrawString(L"FocusFlow Studio", -1, titleF.get(),
                 Gdiplus::PointF(sheetRc.X + 196.0f, 36.0f), &inkBr);
    Gdiplus::RectF tagRc(sheetRc.X + 372.0f, 39.0f, 74.0f, 24.0f);
    Gdiplus::SolidBrush blueBr(Dopamine::IosBlue());
    CollageArt::fillRound(g, blueBr, tagRc, 12.0f);
    auto tagF = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 11.5f, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::StringFormat cFmt;
    cFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    cFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    g.DrawString(L"iOS Core", -1, tagF.get(), tagRc, &cFmt, &whiteBr);
}

void MainWindow::invalidateBackdropCaches() {
    cachedBackdropScene_ = -1;
    cachedSettingsScene_ = -1;
}

void MainWindow::startAnimTimer() {
    if (!animTimerActive_ && hwnd_) {
        SetTimer(hwnd_, kTimerAnim60Fps, 16, nullptr);
        animTimerActive_ = true;
    }
}

void MainWindow::stopAnimTimerIfSettled() {
    // 在主舞台 (HomeStage) 窗口可见期间保持 3D 动态建模实时运转（键帽律动、光盘旋转、鼠标3D视差），
    // 仅在切入控制中心 (SettingsHub) 且过渡结束或窗口最小化时停表节电！
    bool windowMinimized = (hwnd_ && IsIconic(hwnd_));
    float targetPage = (currentPage_ == AppPage::SettingsHub) ? 1.0f : 0.0f;
    bool onLive3DStage = (currentPage_ == AppPage::HomeStage) && !windowMinimized;
    bool moving = onLive3DStage || (std::fabs(targetPage - pageTransition_) > 0.002f);
    if (!moving && animTimerActive_ && hwnd_) {
        KillTimer(hwnd_, kTimerAnim60Fps);
        animTimerActive_ = false;
    }
}

HMENU MainWindow::buildMenuBar() {
    HMENU bar = CreateMenu();

    HMENU hFile = CreatePopupMenu();
    AppendMenuW(hFile, MF_STRING, IDM_FILE_IMPORT,     L"导入外部学习任务文件(&I)...");
    AppendMenuW(hFile, MF_STRING, IDM_FILE_IMPORT_MP3, L"导入本地 MP3/WAV 歌曲至五月天木屋(&M)...");
    AppendMenuW(hFile, MF_STRING, IDM_FILE_EXPORT_CSV, L"导出 Excel / CSV 考研专注周报(&E)...");
    AppendMenuW(hFile, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hFile, MF_STRING, IDM_FILE_SAVE,       L"立即保存全部持久化数据(&S)\tCtrl+S");
    AppendMenuW(hFile, MF_STRING, IDM_FILE_EXIT,       L"退出系统(&X)");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(hFile), L"文件(&F)");

    HMENU hView = CreatePopupMenu();
    AppendMenuW(hView, MF_STRING, IDM_VIEW_HOME,     L"返回全屏沉浸主界面(&H)\tEsc");
    AppendMenuW(hView, MF_STRING, IDM_VIEW_SETTINGS, L"打开多巴胺控制中心(&S)\tTab");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(hView), L"页面切换(&V)");

    HMENU hScene = CreatePopupMenu();
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_0,          L"1. 深夜考研室 · 50m 真题深潜舱 (美式软木板)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_1,          L"2. 雨夜图书馆 · 90m 全真模考舱 (克莱因蓝手账)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_2,          L"3. 早咖自习舱 · 25m 早咖快冲舱 (野餐冷萃咖啡)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_3,          L"4. 绿植储物柜 · 40m 记忆复盘舱 (校园拍立得柜)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_4_MAYDAY,   L"5. 五月天音乐屋 · MojoFamily 3D 推门小木屋");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_5_SUMMARY,  L"6. 时光总览馆 · 累计总时长拼贴看板 (ALL IN)");
    AppendMenuW(hScene, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_PUSH_DOOR,  L"推开/掩上 五月天小木屋木门(&D)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_AUTO_GLIDE, L"开启/锁定 舞台自动巡航轮播(&G)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_RAIN_AUDIO, L"开启/关闭 窗外细雨白噪音(&R)");
    AppendMenuW(hScene, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_THREEJS_3D, L"打开 Three.js PBR 真实金属 3D 展厅(&3)...");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(hScene), L"场景与音乐屋(&S)");

    HMENU hTimer = CreatePopupMenu();
    AppendMenuW(hTimer, MF_STRING, IDM_TIMER_25,        L"25 分钟 · 经典番茄钟");
    AppendMenuW(hTimer, MF_STRING, IDM_TIMER_50,        L"50 分钟 · 考研深度刷题");
    AppendMenuW(hTimer, MF_STRING, IDM_TIMER_90,        L"90 分钟 · 真题套卷冲刺");
    AppendMenuW(hTimer, MF_STRING, IDM_TIMER_CUSTOM,    L"自定义番茄专注时长...");
    AppendMenuW(hTimer, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hTimer, MF_STRING, IDM_TIMER_EXAM_DATE, L"设置考研目标日倒计时...");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(hTimer), L"番茄钟设置(&T)");

    HMENU hDemo = CreatePopupMenu();
    AppendMenuW(hDemo, MF_STRING, IDM_DEMO_EX_INPUT,  L"演示 1：非法输入异常（设置 -15 分钟非法时长）");
    AppendMenuW(hDemo, MF_STRING, IDM_DEMO_EX_FILE,   L"演示 2：文件打开失败异常（读取不存在的损坏存档）");
    AppendMenuW(hDemo, MF_STRING, IDM_DEMO_EX_BOUNDS, L"演示 3：越界访问异常（访问任务容器非法下标 999）");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(hDemo), L"异常机制演示(&E)");

    HMENU hHelp = CreatePopupMenu();
    AppendMenuW(hHelp, MF_STRING, IDM_HELP_ABOUT, L"关于系统面向对象类架构说明(&A)");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(hHelp), L"帮助(&H)");

    return bar;
}

bool MainWindow::create(HINSTANCE hInstance, int nCmdShow) {
    const wchar_t* clsName = L"FocusFlowInsZineStudioWnd";
    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(WNDCLASSEXW);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = MainWindow::WndProc;
    wc.hInstance     = hInstance;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon         = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = clsName;

    if (!RegisterClassExW(&wc)) return false;

    int scrW = GetSystemMetrics(SM_CXSCREEN);
    int scrH = GetSystemMetrics(SM_CYSCREEN);
    int winW = (std::min)(1300, scrW - 60);
    int winH = (std::min)(850, scrH - 60);
    int winX = (scrW - winW) / 2;
    int winY = (scrH - winH) / 2;

    hwnd_ = CreateWindowExW(
        0, clsName,
        L"FocusFlow Studio · 美式多巴胺考研自习室 & 五月天 MojoFamily 音乐木屋",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        winX, winY, winW, winH,
        nullptr, buildMenuBar(), hInstance, this);

    if (!hwnd_) return false;

    ShowWindow(hwnd_, nCmdShow);
    UpdateWindow(hwnd_);
    return true;
}

int MainWindow::messageLoop() {
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        if (msg.message == WM_KEYDOWN && msg.hwnd == edtQuickTask_ && msg.wParam == VK_RETURN) {
            actionQuickAddTask();
            continue;
        }
        if (msg.message == WM_KEYDOWN) {
            bool ctrlDown = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            if (ctrlDown && msg.wParam == 'S') {
                onCommand(IDM_FILE_SAVE, 0);
                continue;
            }
            if (ctrlDown && msg.wParam == 'E') {
                actionExportCsv();
                continue;
            }
            if (msg.wParam == VK_ESCAPE && currentPage_ == AppPage::SettingsHub) {
                navigateToPage(AppPage::HomeStage);
                continue;
            }
            if (msg.wParam == VK_TAB && msg.hwnd != edtQuickTask_) {
                navigateToPage(currentPage_ == AppPage::HomeStage ? AppPage::SettingsHub : AppPage::HomeStage,
                               settingsTab_);
                continue;
            }
            if (currentPage_ == AppPage::HomeStage && !ctrlDown) {
                if (msg.wParam >= '1' && msg.wParam <= '6') {
                    autoCarouselDemo_ = false;
                    glideToScene(static_cast<int>(msg.wParam - '1'), 0);
                    continue;
                }
                if (msg.wParam == VK_LEFT)  { autoCarouselDemo_ = false; glideToScene(manager_.getActiveSceneIndex() - 1, -1); continue; }
                if (msg.wParam == VK_RIGHT) { autoCarouselDemo_ = false; glideToScene(manager_.getActiveSceneIndex() + 1,  1); continue; }
                if (msg.wParam == VK_SPACE) {
                    if (manager_.getActiveScene().isMusicRelaxScene()) {
                        toggleCabinDoor();
                    } else if (manager_.getActiveScene().isSummaryOverviewScene()) {
                        navigateToPage(AppPage::SettingsHub, SettingsTab::History);
                    } else {
                        autoCarouselDemo_ = false;
                        manager_.getTimer().toggleStartPause();
                        InvalidateRect(hwnd_, nullptr, FALSE);
                    }
                    continue;
                }
            }
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

void MainWindow::initControls(HWND hwnd) {
    HINSTANCE hInst = GetModuleHandleW(nullptr);

    // 1. 手账横线纸风格无边框单行输入框
    edtQuickTask_ = CreateWindowExW(
        0, L"EDIT", L"",
        WS_CHILD | ES_AUTOHSCROLL,
        0, 0, 260, 22, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_QUICK_TASK_EDIT)), hInst, nullptr);
    SendMessageW(edtQuickTask_, WM_SETFONT, reinterpret_cast<WPARAM>(hFontEdit_), TRUE);
    SendMessageW(edtQuickTask_, 0x1501 /* EM_SETCUEBANNER */, TRUE,
                 reinterpret_cast<LPARAM>(L"在这里写下今日考研任务，按回车立即记入（如：刷数一真题 / 背单词150个）..."));

    // 2. 原生自绘多巴胺贴纸按钮 (BUTTON + BS_OWNERDRAW)
    auto makeZineBtn = [&](const wchar_t* label, int id) -> HWND {
        HWND b = CreateWindowExW(
            0, L"BUTTON", label,
            WS_CHILD | BS_OWNERDRAW,
            0, 0, 110, 34, hwnd,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hInst, nullptr);
        SendMessageW(b, WM_SETFONT, reinterpret_cast<WPARAM>(hFontUi_), TRUE);
        return b;
    };

    btnAddTask_     = makeZineBtn(L"＋ 记入手账",     IDC_BTN_ADD_TASK);
    btnDoneTask_    = makeZineBtn(L"盖章完成",        IDC_BTN_DONE_TASK);
    btnDelTask_     = makeZineBtn(L"× 划掉任务",      IDC_BTN_DEL_TASK);
    btnExtraAction_ = makeZineBtn(L"＋ 导入本地MP3", IDC_BTN_EXTRA_ACTION);

    // 3. 原生自绘手账方格本列表控件 (LISTBOX + LBS_OWNERDRAWFIXED，100% 满足“列表”要求且颜值纯正 Ins 手账风！)
    listBox_ = CreateWindowExW(
        0, L"LISTBOX", L"",
        WS_CHILD | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_VSCROLL,
        0, 0, 600, 320, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_JOURNAL_LISTBOX)), hInst, nullptr);
    SendMessageW(listBox_, WM_SETFONT, reinterpret_cast<WPARAM>(hFontUi_), TRUE);
    SendMessageW(listBox_, LB_SETITEMHEIGHT, 0, 48); // 48px 大号苹果加粗手账行高

    refreshListBox();
    syncChildControlsVisibility();

    // 启动 1Hz 秒脉冲定时器 + 主舞台 3D 动态建模动画脉冲
    SetTimer(hwnd, kTimerOneSec, 1000, nullptr);
    startAnimTimer();
}

void MainWindow::layoutControls(int clientW, int clientH) {
    if (!edtQuickTask_ || !listBox_) return;

    int sheetW = (std::min)(1040, clientW - 56);
    if (sheetW < 560) sheetW = clientW - 28;
    int sheetX = (clientW - sheetW) / 2;

    int padX = sheetX + 24;
    int innerW = sheetW - 48;

    MoveWindow(edtQuickTask_, padX + 52, 257, innerW - 72, 26, TRUE);

    int btnY = 302;
    int gap  = 12;
    int bw   = (innerW - gap * 3) / 4;
    MoveWindow(btnAddTask_,     padX + (bw + gap) * 0, btnY, bw, 38, TRUE);
    MoveWindow(btnDoneTask_,    padX + (bw + gap) * 1, btnY, bw, 38, TRUE);
    MoveWindow(btnDelTask_,     padX + (bw + gap) * 2, btnY, bw, 38, TRUE);
    MoveWindow(btnExtraAction_, padX + (bw + gap) * 3, btnY, innerW - (bw + gap) * 3, 38, TRUE);

    int listY = (settingsTab_ == SettingsTab::History) ? 412 : 352;
    int listH = (std::max)(120, clientH - listY - 36);
    MoveWindow(listBox_, padX, listY, innerW, listH, TRUE);
}

void MainWindow::syncChildControlsVisibility() {
    if (!edtQuickTask_ || !listBox_) return;
    bool showPanel = (currentPage_ == AppPage::SettingsHub && pageTransition_ > 0.96f);
    bool showTools = showPanel && (settingsTab_ != SettingsTab::History);
    int toolCmd = showTools ? SW_SHOW : SW_HIDE;
    int listCmd = showPanel ? SW_SHOW : SW_HIDE;

    ShowWindow(edtQuickTask_,   toolCmd);
    ShowWindow(btnAddTask_,     toolCmd);
    ShowWindow(btnDoneTask_,    toolCmd);
    ShowWindow(btnDelTask_,     toolCmd);
    ShowWindow(btnExtraAction_, toolCmd);
    ShowWindow(listBox_,        listCmd);
}

void MainWindow::switchSettingsTab(SettingsTab targetTab) {
    settingsTab_ = targetTab;
    refreshListBox();
    if (hwnd_) {
        RECT rc;
        GetClientRect(hwnd_, &rc);
        layoutControls(rc.right - rc.left, rc.bottom - rc.top);
    }
    syncChildControlsVisibility();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::navigateToPage(AppPage targetPage, SettingsTab targetTab) {
    hoveredZoneId_  = -1;
    currentPage_    = targetPage;
    pageTransition_ = (targetPage == AppPage::SettingsHub) ? 1.0f : 0.0f;
    if (targetPage == AppPage::SettingsHub) {
        switchSettingsTab(targetTab);
        stopAnimTimerIfSettled();
    } else {
        syncChildControlsVisibility();
        startAnimTimer();
    }
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::refreshListBox() {
    if (!listBox_) return;
    SendMessageW(listBox_, WM_SETREDRAW, FALSE, 0);
    SendMessageW(listBox_, LB_RESETCONTENT, 0, 0);
    listRows_.clear();

    int selIndex = -1;

    if (settingsTab_ == SettingsTab::Tasks) {
        SetWindowTextW(btnExtraAction_, L"导入任务存档");
        auto visible = manager_.queryTasks(activeTagFilter_);
        for (size_t i = 0; i < visible.size(); ++i) {
            const StudyTask* t = visible[i];
            ListRowData row;
            row.entityId        = t->getId();
            row.checkedOrActive = t->isFinished();
            row.isCurrentBound  = (t->getId() == manager_.getSelectedTaskId());
            row.badgeTag        = t->getSubjectTag();
            row.mainText        = t->getTitle();
            row.rightMeta       = t->getProgressSummary();
            listRows_.push_back(row);

            SendMessageW(listBox_, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(t->getTitle().c_str()));
            if (row.isCurrentBound) selIndex = static_cast<int>(i);
        }
    } else if (settingsTab_ == SettingsTab::Playlist) {
        SetWindowTextW(btnExtraAction_, L"＋ 导入本地MP3");
        const auto& tracks = musicPlayer_.getPlaylist();
        for (size_t i = 0; i < tracks.size(); ++i) {
            bool isCur = (static_cast<int>(i) == musicPlayer_.getCurrentIndex());
            ListRowData row;
            row.entityId        = static_cast<int>(i);
            row.checkedOrActive = (isCur && musicPlayer_.isPlaying());
            row.isCurrentBound  = isCur;
            row.badgeTag        = L"SIDE A-0" + std::to_wstring(i + 1);
            row.mainText        = tracks[i].title;
            row.rightMeta       = tracks[i].subtitle;
            listRows_.push_back(row);

            SendMessageW(listBox_, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(tracks[i].title.c_str()));
            if (isCur) selIndex = static_cast<int>(i);
        }
    } else {
        SetWindowTextW(btnExtraAction_, L"↗ 导出CSV周报");
        const auto& hist = manager_.getHistory();
        for (size_t i = 0; i < hist.size(); ++i) {
            ListRowData row;
            row.entityId        = -1;
            row.checkedOrActive = true;
            row.isCurrentBound  = false;
            row.badgeTag        = hist[i].sceneName;
            row.mainText        = hist[i].taskTitle + L"  (" + hist[i].finishedAt + L")";
            row.rightMeta       = std::to_wstring(hist[i].durationMinutes) + L" MIN · +" +
                                  std::to_wstring(hist[i].earnedPoints) + L" PTS";
            listRows_.push_back(row);
            SendMessageW(listBox_, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(row.mainText.c_str()));
        }
    }

    if (selIndex >= 0) {
        SendMessageW(listBox_, LB_SETCURSEL, static_cast<WPARAM>(selIndex), 0);
    }
    SendMessageW(listBox_, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(listBox_, nullptr, TRUE);
    InvalidateRect(btnExtraAction_, nullptr, FALSE);
}

bool MainWindow::confirmLeaveRunningScene(int targetSceneIndex) {
    int n = static_cast<int>(manager_.getSceneCount());
    if (n <= 0) return true;
    int wrapped = ((targetSceneIndex % n) + n) % n;
    int curIdx  = manager_.getActiveSceneIndex();
    if (wrapped == curIdx) return true;

    const StudyScene& curScene = manager_.getActiveScene();
    if (!curScene.isMusicRelaxScene() &&
        !curScene.isSummaryOverviewScene() &&
        manager_.getTimer().isRunning()) {
        std::wstring warn =
            L"当前「" + curScene.getSceneName() + L"」正在独立计时专注中（剩余 " +
            manager_.getTimer().formatRemainingMMSS() + L"）！\r\n\r\n"
            L"每个自习室场景独立计算专注时间。若现在中途切换场景，本轮正在进行的专注计时将被中断并重置。\r\n\r\n"
            L"确定要放弃本轮计时并离开当前自习室吗？";
        int ans = MessageBoxW(hwnd_, warn.c_str(),
                              L"专注防退出保护 · 独立场景计时",
                              MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
        if (ans != IDYES) {
            return false;
        }
        manager_.getTimer().resetCurrentPhase();
    }
    return true;
}

void MainWindow::glideToScene(int sceneIndex, int directionHint) {
    int n = static_cast<int>(manager_.getSceneCount());
    if (n <= 0) return;
    if (!confirmLeaveRunningScene(sceneIndex)) {
        InvalidateRect(hwnd_, nullptr, FALSE);
        return;
    }
    int wrapped = ((sceneIndex % n) + n) % n;
    manager_.setActiveSceneIndex(wrapped);

    if (!manager_.getActiveScene().isMusicRelaxScene()) {
        cabinDoorTarget_ = 0.0f;
    }

    float curMod = std::fmod(carouselTargetPos_, static_cast<float>(n));
    if (curMod < 0.0f) curMod += static_cast<float>(n);
    float diff = static_cast<float>(wrapped) - curMod;

    if (directionHint > 0 && diff <= 0.0f) diff += static_cast<float>(n);
    else if (directionHint < 0 && diff >= 0.0f) diff -= static_cast<float>(n);
    else if (directionHint == 0) {
        if (diff > n * 0.5f) diff -= static_cast<float>(n);
        if (diff < -n * 0.5f) diff += static_cast<float>(n);
    }
    carouselTargetPos_ += diff;
    modelClickPulse_ = 0.85f;
    startAnimTimer();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::toggleCabinDoor() {
    if (!manager_.getActiveScene().isMusicRelaxScene()) {
        if (!confirmLeaveRunningScene(4)) return;
        glideToScene(4, 0);
        cabinDoorTarget_ = 1.0f;
        audio_.setRainNoiseEnabled(false);
        musicPlayer_.play();
        startAnimTimer();
        return;
    }

    if (cabinDoorTarget_ < 0.5f) {
        cabinDoorTarget_ = 1.0f;
        audio_.setRainNoiseEnabled(false);
        if (!musicPlayer_.isPlaying()) {
            musicPlayer_.play();
        }
    } else {
        cabinDoorTarget_ = 0.0f;
        musicPlayer_.pause();
    }
    startAnimTimer();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::onAnimTick() {
    animTimeSec_ += 0.016f;

    // 干脆利落的 60FPS 响应系数 (0.20 ~ 0.25)，指哪打哪绝不拖泥带水
    float targetPage = (currentPage_ == AppPage::SettingsHub) ? 1.0f : 0.0f;
    bool wasSettled = (pageTransition_ > 0.96f);
    float pDiff = targetPage - pageTransition_;
    if (std::fabs(pDiff) > 0.002f) {
        pageTransition_ += pDiff * 0.26f;
    } else {
        pageTransition_ = targetPage;
    }
    if (wasSettled != (pageTransition_ > 0.96f)) {
        syncChildControlsVisibility();
    }

    if (currentPage_ == AppPage::HomeStage && autoCarouselDemo_ &&
        !manager_.getTimer().isRunning() && cabinDoorTarget_ < 0.1f) {
        autoSlideCooldown_ -= 0.016f;
        if (autoSlideCooldown_ <= 0.0f) {
            glideToScene(manager_.getActiveSceneIndex() + 1, 1);
            autoSlideCooldown_ = 3.2f;
        }
    }

    float cDiff = carouselTargetPos_ - carouselCurrentPos_;
    // 阻尼弹簧动力学：让 3D 模型场景切换拥有 Bocanada 转台般富有弹性的立体旋转落位感！
    float springForce = cDiff * 0.14f;
    carouselVelocity_ = (carouselVelocity_ + springForce) * 0.72f;
    if (std::fabs(cDiff) > 0.0008f || std::fabs(carouselVelocity_) > 0.0008f) {
        carouselCurrentPos_ += carouselVelocity_;
    } else {
        carouselCurrentPos_ = carouselTargetPos_;
        carouselVelocity_   = 0.0f;
    }

    smoothTiltX_ += (mouseNormX_ - smoothTiltX_) * 0.14f;
    smoothTiltY_ += (mouseNormY_ - smoothTiltY_) * 0.14f;
    if (modelClickPulse_ > 0.005f) {
        modelClickPulse_ *= 0.88f;
    } else {
        modelClickPulse_ = 0.0f;
    }

    float dDiff = cabinDoorTarget_ - cabinDoorCurrent_;
    if (std::fabs(dDiff) > 0.002f) {
        cabinDoorCurrent_ += dDiff * 0.16f;
    } else {
        cabinDoorCurrent_ = cabinDoorTarget_;
    }

    InvalidateRect(hwnd_, nullptr, FALSE);
    stopAnimTimerIfSettled();
}

void MainWindow::onPomodoroSecondTick() {
    bool finishedNow = manager_.getTimer().tickOneSecond();
    if (finishedNow) {
        bool wasMusic = musicPlayer_.isPlaying();
        bool wasRain  = audio_.isRainNoisePlaying();
        if (wasMusic) musicPlayer_.pause();
        audio_.playCompletionChime();

        std::wstring summary = manager_.completeCurrentFocusSession(false);
        invalidateBackdropCaches();
        refreshListBox();
        InvalidateRect(hwnd_, nullptr, FALSE);

        MessageBoxW(hwnd_, summary.c_str(), L"番茄钟专注完成 · 多态结算打卡", MB_OK | MB_ICONINFORMATION);
        if (wasMusic) musicPlayer_.play();
        else if (wasRain) audio_.setRainNoiseEnabled(true);
    } else if (manager_.getTimer().isRunning()) {
        InvalidateRect(hwnd_, nullptr, FALSE);
    }
}

void MainWindow::onPaint(HDC hdc) {
    RECT rc;
    GetClientRect(hwnd_, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    ensureBackBuffer(hdc, w, h);

    {
        Gdiplus::Graphics g(backDC_);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        hitZones_.clear();

        float t = CollageArt::clamp01(pageTransition_);
        if (t > 0.002f && t < 0.998f) {
            Gdiplus::SolidBrush appleCanvas(Dopamine::AppleBg());
            g.FillRectangle(&appleCanvas, 0, 0, w, h);
        }
        if (t < 0.998f) {
            drawFullImmersiveHome(g, w, h, -t * w * 0.30f);
        }
        if (t > 0.002f) {
            drawInsEditorialSettings(g, w, h, (1.0f - t) * w);
        }
    }

    BitBlt(hdc, 0, 0, w, h, backDC_, 0, 0, SRCCOPY);
}

// ============================================================================
// 页面一：100% 全屏纯净沉浸主界面 (HomeStage) —— 恢复 v2.1 美式拼贴 + 缓存极速渲染
// ============================================================================
void MainWindow::drawFullImmersiveHome(Gdiplus::Graphics& g, int w, int h, float slideOffsetX) {
    rebuildStageBackdropCache(w, h);

    // 1. 0.2ms 极速贴上预烘焙的整页静态舞台底图（含 #F5F5F7 底色、柔和阴影、渐变背景、环境纹理与气泡大标题）
    if (stageBackdropCache_) {
        Gdiplus::InterpolationMode oldMode = g.GetInterpolationMode();
        g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
        g.DrawImage(stageBackdropCache_.get(), static_cast<int>(slideOffsetX), 0);
        g.SetInterpolationMode(oldMode);
    }

    Gdiplus::RectF cardRc(14.0f + slideOffsetX, 12.0f,
                          static_cast<float>((std::max)(400, w - 28)),
                          static_cast<float>((std::max)(300, h - 24)));

    Gdiplus::GraphicsState clipSt = g.Save();
    Gdiplus::GraphicsPath cardClip;
    CollageArt::addRoundRect(cardClip, cardRc, 28.0f);
    g.SetClip(&cardClip, Gdiplus::CombineModeIntersect);

    const StudyScene& activeScene = manager_.getActiveScene();
    ScenePalette pal = activeScene.getPalette();

    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    auto poster14 = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 14.0f, Gdiplus::FontStyleBold);
    auto poster13 = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 13.5f, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush inkBr(Dopamine::Ink());
    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));

    // ==================== 2. 顶部图2 iOS Core 悬浮顶栏 ====================
    // 左上角：图2「MESSAGES · now」通知胶囊 —— 绿色圆角方形图标 + 累计番茄/时长（点击直达专注汇总）
    Gdiplus::RectF leftStatPill(cardRc.X + 22.0f, cardRc.Y + 16.0f, 214.0f, 42.0f);
    if (currentPage_ == AppPage::HomeStage) hitZones_.push_back({ZONE_HOME_OPEN_SUMMARY, leftStatPill});
    bool hovStat = (hoveredZoneId_ == ZONE_HOME_OPEN_SUMMARY);
    CollageArt::iosCard(g, leftStatPill, 21.0f,
                        hovStat ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(238, 255, 255, 255),
                        hovStat ? 12.0f : 8.0f, 40);
    Gdiplus::RectF statIcon(leftStatPill.X + 9.0f, leftStatPill.Y + 8.0f, 26.0f, 26.0f);
    Gdiplus::SolidBrush greenBr(Dopamine::IosGreen());
    CollageArt::fillRound(g, greenBr, statIcon, 7.0f);
    CollageArt::icon(g, CollageArt::Icon::Check,
                     Gdiplus::RectF(statIcon.X + 5.0f, statIcon.Y + 5.0f, 16.0f, 16.0f),
                     Gdiplus::Color(255, 255, 255, 255), 2.4f);
    std::wstring tomCount = std::to_wstring(manager_.getConfig().totalPomodoroCount) + L" 番茄 · " +
                            formatFocusDurationCompact(manager_.getTotalFocusedMinutes());
    g.DrawString(tomCount.c_str(), -1, poster13.get(),
                 Gdiplus::RectF(leftStatPill.X + 40.0f, leftStatPill.Y, leftStatPill.Width - 48.0f, leftStatPill.Height),
                 &centerFmt, &inkBr);

    // 图2 Focus Mode 胶囊：开启时 iOS 蓝，静音时毛玻璃灰白
    bool rainOn = audio_.isRainNoisePlaying();
    Gdiplus::RectF rainPill(leftStatPill.GetRight() + 10.0f, cardRc.Y + 16.0f, 132.0f, 42.0f);
    if (currentPage_ == AppPage::HomeStage) hitZones_.push_back({ZONE_HOME_RAIN_TOGGLE, rainPill});
    CollageArt::iosCard(g, rainPill, 21.0f,
                        rainOn ? Dopamine::IosBlue() : Gdiplus::Color(238, 255, 255, 255), 8.0f, 40);
    Gdiplus::Color rainFg = rainOn ? Gdiplus::Color(255, 255, 255, 255) : Dopamine::Ink();
    Gdiplus::SolidBrush rainFgBr(rainFg);
    CollageArt::icon(g, rainOn ? CollageArt::Icon::Speaker : CollageArt::Icon::SpeakerMute,
                     Gdiplus::RectF(rainPill.X + 14.0f, rainPill.Y + 10.0f, 22.0f, 22.0f), rainFg, 2.3f);
    g.DrawString(rainOn ? L"雨声开启" : L"雨声静音", -1, poster13.get(),
                 Gdiplus::RectF(rainPill.X + 34.0f, rainPill.Y, rainPill.Width - 40.0f, rainPill.Height),
                 &centerFmt, &rainFgBr);

    // 正上方居中：图2 搜索栏胶囊 (🔍 |) —— 纯白 + 1.2px 深色发丝描边 + 光标竖线
    int daysLeft = manager_.getDaysUntilExam();
    std::wstring examStr = L"距考研 " + manager_.getConfig().examDate + L"  冲刺 " +
                           std::to_wstring(daysLeft) + L" 天";
    Gdiplus::RectF examPill(cardRc.X + cardRc.Width * 0.5f - 173.0f, cardRc.Y + 16.0f, 346.0f, 42.0f);
    if (currentPage_ == AppPage::HomeStage) hitZones_.push_back({ZONE_HOME_EXAM_PILL, examPill});
    CollageArt::softShadow(g, examPill, 21.0f, 8.0f, 34);
    Gdiplus::SolidBrush pureWhite(Gdiplus::Color(255, 255, 255, 255));
    CollageArt::fillRound(g, pureWhite, examPill, 21.0f);
    Gdiplus::Pen searchRim(Gdiplus::Color(hoveredZoneId_ == ZONE_HOME_EXAM_PILL ? 160 : 95, 20, 20, 28), 1.2f);
    CollageArt::strokeRound(g, searchRim, examPill, 21.0f);
    CollageArt::icon(g, CollageArt::Icon::Calendar,
                     Gdiplus::RectF(examPill.X + 16.0f, examPill.Y + 10.0f, 22.0f, 22.0f), Dopamine::Ink(), 2.2f);
    Gdiplus::Pen cursorPen(Dopamine::Ink(), 2.0f);
    g.DrawLine(&cursorPen, examPill.X + 46.0f, examPill.Y + 11.0f, examPill.X + 46.0f, examPill.GetBottom() - 11.0f);
    g.DrawString(examStr.c_str(), -1, poster13.get(),
                 Gdiplus::RectF(examPill.X + 50.0f, examPill.Y, examPill.Width - 60.0f, examPill.Height),
                 &centerFmt, &inkBr);

    // 右上角入口：图2「Personal / Get Started」体育场胶囊（曜石黑 + 圆形图标位）
    Gdiplus::RectF settingsEntryBtn(cardRc.GetRight() - 212.0f, cardRc.Y + 16.0f, 190.0f, 42.0f);
    if (currentPage_ == AppPage::HomeStage) hitZones_.push_back({ZONE_HOME_OPEN_SETTINGS, settingsEntryBtn});
    bool hovSet = (hoveredZoneId_ == ZONE_HOME_OPEN_SETTINGS);
    CollageArt::iosCard(g, settingsEntryBtn, 21.0f,
                        hovSet ? Dopamine::IosBlue() : Gdiplus::Color(255, 22, 22, 28), hovSet ? 14.0f : 10.0f, 56);
    Gdiplus::RectF entryIcon(settingsEntryBtn.X + 7.0f, settingsEntryBtn.Y + 7.0f, 28.0f, 28.0f);
    Gdiplus::SolidBrush entryIconBg(Gdiplus::Color(60, 255, 255, 255));
    g.FillEllipse(&entryIconBg, entryIcon);
    CollageArt::icon(g, CollageArt::Icon::List,
                     Gdiplus::RectF(entryIcon.X + 6.0f, entryIcon.Y + 6.0f, 16.0f, 16.0f),
                     Gdiplus::Color(255, 255, 255, 255), 2.2f);
    g.DrawString(L"任务与设置  ›", -1, poster14.get(),
                 Gdiplus::RectF(settingsEntryBtn.X + 38.0f, settingsEntryBtn.Y, settingsEntryBtn.Width - 44.0f, settingsEntryBtn.Height),
                 &centerFmt, &whiteBr);

    // ==================== 3. 6大场景水平轮播主视觉 ====================
    int sceneCount = static_cast<int>(manager_.getSceneCount());
    float stripY   = cardRc.GetBottom() - 220.0f;
    float availTop = cardRc.Y + 176.0f;
    float availBot = stripY - 10.0f;
    float availH   = (std::max)(156.0f, availBot - availTop);
    float heroCenterY   = availTop + availH * 0.48f;
    float baseHeroScale = (std::min)(1.16f, (std::max)(0.68f, availH / 282.0f));
    float spacing       = cardRc.Width * 0.45f;

    for (int i = 0; i < sceneCount; ++i) {
        float rel = static_cast<float>(i) - std::fmod(carouselCurrentPos_, static_cast<float>(sceneCount));
        while (rel > sceneCount * 0.5f)  rel -= static_cast<float>(sceneCount);
        while (rel < -sceneCount * 0.5f) rel += static_cast<float>(sceneCount);
        if (std::fabs(rel) > 1.35f) continue;

        float absRel = (std::min)(1.2f, std::fabs(rel));
        float itemX = cardRc.X + cardRc.Width * 0.5f + rel * spacing;
        float itemY = heroCenterY + absRel * 16.0f;
        float itemScale = baseHeroScale * (1.0f - 0.26f * (std::min)(1.0f, absRel));
        const StudyScene& sc = manager_.getSceneAt(static_cast<size_t>(i));
        float doorVal = sc.isMusicRelaxScene() ? cabinDoorCurrent_ : 0.0f;

        Scene3DMotion m3d;
        m3d.carouselRel  = rel;
        m3d.mouseYaw     = smoothTiltX_ * (1.0f - (std::min)(1.0f, absRel));
        m3d.mousePitch   = smoothTiltY_ * (1.0f - (std::min)(1.0f, absRel));
        m3d.clickPulse   = (absRel < 0.35f) ? modelClickPulse_ : 0.0f;
        m3d.timerRunning = (!sc.isMusicRelaxScene() && !sc.isSummaryOverviewScene() &&
                            manager_.getSceneTimer(static_cast<size_t>(i)).isRunning());

        sc.renderHeroTotem(g, itemX, itemY, itemScale, animTimeSec_,
                           doorVal, musicPlayer_.isPlaying(), m3d);
    }

    if (currentPage_ == AppPage::HomeStage) {
        Gdiplus::RectF modelHit(cardRc.X + cardRc.Width * 0.5f - 175.0f,
                                heroCenterY - 138.0f, 350.0f, 278.0f);
        hitZones_.push_back({ZONE_STAGE_HERO_CENTER, modelHit});
    }

    // 左右毛玻璃圆形箭头（放大至 54x54，图标放大至 28x28 加粗）
    Gdiplus::RectF prevRc(cardRc.X + 24.0f, heroCenterY - 27.0f, 54.0f, 54.0f);
    Gdiplus::RectF nextRc(cardRc.GetRight() - 78.0f, heroCenterY - 27.0f, 54.0f, 54.0f);
    if (currentPage_ == AppPage::HomeStage) {
        hitZones_.push_back({ZONE_STAGE_PREV, prevRc});
        hitZones_.push_back({ZONE_STAGE_NEXT, nextRc});
    }
    Gdiplus::SolidBrush navBr1(Gdiplus::Color(hoveredZoneId_ == ZONE_STAGE_PREV ? 252 : 215, 255, 255, 255));
    Gdiplus::SolidBrush navBr2(Gdiplus::Color(hoveredZoneId_ == ZONE_STAGE_NEXT ? 252 : 215, 255, 255, 255));
    g.FillEllipse(&navBr1, prevRc);
    g.FillEllipse(&navBr2, nextRc);
    CollageArt::icon(g, CollageArt::Icon::ChevronLeft,
                     Gdiplus::RectF(prevRc.X + 13.0f, prevRc.Y + 13.0f, 28.0f, 28.0f), Dopamine::Ink(), 2.8f);
    CollageArt::icon(g, CollageArt::Icon::ChevronRight,
                     Gdiplus::RectF(nextRc.X + 13.0f, nextRc.Y + 13.0f, 28.0f, 28.0f), Dopamine::Ink(), 2.8f);

    // ==================== 4. 居中悬浮的 6 枚美式拼贴场景切换贴纸坞 ====================
    float stripW = (std::min)(786.0f, cardRc.Width - 68.0f);
    float stripX = cardRc.X + (cardRc.Width - stripW) * 0.5f;
    float gapS   = 11.0f;
    float logoW  = (stripW - gapS * (sceneCount - 1)) / static_cast<float>(sceneCount);
    for (int i = 0; i < sceneCount; ++i) {
        Gdiplus::RectF bRc(stripX + i * (logoW + gapS), stripY, logoW, 72.0f);
        int zid = ZONE_SCENE_LOGO_BASE + i;
        if (currentPage_ == AppPage::HomeStage) hitZones_.push_back({zid, bRc});
        bool isAct = (manager_.getActiveSceneIndex() == i);
        bool isHov = (hoveredZoneId_ == zid);
        manager_.getSceneAt(static_cast<size_t>(i)).renderCollageLogo(g, bRc, isAct, isHov, animTimeSec_);
    }

    // ==================== 5. 底部居中 Apple 毛玻璃悬浮控制舱 ====================
    float dockW = (std::min)(720.0f, cardRc.Width - 52.0f);
    float dockX = cardRc.X + (cardRc.Width - dockW) * 0.5f;
    float dockY = cardRc.GetBottom() - 134.0f;
    Gdiplus::RectF dockRc(dockX, dockY, dockW, 120.0f);

    if (activeScene.isMusicRelaxScene()) {
        drawHomeCabinMusicDock(g, dockRc);
    } else if (activeScene.isSummaryOverviewScene()) {
        drawHomeSummaryDock(g, dockRc);
    } else {
        drawHomeStudyDock(g, dockRc, pal);
    }

    g.Restore(clipSt);

    Gdiplus::Pen outerRim(Gdiplus::Color(135, 255, 255, 255), 1.6f);
    CollageArt::strokeRound(g, outerRim, cardRc, 28.0f);
}

void MainWindow::drawHomeStudyDock(Gdiplus::Graphics& g,
                                   const Gdiplus::RectF& dockRc,
                                   const ScenePalette& pal) {
    // 图2 Apple Music 纯白播放器卡片
    CollageArt::iosCard(g, dockRc, 22.0f, Gdiplus::Color(250, 255, 255, 255), 14.0f, 48);

    Gdiplus::SolidBrush inkBr(Dopamine::Ink());
    Gdiplus::SolidBrush grayBr(Dopamine::AppleGray());
    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::StringFormat noWrap;
    noWrap.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    noWrap.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    std::wstring mmss = manager_.getTimer().formatRemainingMMSS();
    Gdiplus::Font clockFont(CollageArt::displayFamily(), 44.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    g.DrawString(mmss.c_str(), -1, &clockFont,
                 Gdiplus::RectF(dockRc.X + 18.0f, dockRc.Y + 2.0f, 182.0f, 54.0f), nullptr, &inkBr);

    const StudyTask* curTask = manager_.findTaskById(manager_.getSelectedTaskId());
    std::wstring taskText = curTask
        ? (curTask->getSubjectTag() + L" · " + curTask->getTitle())
        : L"点击此处选择或新建考研冲刺任务";
    Gdiplus::RectF taskJumpRc(dockRc.X + 200.0f, dockRc.Y + 11.0f, dockRc.Width - 380.0f, 28.0f);
    if (currentPage_ == AppPage::HomeStage) hitZones_.push_back({ZONE_STAGE_TASK_JUMP, taskJumpRc});

    auto titleFont = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 14.5f, Gdiplus::FontStyleBold);
    g.DrawString(taskText.c_str(), -1, titleFont.get(),
                 Gdiplus::RectF(taskJumpRc.X, taskJumpRc.Y, taskJumpRc.Width - 20.0f, taskJumpRc.Height),
                 &noWrap, &inkBr);
    CollageArt::icon(g, CollageArt::Icon::ChevronRight,
                     Gdiplus::RectF(taskJumpRc.GetRight() - 18.0f, taskJumpRc.Y + 4.0f, 16.0f, 16.0f),
                     Dopamine::Ink(), 2.2f);

    std::wstring subLine = manager_.getTimer().getPhaseLabel() + L" · " +
                           manager_.getActiveScene().getCuratedPlanTag();
    auto subFont = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 12.0f, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush slateBr(Gdiplus::Color(255, 88, 92, 108));
    g.DrawString(subLine.c_str(), -1, subFont.get(),
                 Gdiplus::RectF(dockRc.X + 200.0f, dockRc.Y + 40.0f, dockRc.Width - 380.0f, 20.0f),
                 &noWrap, &slateBr);

    // 图2 曜石黑 Cut | Copy | Paste 连体分段条：25m / 50m / 90m
    int curDur = manager_.getTimer().getFocusDurationMinutes();
    const int qMins[3] = {25, 50, 90};
    const int qZones[3] = {ZONE_STAGE_QUICK_25, ZONE_STAGE_QUICK_50, ZONE_STAGE_QUICK_90};
    Gdiplus::RectF segRc(dockRc.GetRight() - 176.0f, dockRc.Y + 13.0f, 156.0f, 28.0f);
    int actSeg = -1, hovSeg = -1;
    for (int i = 0; i < 3; ++i) {
        Gdiplus::RectF qRc(segRc.X + i * 52.0f, segRc.Y, 52.0f, segRc.Height);
        if (currentPage_ == AppPage::HomeStage) hitZones_.push_back({qZones[i], qRc});
        if (curDur == qMins[i]) actSeg = i;
        if (hoveredZoneId_ == qZones[i]) hovSeg = i;
    }
    CollageArt::iosSegmentedBar(g, segRc, {L"25m", L"50m", L"90m"}, actSeg, hovSeg, true, 12.0f, true);

    // 图2 Apple Music 细进度条 + 实心圆点滑块 + 左右时间戳
    float ratio = manager_.getTimer().getProgressRatio();
    int totalSec = manager_.getTimer().getTotalPhaseSeconds();
    int remainSec = manager_.getTimer().getRemainingSeconds();
    Gdiplus::RectF trackRc(dockRc.X + 62.0f, dockRc.Y + 60.0f, dockRc.Width - 124.0f, 12.0f);
    CollageArt::iosScrubBar(g, trackRc, ratio,
                            manager_.getTimer().isRunning() ? Dopamine::IosBlue() : Gdiplus::Color(255, 28, 28, 34));
    Gdiplus::Font stampFont(CollageArt::displayFamily(), 11.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::StringFormat leftMid;
    leftMid.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::StringFormat rightMid;
    rightMid.SetAlignment(Gdiplus::StringAlignmentFar);
    rightMid.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    g.DrawString(formatMMSS(totalSec - remainSec).c_str(), -1, &stampFont,
                 Gdiplus::RectF(dockRc.X + 20.0f, trackRc.Y - 2.0f, 40.0f, 16.0f), &leftMid, &grayBr);
    g.DrawString((L"-" + formatMMSS(remainSec)).c_str(), -1, &stampFont,
                 Gdiplus::RectF(dockRc.GetRight() - 62.0f, trackRc.Y - 2.0f, 42.0f, 16.0f), &rightMid, &grayBr);
    (void)pal;

    float by = dockRc.Y + 79.0f;
    Gdiplus::RectF bPlay(dockRc.X + 22.0f, by, 168.0f, 33.0f);
    Gdiplus::RectF bFin(dockRc.X + 200.0f, by, 152.0f, 33.0f);
    Gdiplus::RectF bRst(dockRc.X + 362.0f, by, 102.0f, 33.0f);
    Gdiplus::RectF bAuto(dockRc.X + 474.0f, by, dockRc.Width - 496.0f, 33.0f);

    if (currentPage_ == AppPage::HomeStage) {
        hitZones_.push_back({ZONE_STAGE_START_PAUSE, bPlay});
        hitZones_.push_back({ZONE_STAGE_FINISH_NOW,  bFin});
        hitZones_.push_back({ZONE_STAGE_RESET,       bRst});
        hitZones_.push_back({ZONE_STAGE_AUTOGLIDE,   bAuto});
    }

    bool running = manager_.getTimer().isRunning();
    CollageArt::iosCard(g, bPlay, 16.5f, running ? Dopamine::Tomato() : Dopamine::IosBlue(), 8.0f, 44);
    auto studyBtnFont = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 13.0f, Gdiplus::FontStyleBold);
    CollageArt::icon(g, running ? CollageArt::Icon::Pause : CollageArt::Icon::Play,
                     Gdiplus::RectF(bPlay.X + 24.0f, bPlay.Y + 8.0f, 17.0f, 17.0f),
                     Gdiplus::Color(255, 255, 255, 255), 2.3f);
    g.DrawString(running ? L"暂停专注" : L"开始专注", -1, studyBtnFont.get(),
                 Gdiplus::RectF(bPlay.X + 18.0f, bPlay.Y, bPlay.Width - 18.0f, bPlay.Height),
                 &centerFmt, &whiteBr);

    Gdiplus::Color softGrayCol(255, 242, 244, 248);
    CollageArt::iosCard(g, bFin, 16.5f,
                        hoveredZoneId_ == ZONE_STAGE_FINISH_NOW ? Gdiplus::Color(255, 230, 248, 236) : softGrayCol, 0.0f, 0);
    CollageArt::icon(g, CollageArt::Icon::Check,
                     Gdiplus::RectF(bFin.X + 14.0f, bFin.Y + 8.0f, 17.0f, 17.0f),
                     Dopamine::IosGreen(), 2.5f);
    g.DrawString(L"完成本轮打卡", -1, studyBtnFont.get(),
                 Gdiplus::RectF(bFin.X + 16.0f, bFin.Y, bFin.Width - 16.0f, bFin.Height),
                 &centerFmt, &inkBr);

    CollageArt::iosCard(g, bRst, 16.5f,
                        hoveredZoneId_ == ZONE_STAGE_RESET ? Gdiplus::Color(255, 232, 234, 240) : softGrayCol, 0.0f, 0);
    CollageArt::icon(g, CollageArt::Icon::Reset,
                     Gdiplus::RectF(bRst.X + 14.0f, bRst.Y + 8.5f, 16.0f, 16.0f),
                     Dopamine::Ink(), 2.2f);
    g.DrawString(L"重置", -1, studyBtnFont.get(),
                 Gdiplus::RectF(bRst.X + 14.0f, bRst.Y, bRst.Width - 14.0f, bRst.Height),
                 &centerFmt, &inkBr);

    CollageArt::iosCard(g, bAuto, 16.5f, autoCarouselDemo_ ? Gdiplus::Color(255, 22, 22, 28) : softGrayCol, 0.0f, 0);
    g.DrawString(autoCarouselDemo_ ? L"自动轮播: 开启" : L"自动轮播: 锁定", -1, studyBtnFont.get(), bAuto, &centerFmt,
                 autoCarouselDemo_ ? &whiteBr : &inkBr);
}

void MainWindow::drawHomeCabinMusicDock(Gdiplus::Graphics& g, const Gdiplus::RectF& dockRc) {
    CollageArt::iosCard(g, dockRc, 22.0f, Gdiplus::Color(250, 255, 255, 255), 14.0f, 48);

    Gdiplus::SolidBrush inkBr(Dopamine::Ink());
    Gdiplus::SolidBrush grayBr(Dopamine::AppleGray());
    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::StringFormat noWrap;
    noWrap.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    noWrap.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    bool doorOpened = (cabinDoorTarget_ > 0.5f);
    const MusicTrack* cur = musicPlayer_.getCurrentTrack();

    // 图2 Apple Music 左上角圆角方形专辑封面 + 右上角 (5) 圆圈徽标
    Gdiplus::RectF coverRc(dockRc.X + 18.0f, dockRc.Y + 12.0f, 50.0f, 50.0f);
    Gdiplus::LinearGradientBrush covBr(
        Gdiplus::PointF(coverRc.X, coverRc.Y), Gdiplus::PointF(coverRc.GetRight(), coverRc.GetBottom()),
        Dopamine::IosBlue(), Dopamine::Cobalt());
    CollageArt::fillRound(g, covBr, coverRc, 10.0f);
    CollageArt::icon(g, CollageArt::Icon::Note,
                     Gdiplus::RectF(coverRc.X + 11.0f, coverRc.Y + 11.0f, 28.0f, 28.0f),
                     Gdiplus::Color(255, 255, 255, 255), 2.4f);

    Gdiplus::RectF badge5(dockRc.GetRight() - 44.0f, dockRc.Y + 14.0f, 24.0f, 24.0f);
    Gdiplus::Pen badgePen(Dopamine::Ink(), 1.4f);
    g.DrawEllipse(&badgePen, badge5);
    Gdiplus::Font badgeFont(CollageArt::displayFamily(), 12.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    g.DrawString(L"5", -1, &badgeFont, badge5, &centerFmt, &inkBr);

    // 细进度条（播放时按动画时间缓慢推进的可视化滑块）
    float musicProg = musicPlayer_.isPlaying()
        ? std::fmod(animTimeSec_ / 240.0f, 1.0f)
        : (doorOpened ? 0.38f : 0.0f);
    CollageArt::iosScrubBar(g, Gdiplus::RectF(dockRc.X + 84.0f, dockRc.Y + 60.0f, dockRc.Width - 104.0f, 10.0f),
                            musicProg, Gdiplus::Color(255, 28, 28, 34));

    std::wstring trackTitle = !doorOpened
        ? L"五月天 · MojoFamily 森林音乐小木屋"
        : (cur ? cur->title : L"选择一首曲目开始放松");
    std::wstring trackSub = !doorOpened
        ? L"点击上方小木屋大门或下方「推门进屋听歌」，进去听首五月天放松一下吧！"
        : (cur ? (cur->subtitle + (musicPlayer_.isPlaying() ? L"  ·  ♪ 正在播放" : L"  ·  已暂停")) : L"");

    auto tFont = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 15.5f, Gdiplus::FontStyleBold);
    auto sFont = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 12.5f, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush slateBr(Gdiplus::Color(255, 88, 92, 108));
    g.DrawString(trackTitle.c_str(), -1, tFont.get(),
                 Gdiplus::RectF(dockRc.X + 84.0f, dockRc.Y + 11.0f, dockRc.Width - 140.0f, 24.0f),
                 &noWrap, &inkBr);
    g.DrawString(trackSub.c_str(), -1, sFont.get(),
                 Gdiplus::RectF(dockRc.X + 84.0f, dockRc.Y + 36.0f, dockRc.Width - 140.0f, 20.0f),
                 &noWrap, &slateBr);

    float by = dockRc.Y + 78.0f;
    Gdiplus::RectF bDoor(dockRc.X + 20.0f, by, 154.0f, 32.0f);
    Gdiplus::RectF bPrev(dockRc.X + 184.0f, by, 54.0f, 32.0f);
    Gdiplus::RectF bPlay(dockRc.X + 244.0f, by, 118.0f, 32.0f);
    Gdiplus::RectF bNext(dockRc.X + 368.0f, by, 54.0f, 32.0f);
    Gdiplus::RectF bImp(dockRc.X + 432.0f, by, 126.0f, 32.0f);
    Gdiplus::RectF bList(dockRc.X + 566.0f, by, dockRc.Width - 586.0f, 32.0f);

    if (currentPage_ == AppPage::HomeStage) {
        hitZones_.push_back({ZONE_CABIN_DOOR_BTN,     bDoor});
        hitZones_.push_back({ZONE_MUSIC_PREV,         bPrev});
        hitZones_.push_back({ZONE_MUSIC_PLAY_PAUSE,   bPlay});
        hitZones_.push_back({ZONE_MUSIC_NEXT,         bNext});
        hitZones_.push_back({ZONE_MUSIC_IMPORT,       bImp});
        hitZones_.push_back({ZONE_HOME_OPEN_PLAYLIST, bList});
    }

    auto cabinBtnFont = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 13.0f, Gdiplus::FontStyleBold);

    CollageArt::iosCard(g, bDoor, 16.0f, doorOpened ? Gdiplus::Color(255, 22, 22, 28) : Dopamine::IosBlue(), 8.0f, 40);
    CollageArt::icon(g, CollageArt::Icon::Door,
                     Gdiplus::RectF(bDoor.X + 14.0f, bDoor.Y + 7.5f, 17.0f, 17.0f),
                     Gdiplus::Color(255, 255, 255, 255), 2.1f);
    g.DrawString(doorOpened ? L"掩上木门" : L"推门进屋听歌", -1, cabinBtnFont.get(),
                 Gdiplus::RectF(bDoor.X + 16.0f, bDoor.Y, bDoor.Width - 16.0f, bDoor.Height),
                 &centerFmt, &whiteBr);

    // 图2 极简黑色传输控件 ◀◀  ❚❚  ▶▶（无底色，悬停时浅灰底）
    Gdiplus::Color softPillCol(255, 242, 244, 248);
    if (hoveredZoneId_ == ZONE_MUSIC_PREV) CollageArt::iosCard(g, bPrev, 16.0f, softPillCol, 0.0f, 0);
    CollageArt::icon(g, CollageArt::Icon::Prev,
                     Gdiplus::RectF(bPrev.X + 16.5f, bPrev.Y + 5.5f, 21.0f, 21.0f), Dopamine::Ink(), 2.4f);

    if (hoveredZoneId_ == ZONE_MUSIC_PLAY_PAUSE) CollageArt::iosCard(g, bPlay, 16.0f, softPillCol, 0.0f, 0);
    CollageArt::icon(g, musicPlayer_.isPlaying() ? CollageArt::Icon::Pause : CollageArt::Icon::Play,
                     Gdiplus::RectF(bPlay.X + 20.0f, bPlay.Y + 6.0f, 20.0f, 20.0f),
                     Dopamine::Ink(), 2.6f);
    g.DrawString(musicPlayer_.isPlaying() ? L"暂停" : L"播放", -1, cabinBtnFont.get(),
                 Gdiplus::RectF(bPlay.X + 20.0f, bPlay.Y, bPlay.Width - 20.0f, bPlay.Height),
                 &centerFmt, &inkBr);

    if (hoveredZoneId_ == ZONE_MUSIC_NEXT) CollageArt::iosCard(g, bNext, 16.0f, softPillCol, 0.0f, 0);
    CollageArt::icon(g, CollageArt::Icon::Next,
                     Gdiplus::RectF(bNext.X + 16.5f, bNext.Y + 5.5f, 21.0f, 21.0f), Dopamine::Ink(), 2.4f);

    CollageArt::iosCard(g, bImp, 16.0f, Gdiplus::Color(255, 232, 244, 255), 0.0f, 0);
    Gdiplus::SolidBrush cobaltText(Dopamine::IosBlue());
    g.DrawString(L"＋ 导入MP3", -1, cabinBtnFont.get(), bImp, &centerFmt, &cobaltText);

    CollageArt::iosCard(g, bList, 16.0f, softPillCol, 0.0f, 0);
    g.DrawString(L"歌单管理 ›", -1, cabinBtnFont.get(), bList, &centerFmt, &inkBr);
}

void MainWindow::drawHomeSummaryDock(Gdiplus::Graphics& g, const Gdiplus::RectF& dockRc) {
    CollageArt::iosCard(g, dockRc, 22.0f, Gdiplus::Color(250, 255, 255, 255), 14.0f, 48);

    Gdiplus::SolidBrush inkBr(Dopamine::Ink());
    Gdiplus::SolidBrush slateBr(Gdiplus::Color(255, 86, 90, 108));
    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::StringFormat noWrap;
    noWrap.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    noWrap.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    // 图2 双色天蓝 iOS Note 小组件图标
    Gdiplus::RectF badgeRc(dockRc.X + 20.0f, dockRc.Y + 13.0f, 52.0f, 52.0f);
    CollageArt::iosTwoToneWidget(g, badgeRc, 12.0f, 15.0f, Dopamine::IosBlue(), Dopamine::IosSkyBody());
    CollageArt::icon(g, CollageArt::Icon::Clock,
                     Gdiplus::RectF(badgeRc.X + 14.0f, badgeRc.Y + 19.0f, 24.0f, 24.0f),
                     Dopamine::IosBlue(), 2.6f);

    int totalMins = manager_.getTotalFocusedMinutes();
    int todayMins = manager_.getTodayFocusedMinutes();
    int pomos     = manager_.getConfig().totalPomodoroCount;
    int pts       = manager_.getConfig().totalFocusPoints;

    std::wstring headline = L"累计专注总时长  " + formatFocusDurationLong(totalMins) +
                            L"   （今日已刷 " + std::to_wstring(todayMins) + L" 分钟）";
    std::wstring subline  = L"深潜室 " + std::to_wstring(manager_.getSceneFocusedMinutes(0)) + L"m  ·  "
                            L"图书馆 " + std::to_wstring(manager_.getSceneFocusedMinutes(1)) + L"m  ·  "
                            L"早咖舱 " + std::to_wstring(manager_.getSceneFocusedMinutes(2)) + L"m  ·  "
                            L"储物柜 " + std::to_wstring(manager_.getSceneFocusedMinutes(3)) + L"m  ·  "
                            L"共 " + std::to_wstring(pomos) + L" 番茄 / " + std::to_wstring(pts) + L" 分";

    auto hFont = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 17.5f, Gdiplus::FontStyleBold);
    auto sFont = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 12.5f, Gdiplus::FontStyleBold);
    g.DrawString(headline.c_str(), -1, hFont.get(),
                 Gdiplus::RectF(dockRc.X + 84.0f, dockRc.Y + 13.0f, dockRc.Width - 102.0f, 26.0f),
                 &noWrap, &inkBr);
    g.DrawString(subline.c_str(), -1, sFont.get(),
                 Gdiplus::RectF(dockRc.X + 84.0f, dockRc.Y + 42.0f, dockRc.Width - 102.0f, 20.0f),
                 &noWrap, &slateBr);

    float by = dockRc.Y + 75.0f;
    Gdiplus::RectF bGoStudy(dockRc.X + 20.0f, by, 212.0f, 34.0f);
    Gdiplus::RectF bDetail(dockRc.X + 244.0f, by, 232.0f, 34.0f);
    Gdiplus::RectF bExport(dockRc.X + 488.0f, by, dockRc.Width - 508.0f, 34.0f);

    if (currentPage_ == AppPage::HomeStage) {
        hitZones_.push_back({ZONE_SUMMARY_GO_STUDY,  bGoStudy});
        hitZones_.push_back({ZONE_HOME_OPEN_SUMMARY, bDetail});
        hitZones_.push_back({ZONE_SET_EXPORT_CSV,    bExport});
    }

    auto sumBtnFont = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 13.0f, Gdiplus::FontStyleBold);

    CollageArt::iosCard(g, bGoStudy, 17.0f, Dopamine::IosBlue(), 8.0f, 40);
    CollageArt::icon(g, CollageArt::Icon::Play,
                     Gdiplus::RectF(bGoStudy.X + 20.0f, bGoStudy.Y + 8.5f, 17.0f, 17.0f),
                     Gdiplus::Color(255, 255, 255, 255), 2.2f);
    g.DrawString(L"去自习室开始专注", -1, sumBtnFont.get(),
                 Gdiplus::RectF(bGoStudy.X + 18.0f, bGoStudy.Y, bGoStudy.Width - 18.0f, bGoStudy.Height),
                 &centerFmt, &whiteBr);

    CollageArt::iosCard(g, bDetail, 17.0f, Gdiplus::Color(255, 22, 22, 28), 8.0f, 40);
    CollageArt::icon(g, CollageArt::Icon::List,
                     Gdiplus::RectF(bDetail.X + 18.0f, bDetail.Y + 8.5f, 17.0f, 17.0f),
                     Gdiplus::Color(255, 255, 255, 255), 2.3f);
    g.DrawString(L"查看完整打卡明细  ›", -1, sumBtnFont.get(),
                 Gdiplus::RectF(bDetail.X + 18.0f, bDetail.Y, bDetail.Width - 18.0f, bDetail.Height),
                 &centerFmt, &whiteBr);

    CollageArt::iosCard(g, bExport, 17.0f, Gdiplus::Color(255, 242, 244, 248), 0.0f, 0);
    CollageArt::icon(g, CollageArt::Icon::Export,
                     Gdiplus::RectF(bExport.X + 16.0f, bExport.Y + 8.5f, 17.0f, 17.0f),
                     Dopamine::IosGreen(), 2.2f);
    g.DrawString(L"导出 Excel 周报", -1, sumBtnFont.get(),
                 Gdiplus::RectF(bExport.X + 16.0f, bExport.Y, bExport.Width - 16.0f, bExport.Height),
                 &centerFmt, &inkBr);
}

// ============================================================================
// 页面二：美式多巴胺拼贴控制中心 (SettingsHub) —— 极速缓存 + 与主页视觉完全统一
// ============================================================================
void MainWindow::drawInsEditorialSettings(Gdiplus::Graphics& g, int w, int h, float slideOffsetX) {
    rebuildSettingsBackdropCache(w, h);

    // 1. <0.3ms 极速直贴预烘焙的多巴胺舞台背景与白色模切大主卡
    if (settingsBackdropCache_) {
        Gdiplus::InterpolationMode oldMode = g.GetInterpolationMode();
        g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
        g.DrawImage(settingsBackdropCache_.get(), static_cast<int>(slideOffsetX), 0);
        g.SetInterpolationMode(oldMode);
    }

    float sheetW = static_cast<float>((std::min)(1040, w - 56));
    if (sheetW < 560.0f) sheetW = static_cast<float>(w - 28);
    float sx = (w - sheetW) * 0.5f + slideOffsetX;
    Gdiplus::RectF sheetRc(sx, 20.0f, sheetW, static_cast<float>((std::max)(320, h - 40)));

    Gdiplus::SolidBrush inkBr(Dopamine::Ink());
    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::Pen rule18(Dopamine::Ink(), 1.8f);

    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::Font impactBig(CollageArt::displayFamily(), 34.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    auto poster13 = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 13.0f, Gdiplus::FontStyleBold);
    auto poster12 = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 12.0f, Gdiplus::FontStyleBold);

    // ==================== Row 1：图2 iOS Core 顶栏 ====================
    Gdiplus::RectF backBtn(sheetRc.X + 18.0f, 33.0f, 158.0f, 38.0f);
    if (currentPage_ == AppPage::SettingsHub) hitZones_.push_back({ZONE_SET_BACK_HOME, backBtn});
    bool hovBack = (hoveredZoneId_ == ZONE_SET_BACK_HOME);
    CollageArt::iosCard(g, backBtn, 19.0f,
                        hovBack ? Gdiplus::Color(255, 242, 244, 248) : Gdiplus::Color(255, 255, 255, 255), 8.0f, 40);
    CollageArt::icon(g, CollageArt::Icon::ChevronLeft,
                     Gdiplus::RectF(backBtn.X + 14.0f, backBtn.Y + 10.0f, 18.0f, 18.0f), Dopamine::IosBlue(), 2.4f);
    Gdiplus::SolidBrush iosBlueBr(Dopamine::IosBlue());
    g.DrawString(L"返回自习室", -1, poster13.get(),
                 Gdiplus::RectF(backBtn.X + 24.0f, backBtn.Y, backBtn.Width - 28.0f, backBtn.Height),
                 &centerFmt, &iosBlueBr);

    // 图2 曜石黑 Cut | Copy | Paste 连体分段 Popover 标签栏
    const int tabZones[3] = {ZONE_SET_TAB_TASKS, ZONE_SET_TAB_PLAYLIST, ZONE_SET_TAB_HISTORY};
    const SettingsTab tabIds[3] = {SettingsTab::Tasks, SettingsTab::Playlist, SettingsTab::History};
    float tabW = 132.0f;
    Gdiplus::RectF tabBar(sheetRc.GetRight() - 20.0f - tabW * 3.0f, 34.0f, tabW * 3.0f, 36.0f);
    int actTab = 0, hovTab = -1;
    for (int i = 0; i < 3; ++i) {
        Gdiplus::RectF tRc(tabBar.X + i * tabW, tabBar.Y, tabW, tabBar.Height);
        if (currentPage_ == AppPage::SettingsHub) hitZones_.push_back({tabZones[i], tRc});
        if (settingsTab_ == tabIds[i]) actTab = i;
        if (hoveredZoneId_ == tabZones[i]) hovTab = i;
    }
    CollageArt::iosSegmentedBar(g, tabBar, {L"01 冲刺任务", L"02 木屋歌单", L"03 专注汇总"},
                                actTab, hovTab, true, 13.0f, true);

    // ==================== Row 2：四格图2 iOS Core 小组件 (y = 98 .. 192) ====================
    float cardY = 98.0f;
    float cardH = 94.0f;
    float cardGap = 12.0f;
    float innerLeft = sheetRc.X + 24.0f;
    float innerW    = sheetRc.Width - 48.0f;
    float cW = (innerW - cardGap * 3.0f) / 4.0f;
    Gdiplus::SolidBrush slateBr(Gdiplus::Color(255, 92, 96, 112));
    Gdiplus::StringFormat rightFmt;
    rightFmt.SetAlignment(Gdiplus::StringAlignmentFar);
    rightFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::StringFormat leftMid;
    leftMid.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    leftMid.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    leftMid.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

    // 卡片 1：图2 左上双色天蓝 Note 小组件 —— 考研倒计时
    Gdiplus::RectF cell1(innerLeft, cardY, cW, cardH);
    CollageArt::iosTwoToneWidget(g, cell1, 16.0f, 28.0f, Dopamine::IosBlue(), Dopamine::IosSkyBody());
    if (currentPage_ == AppPage::SettingsHub) hitZones_.push_back({ZONE_SET_EXAM_DATE, cell1});
    g.DrawString(L"DAYS TO EXAM · 修改", -1, poster12.get(),
                 Gdiplus::RectF(cell1.X + 14.0f, cell1.Y, cell1.Width - 20.0f, 28.0f), &leftMid, &whiteBr);
    std::wstring dNum = std::to_wstring(manager_.getDaysUntilExam());
    if (dNum.size() == 1) dNum = L"0" + dNum;
    dNum = L"D-" + dNum;
    Gdiplus::Font dayFont(CollageArt::displayFamily(), 30.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush deepBlue(Gdiplus::Color(255, 10, 60, 130));
    g.DrawString(dNum.c_str(), -1, &dayFont, Gdiplus::PointF(cell1.X + 10.0f, cell1.Y + 36.0f), &deepBlue);
    g.DrawString(manager_.getConfig().examDate.c_str(), -1, poster12.get(),
                 Gdiplus::RectF(cell1.X + 10.0f, cell1.Y + 28.0f, cell1.Width - 20.0f, cardH - 28.0f),
                 &rightFmt, &deepBlue);

    // 卡片 2：纯白 iosCard + 白色连体分段条 —— 当前自习室独立专注时长
    Gdiplus::RectF cell2(innerLeft + (cW + cardGap), cardY, cW, cardH);
    CollageArt::iosCard(g, cell2, 16.0f, Gdiplus::Color(255, 255, 255, 255), 10.0f, 38);
    std::wstring sceneTimerHdr = manager_.getActiveStudyScene().getSceneName() + L" · 独立时长";
    g.DrawString(sceneTimerHdr.c_str(), -1, poster13.get(),
                 Gdiplus::RectF(cell2.X + 14.0f, cell2.Y + 6.0f, cell2.Width - 20.0f, 28.0f), &leftMid, &inkBr);

    int curDur = manager_.getTimer().getFocusDurationMinutes();
    const int durZones[4] = {ZONE_SET_DUR_25, ZONE_SET_DUR_50, ZONE_SET_DUR_90, ZONE_SET_DUR_CUSTOM};
    const int durMins[4]  = {25, 50, 90, -1};
    Gdiplus::RectF durBar(cell2.X + 12.0f, cell2.Y + 42.0f, cell2.Width - 24.0f, 34.0f);
    float dSeg = durBar.Width / 4.0f;
    int actDur = 3, hovDur = -1;
    for (int i = 0; i < 4; ++i) {
        Gdiplus::RectF bRc(durBar.X + i * dSeg, durBar.Y, dSeg, durBar.Height);
        if (currentPage_ == AppPage::SettingsHub) hitZones_.push_back({durZones[i], bRc});
        if (durMins[i] == curDur) actDur = i;
        if (hoveredZoneId_ == durZones[i]) hovDur = i;
    }
    std::wstring customLbl = (actDur == 3) ? (std::to_wstring(curDur) + L"m") : std::wstring(L"自定");
    CollageArt::iosSegmentedBar(g, durBar, {L"25m", L"50m", L"90m", customLbl}, actDur, hovDur, false, 12.5f, true);

    // 卡片 3：图2 Focus Mode 体育场胶囊 —— 雨声白噪音
    Gdiplus::RectF cell3(innerLeft + (cW + cardGap) * 2.0f, cardY, cW, cardH);
    bool rainOn = audio_.isRainNoisePlaying();
    if (currentPage_ == AppPage::SettingsHub) hitZones_.push_back({ZONE_SET_RAIN_SWITCH, cell3});
    CollageArt::iosCard(g, cell3, cardH * 0.5f,
                        rainOn ? Dopamine::IosBlue() : Gdiplus::Color(255, 166, 170, 178), 10.0f, 38);
    CollageArt::icon(g, rainOn ? CollageArt::Icon::Speaker : CollageArt::Icon::SpeakerMute,
                     Gdiplus::RectF(cell3.X + 26.0f, cell3.Y + cardH * 0.5f - 13.0f, 26.0f, 26.0f),
                     Gdiplus::Color(255, 255, 255, 255), 2.4f);
    auto rainTitleF = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 15.0f, Gdiplus::FontStyleBold);
    Gdiplus::StringFormat cNoWrap;
    cNoWrap.SetAlignment(Gdiplus::StringAlignmentCenter);
    cNoWrap.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    cNoWrap.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    g.DrawString(L"窗外雨声白噪音", -1, rainTitleF.get(),
                 Gdiplus::RectF(cell3.X + 52.0f, cell3.Y + 22.0f, cell3.Width - 64.0f, 26.0f), &cNoWrap, &whiteBr);
    Gdiplus::SolidBrush whiteSoft(Gdiplus::Color(225, 255, 255, 255));
    g.DrawString(rainOn ? L"播放中 · 点击静音" : L"点击开启", -1, poster12.get(),
                 Gdiplus::RectF(cell3.X + 52.0f, cell3.Y + 48.0f, cell3.Width - 64.0f, 22.0f), &cNoWrap, &whiteSoft);

    // 卡片 4：图2「MESSAGES · now」通知卡 —— 累计专注 + CSV 导出
    Gdiplus::RectF cell4(innerLeft + (cW + cardGap) * 3.0f, cardY, innerW - (cW + cardGap) * 3.0f, cardH);
    if (currentPage_ == AppPage::SettingsHub) hitZones_.push_back({ZONE_SET_EXPORT_CSV, cell4});
    CollageArt::iosCard(g, cell4, 16.0f, Gdiplus::Color(255, 255, 255, 255), 10.0f, 38);
    {
        Gdiplus::GraphicsState st = g.Save();
        Gdiplus::GraphicsPath clip;
        CollageArt::addRoundRect(clip, cell4, 16.0f);
        g.SetClip(&clip, Gdiplus::CombineModeIntersect);
        Gdiplus::SolidBrush trayBr(hoveredZoneId_ == ZONE_SET_EXPORT_CSV ? Gdiplus::Color(255, 232, 244, 255)
                                                                         : Gdiplus::Color(255, 242, 244, 248));
        g.FillRectangle(&trayBr, Gdiplus::RectF(cell4.X, cell4.Y + 38.0f, cell4.Width, cardH - 38.0f));
        g.Restore(st);
    }
    Gdiplus::RectF msgIcon(cell4.X + 12.0f, cell4.Y + 9.0f, 22.0f, 22.0f);
    Gdiplus::SolidBrush greenBr(Dopamine::IosGreen());
    CollageArt::fillRound(g, greenBr, msgIcon, 6.0f);
    CollageArt::icon(g, CollageArt::Icon::Clock,
                     Gdiplus::RectF(msgIcon.X + 4.0f, msgIcon.Y + 4.0f, 14.0f, 14.0f),
                     Gdiplus::Color(255, 255, 255, 255), 2.0f);
    g.DrawString(L"FOCUS ARCHIVE", -1, poster12.get(),
                 Gdiplus::RectF(msgIcon.GetRight() + 8.0f, cell4.Y + 6.0f, cell4.Width - 110.0f, 28.0f), &leftMid, &inkBr);
    g.DrawString(L"CSV ↗", -1, poster12.get(),
                 Gdiplus::RectF(cell4.X, cell4.Y + 6.0f, cell4.Width - 14.0f, 28.0f), &rightFmt, &slateBr);
    std::wstring todayHdr = L"总计 " + formatFocusDurationCompact(manager_.getTotalFocusedMinutes()) +
                            L" · 今日 " + std::to_wstring(manager_.getTodayFocusedMinutes()) + L"m";
    g.DrawString(todayHdr.c_str(), -1, poster13.get(),
                 Gdiplus::RectF(cell4.X + 14.0f, cell4.Y + 42.0f, cell4.Width - 24.0f, 24.0f), &leftMid, &inkBr);
    g.DrawString(L"点击导出 Excel 专注周报", -1, poster12.get(),
                 Gdiplus::RectF(cell4.X + 14.0f, cell4.Y + 64.0f, cell4.Width - 24.0f, 22.0f), &leftMid, &iosBlueBr);

    if (settingsTab_ == SettingsTab::History) {
        // ==================== 专注汇总页专属：总时长大看板 + 各科目汇总条 ====================
        drawFocusSummarySection(g, innerLeft, 205.0f, innerW);

        float listTop = 410.0f;
        float listH   = static_cast<float>((std::max)(120, h - 412 - 36)) + 4.0f;
        Gdiplus::RectF listFrame(innerLeft - 1.0f, listTop, innerW + 2.0f, listH);
        CollageArt::iosCard(g, listFrame, 14.0f, Gdiplus::Color(255, 255, 255, 255), 8.0f, 30);
        return;
    }

    // ==================== Row 3：图2 白色连体分段 Popover 科目筛选条 (y = 204 .. 238) ====================
    const int tagZones[5] = {ZONE_TAG_ALL, ZONE_TAG_MATH, ZONE_TAG_ENG, ZONE_TAG_POL, ZONE_TAG_PRO};
    const wchar_t* tagVals[5] = {L"", L"#考研数学", L"#考研英语", L"#考研政治", L"#专业课"};
    Gdiplus::RectF tagBar(innerLeft, 204.0f, 590.0f, 34.0f);
    float tagSeg = tagBar.Width / 5.0f;
    int actTag = -1, hovTag = -1;
    for (int i = 0; i < 5; ++i) {
        Gdiplus::RectF tRc(tagBar.X + i * tagSeg, tagBar.Y, tagSeg, tagBar.Height);
        if (currentPage_ == AppPage::SettingsHub) hitZones_.push_back({tagZones[i], tRc});
        if (settingsTab_ == SettingsTab::Tasks && activeTagFilter_ == tagVals[i]) actTag = i;
        if (hoveredZoneId_ == tagZones[i]) hovTag = i;
    }
    CollageArt::iosSegmentedBar(g, tagBar, {L"ALL 全部", L"MATH 数学", L"ENG 英语", L"POL 政治", L"PRO 专业课"},
                                actTag, hovTag, false, 12.5f, true);

    std::wstring rightTip = (settingsTab_ == SettingsTab::Playlist)
        ? L"单击曲目立即播放 · 支持导入本地 MP3"
        : (L"新增归属: " + selectedQuickTag_ + L" · 单击行绑定番茄钟");
    g.DrawString(rightTip.c_str(), -1, poster12.get(),
                 Gdiplus::RectF(innerLeft + 604.0f, 204.0f, innerW - 604.0f, 34.0f),
                 &rightFmt, &slateBr);

    // ==================== Row 4：图2 搜索栏胶囊 (🔍 |) 输入框 ====================
    Gdiplus::RectF writeBox(innerLeft, 248.0f, innerW, 44.0f);
    CollageArt::softShadow(g, writeBox, 22.0f, 6.0f, 24);
    Gdiplus::SolidBrush pureWhite(Gdiplus::Color(255, 255, 255, 255));
    CollageArt::fillRound(g, pureWhite, writeBox, 22.0f);
    Gdiplus::Pen searchRim(Gdiplus::Color(95, 20, 20, 28), 1.2f);
    CollageArt::strokeRound(g, searchRim, writeBox, 22.0f);
    // 放大镜图标（圆 + 把手）+ 光标竖线
    Gdiplus::Pen glassPen(Dopamine::Ink(), 2.0f);
    glassPen.SetStartCap(Gdiplus::LineCapRound);
    glassPen.SetEndCap(Gdiplus::LineCapRound);
    g.DrawEllipse(&glassPen, writeBox.X + 15.0f, writeBox.Y + 12.0f, 15.0f, 15.0f);
    g.DrawLine(&glassPen, writeBox.X + 27.5f, writeBox.Y + 25.0f, writeBox.X + 32.0f, writeBox.Y + 30.0f);
    g.DrawLine(&glassPen, writeBox.X + 40.0f, writeBox.Y + 11.0f, writeBox.X + 40.0f, writeBox.Y + 33.0f);

    float listTop = 350.0f;
    float listH   = static_cast<float>((std::max)(140, h - 352 - 36)) + 4.0f;
    Gdiplus::RectF listFrame(innerLeft - 1.0f, listTop, innerW + 2.0f, listH);
    CollageArt::iosCard(g, listFrame, 14.0f, Gdiplus::Color(255, 255, 255, 255), 8.0f, 30);
}

// ==================== 专注时间总览汇总卡片 (03 专注汇总页) ====================
void MainWindow::drawFocusSummarySection(Gdiplus::Graphics& g, float left, float top, float width) {
    Gdiplus::RectF panelRc(left, top, width, 194.0f);
    drawDopamineStickerCard(g, panelRc, Gdiplus::Color(255, 255, 255, 255), 14.0f, 3.0f);

    int totalMins  = manager_.getTotalFocusedMinutes();
    int todayMins  = manager_.getTodayFocusedMinutes();
    int totalPomos = manager_.getConfig().totalPomodoroCount;
    int totalPts   = manager_.getConfig().totalFocusPoints;
    int activeDays = manager_.getActiveStudyDaysCount();

    Gdiplus::SolidBrush inkBr(Dopamine::Ink());
    Gdiplus::SolidBrush slateBr(Gdiplus::Color(255, 92, 96, 112));
    auto lblFont = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 12.5f, Gdiplus::FontStyleBold);
    auto valFont = CollageArt::createCjkFont(CollageArt::FontRole::Heavy, 23.0f, Gdiplus::FontStyleBold);
    auto subFont = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 11.5f, Gdiplus::FontStyleBold);

    struct KpiBox {
        const wchar_t* title;
        std::wstring value;
        std::wstring sub;
        Gdiplus::Color accent;
    };
    KpiBox kpis[4] = {
        {L"累计专注总时长", formatFocusDurationLong(totalMins),
         L"共 " + std::to_wstring(totalMins) + L" 分钟 · 总计打卡", Dopamine::IosBlue()},
        {L"今日专注时长", std::to_wstring(todayMins) + L" 分钟",
         L"今日已完成专注时间累计", Dopamine::Orange()},
        {L"累计番茄与坚持天数", std::to_wstring(totalPomos) + L" 番茄",
         L"跨 " + std::to_wstring(activeDays) + L" 天连续专注记录", Dopamine::IosGreen()},
        {L"专注能量总积分", std::to_wstring(totalPts) + L" 分",
         L"含自习场景多态加成积分", Dopamine::Tomato()}
    };

    float kGap = 10.0f;
    float kW   = (width - 28.0f - kGap * 3.0f) / 4.0f;
    float kY   = top + 12.0f;
    float kH   = 78.0f;
    for (int i = 0; i < 4; ++i) {
        Gdiplus::RectF kr(left + 14.0f + i * (kW + kGap), kY, kW, kH);
        Gdiplus::SolidBrush kBg(CollageArt::withAlpha(kpis[i].accent, 22));
        CollageArt::fillRound(g, kBg, kr, 14.0f);
        Gdiplus::Pen kPen(CollageArt::withAlpha(kpis[i].accent, 60), 1.0f);
        CollageArt::strokeRound(g, kPen, kr, 14.0f);

        Gdiplus::SolidBrush acBr(kpis[i].accent);
        g.DrawString(kpis[i].title, -1, lblFont.get(), Gdiplus::PointF(kr.X + 12.0f, kr.Y + 7.0f), &acBr);
        g.DrawString(kpis[i].value.c_str(), -1, valFont.get(), Gdiplus::PointF(kr.X + 12.0f, kr.Y + 25.0f), &inkBr);
        g.DrawString(kpis[i].sub.c_str(), -1, subFont.get(), Gdiplus::PointF(kr.X + 12.0f, kr.Y + 55.0f), &slateBr);
    }

    // 下半部分：各科目专注时间分布汇总进度条 (2x2 网格)
    float secY = top + 98.0f;
    g.DrawString(L"各科目累计专注时长分布", -1, lblFont.get(),
                 Gdiplus::PointF(left + 16.0f, secY), &inkBr);
    Gdiplus::StringFormat rightFmt;
    rightFmt.SetAlignment(Gdiplus::StringAlignmentFar);
    g.DrawString(L"下方为全部专注打卡明细流水（按时间倒序）", -1, subFont.get(),
                 Gdiplus::RectF(left + 200.0f, secY, width - 216.0f, 18.0f), &rightFmt, &slateBr);

    auto stats = manager_.getSubjectFocusBreakdown();
    int denom = (std::max)(1, totalMins);
    float colGap = 22.0f;
    float colW   = (width - 32.0f - colGap) / 2.0f;
    int showCount = (std::min)(4, static_cast<int>(stats.size()));
    for (int i = 0; i < showCount; ++i) {
        int col = i % 2;
        int row = i / 2;
        float bx = left + 16.0f + col * (colW + colGap);
        float by = secY + 25.0f + row * 33.0f;

        Gdiplus::Color barCol = Dopamine::Cobalt();
        if (stats[static_cast<size_t>(i)].subject.find(L"英语") != std::wstring::npos) barCol = Dopamine::Pink();
        else if (stats[static_cast<size_t>(i)].subject.find(L"政治") != std::wstring::npos) barCol = Dopamine::Tomato();
        else if (stats[static_cast<size_t>(i)].subject.find(L"专业") != std::wstring::npos) barCol = Dopamine::Kelly();

        int mins = stats[static_cast<size_t>(i)].minutes;
        int pct  = (mins * 100) / denom;
        std::wstring sRight = formatFocusDurationLong(mins) + L" (" + std::to_wstring(pct) + L"%)";

        g.DrawString(stats[static_cast<size_t>(i)].subject.c_str(), -1, lblFont.get(),
                     Gdiplus::PointF(bx, by), &inkBr);
        g.DrawString(sRight.c_str(), -1, subFont.get(),
                     Gdiplus::RectF(bx, by, colW, 18.0f), &rightFmt, &slateBr);

        Gdiplus::RectF tr(bx, by + 19.0f, colW, 8.0f);
        Gdiplus::SolidBrush trBg(Dopamine::Hairline());
        CollageArt::fillRound(g, trBg, tr, 4.0f);
        if (mins > 0) {
            float fw = (std::max)(8.0f, tr.Width * (static_cast<float>(mins) / static_cast<float>(denom)));
            Gdiplus::SolidBrush fillBr(barCol);
            CollageArt::fillRound(g, fillBr, Gdiplus::RectF(tr.X, tr.Y, fw, 8.0f), 4.0f);
        }
    }
}

// ==================== 原生按钮自绘：美式多巴胺圆角贴纸按钮 ====================
void MainWindow::drawOwnerDrawButton(const DRAWITEMSTRUCT* dis) {
    if (!dis) return;
    int w = dis->rcItem.right - dis->rcItem.left;
    int h = dis->rcItem.bottom - dis->rcItem.top;
    if (w <= 0 || h <= 0) return;

    HDC memDC = CreateCompatibleDC(dis->hDC);
    HBITMAP bmp = CreateCompatibleBitmap(dis->hDC, w, h);
    HBITMAP old = static_cast<HBITMAP>(SelectObject(memDC, bmp));

    {
        Gdiplus::Graphics g(memDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        Gdiplus::SolidBrush sheetWhite(Gdiplus::Color(255, 255, 255, 255));
        g.FillRectangle(&sheetWhite, -1, -1, w + 2, h + 2);

        bool pressed = (dis->itemState & ODS_SELECTED) != 0;
        Gdiplus::Color fillCol(255, 255, 255, 255);
        Gdiplus::Color txtCol = Dopamine::Ink();

        if (dis->CtlID == IDC_BTN_ADD_TASK) {
            fillCol = pressed ? CollageArt::darker(Dopamine::IosBlue(), 0.85f) : Dopamine::IosBlue();
            txtCol  = Gdiplus::Color(255, 255, 255, 255);
        } else if (dis->CtlID == IDC_BTN_DONE_TASK) {
            fillCol = pressed ? CollageArt::darker(Dopamine::IosGreen(), 0.85f) : Dopamine::IosGreen();
            txtCol  = Gdiplus::Color(255, 255, 255, 255);
        } else if (dis->CtlID == IDC_BTN_DEL_TASK) {
            fillCol = pressed ? Gdiplus::Color(255, 255, 228, 232) : Gdiplus::Color(255, 242, 243, 247);
            txtCol  = Dopamine::Tomato();
        } else if (dis->CtlID == IDC_BTN_EXTRA_ACTION) {
            fillCol = pressed ? Gdiplus::Color(255, 214, 236, 255) : Gdiplus::Color(255, 232, 244, 255);
            txtCol  = Dopamine::IosBlue();
        }

        Gdiplus::RectF boxRc(2.0f, 2.0f, static_cast<float>(w - 4), static_cast<float>(h - 4));
        wchar_t label[64] = {0};
        GetWindowTextW(dis->hwndItem, label, 63);
        drawDopamineStickerBtn(g, boxRc, label, fillCol, txtCol, 13.5f, -1.0f, 0.0f);
        if (dis->CtlID == IDC_BTN_DONE_TASK) {
            CollageArt::icon(g, CollageArt::Icon::Check,
                             Gdiplus::RectF(boxRc.X + boxRc.Width * 0.5f - 52.0f, boxRc.Y + (boxRc.Height - 17.0f) * 0.5f, 17.0f, 17.0f),
                             txtCol, 2.5f);
        }
    }

    BitBlt(dis->hDC, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, old);
    DeleteObject(bmp);
    DeleteDC(memDC);
}

// ==================== 原生 LISTBOX 自绘：明亮多巴胺贴纸卡片行 ====================
void MainWindow::drawOwnerDrawListBoxRow(const DRAWITEMSTRUCT* dis) {
    if (!dis) return;
    int w = dis->rcItem.right - dis->rcItem.left;
    int h = dis->rcItem.bottom - dis->rcItem.top;
    if (w <= 0 || h <= 0) return;

    HDC memDC = CreateCompatibleDC(dis->hDC);
    HBITMAP bmp = CreateCompatibleBitmap(dis->hDC, w, h);
    HBITMAP old = static_cast<HBITMAP>(SelectObject(memDC, bmp));

    {
        Gdiplus::Graphics g(memDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        bool selected = (dis->itemState & ODS_SELECTED) != 0;
        Gdiplus::SolidBrush rowBg(selected ? Gdiplus::Color(255, 232, 244, 255)
                                           : Gdiplus::Color(255, 255, 255, 255));
        g.FillRectangle(&rowBg, 0, 0, w, h);

        Gdiplus::Pen sepLine(Gdiplus::Color(255, 239, 239, 244), 1.0f);
        g.DrawLine(&sepLine, 52, h - 1, w - 12, h - 1);

        int idx = static_cast<int>(dis->itemID);
        if (idx >= 0 && idx < static_cast<int>(listRows_.size())) {
            const ListRowData& row = listRows_[static_cast<size_t>(idx)];

            // 1. 左侧多巴胺圆角序号角标（放大加粗）
            wchar_t numBuf[16];
            swprintf(numBuf, 16, L"%02d", idx + 1);
            Gdiplus::Font numFont(CollageArt::displayFamily(), 14.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
            Gdiplus::SolidBrush grayBr(Gdiplus::Color(255, 98, 102, 116));
            Gdiplus::SolidBrush inkBr(Dopamine::Ink());
            Gdiplus::StringFormat centerFmt;
            centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
            centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            g.DrawString(numBuf, -1, &numFont, Gdiplus::RectF(8.0f, 0.0f, 38.0f, static_cast<float>(h)),
                         &centerFmt, selected ? &inkBr : &grayBr);

            // 2. 图2 iOS 提醒事项圆形勾选圈
            Gdiplus::RectF chkRc(52.0f, static_cast<float>(h / 2 - 11), 22.0f, 22.0f);
            Gdiplus::Color accent = (settingsTab_ == SettingsTab::Playlist) ? Dopamine::IosBlue() : Dopamine::IosGreen();
            if (row.checkedOrActive) {
                Gdiplus::SolidBrush stampFill(accent);
                g.FillEllipse(&stampFill, chkRc);
                CollageArt::icon(g, CollageArt::Icon::Check,
                                 Gdiplus::RectF(chkRc.X + 4.0f, chkRc.Y + 4.0f, 14.0f, 14.0f),
                                 Gdiplus::Color(255, 255, 255, 255), 2.2f);
            } else {
                Gdiplus::Pen ringPen(row.isCurrentBound ? Dopamine::IosBlue() : Gdiplus::Color(255, 199, 199, 204),
                                     row.isCurrentBound ? 2.2f : 1.6f);
                g.DrawEllipse(&ringPen, chkRc);
                if (row.isCurrentBound) {
                    Gdiplus::SolidBrush dot(Dopamine::IosBlue());
                    g.FillEllipse(&dot, chkRc.X + 6.0f, chkRc.Y + 6.0f, 10.0f, 10.0f);
                }
            }

            // 3. iOS 柔和粉彩胶囊科目/曲目标签
            Gdiplus::Color tapeCol = Dopamine::IosBlue();
            if (row.badgeTag.find(L"英语") != std::wstring::npos) tapeCol = Dopamine::Pink();
            else if (row.badgeTag.find(L"政治") != std::wstring::npos) tapeCol = Dopamine::Tomato();
            else if (row.badgeTag.find(L"专业") != std::wstring::npos) tapeCol = Dopamine::IosGreen();
            else if (settingsTab_ == SettingsTab::Playlist) tapeCol = Dopamine::Purple();

            Gdiplus::RectF tagRc(84.0f, static_cast<float>(h / 2 - 12), 114.0f, 24.0f);
            Gdiplus::SolidBrush tagBg(CollageArt::withAlpha(tapeCol, 30));
            CollageArt::fillRound(g, tagBg, tagRc, 12.0f);

            auto tagFont = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 12.0f, Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush tagFg(tapeCol);
            g.DrawString(row.badgeTag.c_str(), -1, tagFont.get(), tagRc, &centerFmt, &tagFg);

            // 4. 任务或歌曲主标题（苹果大号加粗字体）
            int titleStyle = (settingsTab_ == SettingsTab::Tasks && row.checkedOrActive)
                ? (Gdiplus::FontStyleBold | Gdiplus::FontStyleStrikeout)
                : Gdiplus::FontStyleBold;
            auto mainFont = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 14.5f, titleStyle);
            Gdiplus::StringFormat leftNoWrap;
            leftNoWrap.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            leftNoWrap.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            leftNoWrap.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            g.DrawString(row.mainText.c_str(), -1, mainFont.get(),
                         Gdiplus::RectF(210.0f, 0.0f, static_cast<float>((std::max)(120, w - 445)), static_cast<float>(h)),
                         &leftNoWrap, (settingsTab_ == SettingsTab::Tasks && row.checkedOrActive) ? &grayBr : &inkBr);

            // 5. 右侧多态进度摘要（苹果加粗清晰展示）
            auto metaFont = CollageArt::createCjkFont(CollageArt::FontRole::Poster, 12.5f, Gdiplus::FontStyleBold);
            Gdiplus::StringFormat rightFmt;
            rightFmt.SetAlignment(Gdiplus::StringAlignmentFar);
            rightFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            rightFmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            g.DrawString(row.rightMeta.c_str(), -1, metaFont.get(),
                         Gdiplus::RectF(static_cast<float>(w - 230), 0.0f, 212.0f, static_cast<float>(h)),
                         &rightFmt, &grayBr);
        }
    }

    BitBlt(dis->hDC, dis->rcItem.left, dis->rcItem.top, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, old);
    DeleteObject(bmp);
    DeleteDC(memDC);
}

void MainWindow::onMouseMove(int x, int y) {
    if (bufW_ > 100 && bufH_ > 100) {
        float nx = (static_cast<float>(x) - bufW_ * 0.5f) / (bufW_ * 0.45f);
        float ny = (static_cast<float>(y) - bufH_ * 0.45f) / (bufH_ * 0.40f);
        mouseNormX_ = (std::max)(-1.0f, (std::min)(1.0f, nx));
        mouseNormY_ = (std::max)(-1.0f, (std::min)(1.0f, ny));
    }
    Gdiplus::PointF pt(static_cast<float>(x), static_cast<float>(y));
    int found = -1;
    for (const auto& z : hitZones_) {
        if (z.rect.Contains(pt)) {
            found = z.id;
            break;
        }
    }
    SetCursor(LoadCursor(nullptr, found != -1 ? IDC_HAND : IDC_ARROW));
    if (found != hoveredZoneId_) {
        hoveredZoneId_ = found;
        InvalidateRect(hwnd_, nullptr, FALSE);
    }
}

void MainWindow::onLButtonDown(int x, int y) {
    SetFocus(hwnd_);
    Gdiplus::PointF pt(static_cast<float>(x), static_cast<float>(y));
    int hit = -1;
    for (const auto& z : hitZones_) {
        if (z.rect.Contains(pt)) {
            hit = z.id;
            break;
        }
    }
    if (hit == -1) return;

    if (hit >= ZONE_SCENE_LOGO_BASE && hit < ZONE_SCENE_LOGO_BASE + 10) {
        autoCarouselDemo_ = false;
        glideToScene(hit - ZONE_SCENE_LOGO_BASE, 0);
        return;
    }

    switch (hit) {
        case ZONE_HOME_OPEN_SETTINGS:
        case ZONE_STAGE_TASK_JUMP:
            navigateToPage(AppPage::SettingsHub, SettingsTab::Tasks);
            return;
        case ZONE_HOME_OPEN_PLAYLIST:
            navigateToPage(AppPage::SettingsHub, SettingsTab::Playlist);
            return;
        case ZONE_HOME_OPEN_SUMMARY:
            navigateToPage(AppPage::SettingsHub, SettingsTab::History);
            return;
        case ZONE_SUMMARY_GO_STUDY:
            autoCarouselDemo_ = false;
            glideToScene(manager_.getLastStudySceneIndex(), 0);
            return;
        case ZONE_SET_BACK_HOME:
            navigateToPage(AppPage::HomeStage);
            return;

        case ZONE_SET_TAB_TASKS:
            switchSettingsTab(SettingsTab::Tasks);
            return;
        case ZONE_SET_TAB_PLAYLIST:
            switchSettingsTab(SettingsTab::Playlist);
            return;
        case ZONE_SET_TAB_HISTORY:
            switchSettingsTab(SettingsTab::History);
            return;

        case ZONE_STAGE_PREV:
            autoCarouselDemo_ = false;
            glideToScene(manager_.getActiveSceneIndex() - 1, -1);
            return;
        case ZONE_STAGE_NEXT:
            autoCarouselDemo_ = false;
            glideToScene(manager_.getActiveSceneIndex() + 1, 1);
            return;
        case ZONE_STAGE_HERO_CENTER:
            if (manager_.getActiveScene().isMusicRelaxScene()) {
                modelClickPulse_ = 0.7f;
                toggleCabinDoor();
            } else {
                modelClickPulse_ = 1.0f;
                startAnimTimer();
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
            return;
        case ZONE_CABIN_DOOR_BTN:
            toggleCabinDoor();
            return;
        case ZONE_STAGE_START_PAUSE:
            autoCarouselDemo_ = false;
            manager_.getTimer().toggleStartPause();
            break;
        case ZONE_STAGE_FINISH_NOW:
            actionCompleteCurrentPomodoro();
            break;
        case ZONE_STAGE_RESET:
            manager_.getTimer().resetCurrentPhase();
            break;
        case ZONE_STAGE_AUTOGLIDE:
            autoCarouselDemo_ = !autoCarouselDemo_;
            autoSlideCooldown_ = 1.6f;
            if (autoCarouselDemo_) startAnimTimer();
            break;

        case ZONE_STAGE_QUICK_25:
        case ZONE_SET_DUR_25:
            manager_.applyCustomFocusMinutes(25);
            break;
        case ZONE_STAGE_QUICK_50:
        case ZONE_SET_DUR_50:
            manager_.applyCustomFocusMinutes(50);
            break;
        case ZONE_STAGE_QUICK_90:
        case ZONE_SET_DUR_90:
            manager_.applyCustomFocusMinutes(90);
            break;
        case ZONE_SET_DUR_CUSTOM:
            actionCustomDuration();
            break;

        case ZONE_HOME_EXAM_PILL:
        case ZONE_SET_EXAM_DATE:
            actionCustomExamDate();
            break;

        case ZONE_HOME_RAIN_TOGGLE:
        case ZONE_SET_RAIN_SWITCH:
            if (!audio_.isRainNoisePlaying()) {
                musicPlayer_.pause();
                audio_.setRainNoiseEnabled(true);
            } else {
                audio_.setRainNoiseEnabled(false);
            }
            refreshListBox();
            break;

        case ZONE_SET_EXPORT_CSV:
            actionExportCsv();
            break;

        case ZONE_MUSIC_PREV:
            if (cabinDoorTarget_ < 0.5f) { cabinDoorTarget_ = 1.0f; startAnimTimer(); }
            audio_.setRainNoiseEnabled(false);
            musicPlayer_.prevTrack();
            if (musicPlayer_.isPlaying()) startAnimTimer();
            refreshListBox();
            break;
        case ZONE_MUSIC_PLAY_PAUSE:
            if (cabinDoorTarget_ < 0.5f) { cabinDoorTarget_ = 1.0f; startAnimTimer(); }
            audio_.setRainNoiseEnabled(false);
            musicPlayer_.togglePlayPause();
            if (musicPlayer_.isPlaying()) startAnimTimer();
            refreshListBox();
            break;
        case ZONE_MUSIC_NEXT:
            if (cabinDoorTarget_ < 0.5f) { cabinDoorTarget_ = 1.0f; startAnimTimer(); }
            audio_.setRainNoiseEnabled(false);
            musicPlayer_.nextTrack();
            if (musicPlayer_.isPlaying()) startAnimTimer();
            refreshListBox();
            break;
        case ZONE_MUSIC_IMPORT:
            actionImportLocalMusic();
            break;

        case ZONE_TAG_ALL:
            activeTagFilter_ = L"";
            settingsTab_ = SettingsTab::Tasks;
            refreshListBox();
            break;
        case ZONE_TAG_MATH:
            activeTagFilter_  = L"#考研数学";
            selectedQuickTag_ = L"#考研数学";
            settingsTab_ = SettingsTab::Tasks;
            refreshListBox();
            break;
        case ZONE_TAG_ENG:
            activeTagFilter_  = L"#考研英语";
            selectedQuickTag_ = L"#考研英语";
            settingsTab_ = SettingsTab::Tasks;
            refreshListBox();
            break;
        case ZONE_TAG_POL:
            activeTagFilter_  = L"#考研政治";
            selectedQuickTag_ = L"#考研政治";
            settingsTab_ = SettingsTab::Tasks;
            refreshListBox();
            break;
        case ZONE_TAG_PRO:
            activeTagFilter_  = L"#专业课";
            selectedQuickTag_ = L"#专业课";
            settingsTab_ = SettingsTab::Tasks;
            refreshListBox();
            break;
    }

    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::actionQuickAddTask() {
    int len = GetWindowTextLengthW(edtQuickTask_);
    std::wstring text;
    if (len > 0) {
        text.resize(static_cast<size_t>(len) + 1, L'\0');
        GetWindowTextW(edtQuickTask_, &text[0], len + 1);
        text.resize(static_cast<size_t>(len));
    }
    try {
        manager_.quickAddTask(text, selectedQuickTag_);
        SetWindowTextW(edtQuickTask_, L"");
        settingsTab_ = SettingsTab::Tasks;
        refreshListBox();
        InvalidateRect(hwnd_, nullptr, FALSE);
    } catch (const FocusException& ex) {
        MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(),
                    L"非法输入异常拦截", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::actionCompleteCurrentPomodoro() {
    const PomodoroTimer& timer = manager_.getTimer();
    int totalSec   = timer.getTotalPhaseSeconds();
    int remSec     = timer.getRemainingSeconds();
    int elapsedSec = totalSec - remSec;

    // 拦截 1：尚未开始专注（0 秒）直接点完成打卡
    if (elapsedSec <= 0) {
        std::wstring tip = L"当前「" + manager_.getActiveScene().getSceneName() +
                           L"」番茄钟尚未开始计时（已专注 0 秒），不能直接完成打卡哦！\r\n\r\n"
                           L"请先点击左下角「▶ 开始专注」投入学习后再进行打卡。";
        MessageBoxW(hwnd_, tip.c_str(), L"专注打卡拦截 · 尚未开始计时", MB_OK | MB_ICONWARNING);
        return;
    }

    // 拦截 2：专注不足 3 分钟（180 秒最低有效专注门槛）禁止直接跳过结算
    if (elapsedSec < 180) {
        int em = elapsedSec / 60;
        int es = elapsedSec % 60;
        std::wstring durStr = (em > 0)
            ? (std::to_wstring(em) + L" 分 " + std::to_wstring(es) + L" 秒")
            : (std::to_wstring(es) + L" 秒");
        std::wstring tip = L"当前仅专注了 " + durStr +
                           L"，未达到最低有效专注门槛（至少需满 3 分钟），系统已拦截本次提前打卡！\r\n\r\n"
                           L"请继续保持专注，一步一个脚印完成学习任务。";
        MessageBoxW(hwnd_, tip.c_str(), L"专注打卡拦截 · 时长未达标", MB_OK | MB_ICONWARNING);
        return;
    }

    // 拦截 3：已满 3 分钟但倒计时仍未结束，弹窗二次确认并仅按实际已专注分钟折算
    if (remSec > 0) {
        int actualMins = elapsedSec / 60;
        std::wstring ask = L"当前本轮专注还剩 " + timer.formatRemainingMMSS() +
                           L" 未完成（目前实际已专注 " + std::to_wstring(actualMins) + L" 分钟）。\r\n\r\n"
                           L"若现在提前结束打卡，系统将仅按【实际已专注的 " + std::to_wstring(actualMins) +
                           L" 分钟】折算时长与能量分，并重置本轮计时。\r\n\r\n"
                           L"确定要提前结束并结算吗？（点击“否”继续完成本轮专注）";
        if (MessageBoxW(hwnd_, ask.c_str(), L"提前结束打卡确认",
                        MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) {
            return;
        }
    }

    bool wasMusic = musicPlayer_.isPlaying();
    bool wasRain  = audio_.isRainNoisePlaying();
    if (wasMusic) musicPlayer_.pause();
    audio_.playCompletionChime();

    std::wstring msg = manager_.completeCurrentFocusSession(true);
    invalidateBackdropCaches();
    refreshListBox();
    InvalidateRect(hwnd_, nullptr, FALSE);
    MessageBoxW(hwnd_, msg.c_str(), L"专注打卡完成 · 多态结算报告", MB_OK | MB_ICONINFORMATION);
    if (wasMusic) musicPlayer_.play();
    else if (wasRain) audio_.setRainNoiseEnabled(true);
}

void MainWindow::actionToggleTaskDone() {
    if (settingsTab_ != SettingsTab::Tasks) {
        settingsTab_ = SettingsTab::Tasks;
        refreshListBox();
        return;
    }
    int id = manager_.getSelectedTaskId();
    if (id < 0) {
        MessageBoxW(hwnd_, L"请先在手账列表中点击选择一条考研任务！", L"提示", MB_OK | MB_ICONINFORMATION);
        return;
    }
    try {
        manager_.toggleTaskFinishedById(id);
        refreshListBox();
        InvalidateRect(hwnd_, nullptr, FALSE);
    } catch (const FocusException& ex) {
        MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(), L"异常提示", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::actionDeleteSelectedTask() {
    if (settingsTab_ != SettingsTab::Tasks) {
        settingsTab_ = SettingsTab::Tasks;
        refreshListBox();
        return;
    }
    const StudyTask* sel = manager_.findTaskById(manager_.getSelectedTaskId());
    if (!sel) {
        MessageBoxW(hwnd_, L"请先选中一条要删除的任务！", L"提示", MB_OK | MB_ICONINFORMATION);
        return;
    }
    std::wstring ask = L"确定从手账本划掉任务「" + sel->getTitle() + L"」吗？";
    if (MessageBoxW(hwnd_, ask.c_str(), L"确认删除", MB_YESNO | MB_ICONQUESTION) == IDYES) {
        try {
            manager_.deleteTaskById(sel->getId());
            refreshListBox();
            InvalidateRect(hwnd_, nullptr, FALSE);
        } catch (const FocusException& ex) {
            MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(), L"异常拦截", MB_OK | MB_ICONERROR);
        }
    }
}

void MainWindow::actionCustomDuration() {
    std::wstring out;
    if (!InputDialog::promptText(
            hwnd_,
            L"自定义番茄专注时长",
            L"请输入专注分钟数（合法范围 1 ~ 240 的整数，非法输入将触发异常处理）：",
            std::to_wstring(manager_.getTimer().getFocusDurationMinutes()),
            out)) {
        return;
    }
    try {
        std::wstring clean = StringUtils::trim(out);
        if (clean.empty()) throw InvalidInputException("输入的分钟数不能为空！");
        size_t idx = 0;
        int val = 0;
        try { val = std::stoi(clean, &idx); }
        catch (...) { throw InvalidInputException("输入包含非数字字符或数值溢出，请输入纯整数！"); }
        if (idx != clean.size()) throw InvalidInputException("输入中包含非数字字符，请输入 1~240 的整数！");
        manager_.applyCustomFocusMinutes(val);
        InvalidateRect(hwnd_, nullptr, FALSE);
    } catch (const FocusException& ex) {
        MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(),
                    L"异常处理机制捕获 [ERR_INVALID_INPUT]", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::actionCustomExamDate() {
    std::wstring out;
    if (!InputDialog::promptText(
            hwnd_,
            L"设置考研目标日倒计时",
            L"请输入考研初试或目标日期（严格格式 YYYY-MM-DD，如 2026-12-20）：",
            manager_.getConfig().examDate,
            out)) {
        return;
    }
    try {
        manager_.setExamTargetDate(out);
        invalidateBackdropCaches();
        InvalidateRect(hwnd_, nullptr, FALSE);
    } catch (const FocusException& ex) {
        MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(),
                    L"日期格式异常拦截 [ERR_INVALID_INPUT]", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::actionImportTasks() {
    wchar_t buf[MAX_PATH] = {0};
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(OPENFILENAMEW);
    ofn.hwndOwner   = hwnd_;
    ofn.lpstrFilter = L"任务存档文件 (*.dat;*.txt)\0*.dat;*.txt\0所有文件 (*.*)\0*.*\0";
    ofn.lpstrFile   = buf;
    ofn.nMaxFile    = MAX_PATH;
    ofn.Flags       = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&ofn)) {
        try {
            manager_.importTasksFromFile(StringUtils::toUtf8(buf));
            settingsTab_ = SettingsTab::Tasks;
            refreshListBox();
            InvalidateRect(hwnd_, nullptr, FALSE);
            MessageBoxW(hwnd_, L"外部考研任务文件流导入成功并已自动持久化！",
                        L"导入成功", MB_OK | MB_ICONINFORMATION);
        } catch (const FocusException& ex) {
            MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(),
                        L"文件流读取异常捕获", MB_OK | MB_ICONERROR);
        }
    }
}

void MainWindow::actionImportLocalMusic() {
    wchar_t buf[MAX_PATH] = {0};
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(OPENFILENAMEW);
    ofn.hwndOwner   = hwnd_;
    ofn.lpstrFilter = L"音频音乐文件 (*.mp3;*.wav;*.wma)\0*.mp3;*.wav;*.wma\0所有文件 (*.*)\0*.*\0";
    ofn.lpstrFile   = buf;
    ofn.nMaxFile    = MAX_PATH;
    ofn.Flags       = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&ofn)) {
        try {
            int newIdx = musicPlayer_.addLocalTrack(buf);
            manager_.saveMusicPlaylist(musicPlayer_.getPlaylist());
            audio_.setRainNoiseEnabled(false);
            if (manager_.getActiveScene().isMusicRelaxScene()) {
                cabinDoorTarget_ = 1.0f;
                startAnimTimer();
            }
            musicPlayer_.playTrackAt(newIdx);
            refreshListBox();
            InvalidateRect(hwnd_, nullptr, FALSE);
        } catch (const FocusException& ex) {
            MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(),
                        L"导入或播放音乐异常捕获", MB_OK | MB_ICONWARNING);
        }
    }
}

void MainWindow::actionExportCsv() {
    wchar_t buf[MAX_PATH] = L"FocusFlow_考研手账周报.csv";
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(OPENFILENAMEW);
    ofn.hwndOwner   = hwnd_;
    ofn.lpstrFilter = L"CSV 统计报表 (*.csv)\0*.csv\0";
    ofn.lpstrFile   = buf;
    ofn.nMaxFile    = MAX_PATH;
    ofn.lpstrDefExt = L"csv";
    ofn.Flags       = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetSaveFileNameW(&ofn)) {
        try {
            manager_.exportStudyCsv(StringUtils::toUtf8(buf));
            std::wstring tip = std::wstring(L"考研手账周报已通过 std::ofstream 导出至：\r\n") +
                               buf + L"\r\n（带 UTF-8 BOM 头，可直接用 Excel 打开）";
            MessageBoxW(hwnd_, tip.c_str(), L"导出周报成功", MB_OK | MB_ICONINFORMATION);
        } catch (const FocusException& ex) {
            MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(),
                        L"文件导出异常", MB_OK | MB_ICONERROR);
        }
    }
}

void MainWindow::demoInvalidInputException() {
    try {
        manager_.getTimer().setFocusDurationMinutes(-15);
    } catch (const FocusException& ex) {
        std::wstring msg = L"【实验要求 5：非法输入异常演示】\r\n\r\n" +
                           StringUtils::toWide(ex.what()) +
                           L"\r\n错误码: " + StringUtils::toWide(ex.getErrorCode());
        MessageBoxW(hwnd_, msg.c_str(), L"非法输入异常捕获演示", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::demoFileOpenException() {
    try {
        FileStorage::loadTasks("Z:/non_existent_drive/broken_tasks_archive.dat");
    } catch (const FocusException& ex) {
        std::wstring msg = L"【实验要求 5：文件打开失败异常演示】\r\n\r\n" +
                           StringUtils::toWide(ex.what()) +
                           L"\r\n错误码: " + StringUtils::toWide(ex.getErrorCode());
        MessageBoxW(hwnd_, msg.c_str(), L"文件打开失败异常捕获演示", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::demoOutOfBoundsException() {
    try {
        const StudyTask& t = manager_.getTaskAt(999);
        (void)t;
    } catch (const FocusException& ex) {
        std::wstring msg = L"【实验要求 5：越界访问异常演示】\r\n\r\n" +
                           StringUtils::toWide(ex.what()) +
                           L"\r\n错误码: " + StringUtils::toWide(ex.getErrorCode());
        MessageBoxW(hwnd_, msg.c_str(), L"越界访问异常捕获演示", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::showAboutDialog() {
    std::wstring text =
        L"FocusFlow Studio · 美式多巴胺拼贴自习室 & 苹果风加粗排版系统\r\n"
        L"━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\r\n"
        L"• 六大沉浸场景：4 大策划自习舱（50m/90m/25m/40m 独立计时 + 防退出保护）+ 五月天 3D 推门木屋 + 时光总览馆\r\n"
        L"• 苹果 Mac 加粗字体与大图标：PingFang SC / Noto Sans SC Heavy/Medium + SF Symbols 大号矢量图标\r\n"
        L"• 架构与性能：共 19 个职责清晰的 C++ 类，3 组多态继承体系，双缓冲 + 预烘焙背景缓存秒切零卡顿";
    MessageBoxW(hwnd_, text.c_str(), L"关于系统面向对象架构", MB_OK | MB_ICONINFORMATION);
}

void MainWindow::onCommand(int cmdId, int notifyCode) {
    // 处理原生自绘手账本列表 (LISTBOX) 的单击选中与双击完成事件
    if (cmdId == IDC_JOURNAL_LISTBOX) {
        int sel = static_cast<int>(SendMessageW(listBox_, LB_GETCURSEL, 0, 0));
        if (sel >= 0 && sel < static_cast<int>(listRows_.size())) {
            const ListRowData& row = listRows_[static_cast<size_t>(sel)];
            if (notifyCode == LBN_SELCHANGE) {
                if (settingsTab_ == SettingsTab::Tasks && row.entityId > 0) {
                    manager_.setSelectedTaskId(row.entityId);
                } else if (settingsTab_ == SettingsTab::Playlist && row.entityId >= 0) {
                    try {
                        audio_.setRainNoiseEnabled(false);
                        musicPlayer_.playTrackAt(row.entityId);
                        refreshListBox();
                    } catch (const FocusException& ex) {
                        MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(),
                                    L"音乐播放异常捕获", MB_OK | MB_ICONWARNING);
                    }
                }
            } else if (notifyCode == LBN_DBLCLK && settingsTab_ == SettingsTab::Tasks) {
                actionToggleTaskDone();
            }
        }
        return;
    }

    switch (cmdId) {
        case IDC_BTN_ADD_TASK:  actionQuickAddTask(); break;
        case IDC_BTN_DONE_TASK: actionToggleTaskDone(); break;
        case IDC_BTN_DEL_TASK:  actionDeleteSelectedTask(); break;
        case IDC_BTN_EXTRA_ACTION:
            if (settingsTab_ == SettingsTab::Tasks) actionImportTasks();
            else if (settingsTab_ == SettingsTab::Playlist) actionImportLocalMusic();
            else actionExportCsv();
            break;

        case IDM_VIEW_HOME:     navigateToPage(AppPage::HomeStage); break;
        case IDM_VIEW_SETTINGS: navigateToPage(AppPage::SettingsHub, settingsTab_); break;

        case IDM_FILE_IMPORT:     actionImportTasks(); break;
        case IDM_FILE_IMPORT_MP3: actionImportLocalMusic(); break;
        case IDM_FILE_EXPORT_CSV: actionExportCsv(); break;
        case IDM_FILE_SAVE:
            try {
                manager_.saveAll();
                manager_.saveMusicPlaylist(musicPlayer_.getPlaylist());
                MessageBoxW(hwnd_, L"考研手账、打卡流水、自习配置与木屋歌单已全部通过文件流持久化保存！",
                            L"保存成功", MB_OK | MB_ICONINFORMATION);
            } catch (const FocusException& ex) {
                MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(), L"保存异常", MB_OK | MB_ICONERROR);
            }
            break;
        case IDM_FILE_EXIT:
            SendMessageW(hwnd_, WM_CLOSE, 0, 0);
            break;

        case IDM_SCENE_0:
        case IDM_SCENE_1:
        case IDM_SCENE_2:
        case IDM_SCENE_3:
        case IDM_SCENE_4_MAYDAY:
            navigateToPage(AppPage::HomeStage);
            autoCarouselDemo_ = false;
            glideToScene(cmdId - IDM_SCENE_0, 0);
            break;
        case IDM_SCENE_5_SUMMARY:
            navigateToPage(AppPage::HomeStage);
            autoCarouselDemo_ = false;
            glideToScene(5, 0);
            break;
        case IDM_SCENE_PUSH_DOOR:
            navigateToPage(AppPage::HomeStage);
            toggleCabinDoor();
            break;
        case IDM_SCENE_AUTO_GLIDE:
            autoCarouselDemo_ = !autoCarouselDemo_;
            if (autoCarouselDemo_) startAnimTimer();
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;
        case IDM_SCENE_RAIN_AUDIO:
            if (!audio_.isRainNoisePlaying()) {
                musicPlayer_.pause();
                audio_.setRainNoiseEnabled(true);
            } else {
                audio_.setRainNoiseEnabled(false);
            }
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;
        case IDM_SCENE_THREEJS_3D: {
            wchar_t exePath[MAX_PATH] = {0};
            GetModuleFileNameW(nullptr, exePath, MAX_PATH);
            std::wstring dir(exePath);
            size_t pos = dir.find_last_of(L"\\/");
            std::wstring htmlPath = (pos == std::wstring::npos ? L"" : dir.substr(0, pos + 1)) + L"web\\three_studio.html";
            if (GetFileAttributesW(htmlPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
                MessageBoxW(hwnd_,
                            (L"未找到 Three.js 展厅文件：\r\n" + htmlPath).c_str(),
                            L"Three.js PBR 3D 展厅",
                            MB_OK | MB_ICONWARNING);
            } else {
                ShellExecuteW(hwnd_, L"open", htmlPath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            }
            break;
        }

        case IDM_TIMER_25: manager_.applyCustomFocusMinutes(25); InvalidateRect(hwnd_, nullptr, FALSE); break;
        case IDM_TIMER_50: manager_.applyCustomFocusMinutes(50); InvalidateRect(hwnd_, nullptr, FALSE); break;
        case IDM_TIMER_90: manager_.applyCustomFocusMinutes(90); InvalidateRect(hwnd_, nullptr, FALSE); break;
        case IDM_TIMER_CUSTOM:    actionCustomDuration(); break;
        case IDM_TIMER_EXAM_DATE: actionCustomExamDate(); break;

        case IDM_DEMO_EX_INPUT:  demoInvalidInputException(); break;
        case IDM_DEMO_EX_FILE:   demoFileOpenException(); break;
        case IDM_DEMO_EX_BOUNDS: demoOutOfBoundsException(); break;
        case IDM_HELP_ABOUT:     showAboutDialog(); break;
    }
}

LRESULT CALLBACK MainWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    MainWindow* self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = reinterpret_cast<MainWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    if (!self) return DefWindowProcW(hwnd, msg, wParam, lParam);

    switch (msg) {
        case WM_CREATE:
            self->initControls(hwnd);
            return 0;

        case WM_SIZE:
            self->layoutControls(LOWORD(lParam), HIWORD(lParam));
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;

        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = 980;
            mmi->ptMinTrackSize.y = 680;
            return 0;
        }

        case WM_TIMER:
            if (wParam == kTimerAnim60Fps) self->onAnimTick();
            else if (wParam == kTimerOneSec) self->onPomodoroSecondTick();
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            self->onPaint(hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_MEASUREITEM: {
            auto* mis = reinterpret_cast<MEASUREITEMSTRUCT*>(lParam);
            if (mis && mis->CtlType == ODT_LISTBOX) {
                mis->itemHeight = 48;
                return TRUE;
            }
            break;
        }

        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            if (!dis) break;
            if (dis->CtlType == ODT_BUTTON) {
                self->drawOwnerDrawButton(dis);
                return TRUE;
            }
            if (dis->CtlType == ODT_LISTBOX) {
                self->drawOwnerDrawListBoxRow(dis);
                return TRUE;
            }
            break;
        }

        case WM_CTLCOLOREDIT: {
            if (reinterpret_cast<HWND>(lParam) == self->edtQuickTask_) {
                HDC hdc = reinterpret_cast<HDC>(wParam);
                SetBkColor(hdc, RGB(255, 255, 255));
                SetTextColor(hdc, RGB(27, 27, 38));
                return reinterpret_cast<LRESULT>(self->hPaperInputBrush_);
            }
            break;
        }

        case WM_MOUSEMOVE:
            self->onMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;

        case WM_LBUTTONDOWN:
            self->onLButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;

        case WM_COMMAND:
            self->onCommand(LOWORD(wParam), HIWORD(wParam));
            return 0;

        case WM_CLOSE: {
            std::wstring runningRoom;
            if (self->manager_.hasRunningStudyTimer(&runningRoom)) {
                std::wstring tip = L"当前「" + runningRoom +
                                   L"」仍有正在进行的番茄专注计时，关闭程序将结束本轮计时（已完成数据会自动保存）。\r\n\r\n确定退出系统吗？";
                if (MessageBoxW(hwnd, tip.c_str(), L"专注进行中 · 退出确认",
                                MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
                    return 0;
                }
            }
            if (self->animTimerActive_) KillTimer(hwnd, kTimerAnim60Fps);
            KillTimer(hwnd, kTimerOneSec);
            self->audio_.setRainNoiseEnabled(false);
            self->musicPlayer_.stop();
            try {
                self->manager_.saveAll();
                self->manager_.saveMusicPlaylist(self->musicPlayer_.getPlaylist());
            } catch (...) {}
            DestroyWindow(hwnd);
            return 0;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace FocusFlow
