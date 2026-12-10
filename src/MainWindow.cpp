#include "../include/MainWindow.h"
#include "../include/Exceptions.h"
#include "../include/InputDialog.h"
#include "../include/StringUtils.h"
#include <commctrl.h>
#include <commdlg.h>
#include <windowsx.h>
#include <algorithm>
#include <cmath>
#include <sstream>

namespace FocusFlow {

namespace {

enum CmdIds {
    // 顶部原生菜单 ID
    IDM_FILE_IMPORT       = 4001,
    IDM_FILE_EXPORT_CSV   = 4002,
    IDM_FILE_SAVE         = 4003,
    IDM_FILE_EXIT         = 4004,

    IDM_SCENE_0           = 4010,
    IDM_SCENE_1           = 4011,
    IDM_SCENE_2           = 4012,
    IDM_SCENE_3           = 4013,
    IDM_SCENE_AUTO_GLIDE  = 4014,
    IDM_SCENE_RAIN_AUDIO  = 4015,

    IDM_TIMER_25          = 4020,
    IDM_TIMER_50          = 4021,
    IDM_TIMER_90          = 4022,
    IDM_TIMER_CUSTOM      = 4023,
    IDM_TIMER_EXAM_DATE   = 4024,

    IDM_DEMO_EX_INPUT     = 4030,
    IDM_DEMO_EX_FILE      = 4031,
    IDM_DEMO_EX_BOUNDS    = 4032,

    IDM_HELP_ABOUT        = 4040,

    // 右侧原生控件 ID
    IDC_QUICK_TASK_EDIT   = 4101,
    IDC_TASK_LISTVIEW     = 4102,
    IDC_BTN_ADD_TASK      = 4103,
    IDC_BTN_DONE_TASK     = 4104,
    IDC_BTN_DEL_TASK      = 4105,
    IDC_BTN_TOGGLE_VIEW   = 4106
};

enum InteractiveZoneIds {
    ZONE_STAGE_PREV       = 5001,
    ZONE_STAGE_NEXT       = 5002,
    ZONE_STAGE_START_PAUSE= 5003,
    ZONE_STAGE_FINISH_NOW = 5004,
    ZONE_STAGE_RESET      = 5005,
    ZONE_STAGE_AUTOGLIDE  = 5006,
    ZONE_EXAM_COUNTDOWN   = 5007,

    ZONE_TOP_AUDIO_BTN    = 5010,
    ZONE_TOP_EXPORT_BTN   = 5011,
    ZONE_TOP_RED_CTA      = 5012,

    ZONE_DUR_25           = 5020,
    ZONE_DUR_50           = 5021,
    ZONE_DUR_90           = 5022,
    ZONE_DUR_CUSTOM       = 5023,

    ZONE_SCENE_CHIP_0     = 5030,
    ZONE_SCENE_CHIP_1     = 5031,
    ZONE_SCENE_CHIP_2     = 5032,
    ZONE_SCENE_CHIP_3     = 5033,

    ZONE_TAG_ALL          = 5040,
    ZONE_TAG_MATH         = 5041,
    ZONE_TAG_ENG          = 5042,
    ZONE_TAG_POL          = 5043,
    ZONE_TAG_PRO          = 5044
};

const UINT_PTR kTimerIdAnim60Fps = 1;
const UINT_PTR kTimerIdOneSec    = 2;

void addRoundPath(Gdiplus::GraphicsPath& p, const Gdiplus::RectF& rc, float r) {
    float d = r * 2.0f;
    if (d > rc.Width)  d = rc.Width;
    if (d > rc.Height) d = rc.Height;
    if (d <= 0.5f) {
        p.AddRectangle(rc);
        return;
    }
    p.AddArc(rc.X, rc.Y, d, d, 180.0f, 90.0f);
    p.AddArc(rc.X + rc.Width - d, rc.Y, d, d, 270.0f, 90.0f);
    p.AddArc(rc.X + rc.Width - d, rc.Y + rc.Height - d, d, d, 0.0f, 90.0f);
    p.AddArc(rc.X, rc.Y + rc.Height - d, d, d, 90.0f, 90.0f);
    p.CloseFigure();
}

void fillPill(Gdiplus::Graphics& g, const Gdiplus::Brush& br, const Gdiplus::RectF& rc, float r) {
    Gdiplus::GraphicsPath p;
    addRoundPath(p, rc, r);
    g.FillPath(&br, &p);
}

void strokePill(Gdiplus::Graphics& g, const Gdiplus::Pen& pen, const Gdiplus::RectF& rc, float r) {
    Gdiplus::GraphicsPath p;
    addRoundPath(p, rc, r);
    g.DrawPath(&pen, &p);
}

} // namespace

MainWindow::MainWindow(StudyRoomManager& manager)
    : manager_(manager),
      hwnd_(nullptr),
      edtQuickTask_(nullptr),
      listView_(nullptr),
      btnAddTask_(nullptr),
      btnDoneTask_(nullptr),
      btnDelTask_(nullptr),
      btnSwitchList_(nullptr),
      hFontUi_(nullptr),
      hFontEdit_(nullptr),
      hInputBgBrush_(CreateSolidBrush(RGB(241, 241, 238))),
      animTimeSec_(0.0f),
      carouselCurrentPos_(static_cast<float>(manager.getActiveSceneIndex())),
      carouselTargetPos_(static_cast<float>(manager.getActiveSceneIndex())),
      autoCarouselDemo_(true), // 默认开启如参考视频般的丝滑自动水平巡航动效（开始专注或手动点选后自动锁定场景）
      autoSlideCooldown_(2.6f),
      activeTagFilter_(L""),
      selectedQuickTag_(L"#考研数学"),
      showingHistoryMode_(false),
      hoveredZoneId_(-1),
      syncingList_(false) {
    hFontUi_ = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
    hFontEdit_ = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
}

MainWindow::~MainWindow() {
    if (hFontUi_) DeleteObject(hFontUi_);
    if (hFontEdit_) DeleteObject(hFontEdit_);
    if (hInputBgBrush_) DeleteObject(hInputBgBrush_);
}

HMENU MainWindow::buildMenuBar() {
    HMENU bar = CreateMenu();

    HMENU hFile = CreatePopupMenu();
    AppendMenuW(hFile, MF_STRING, IDM_FILE_IMPORT,     L"导入外部学习任务文件(&I)...");
    AppendMenuW(hFile, MF_STRING, IDM_FILE_EXPORT_CSV, L"导出 Excel / CSV 考研专注周报(&E)...");
    AppendMenuW(hFile, MF_STRING, IDM_FILE_SAVE,       L"立即持久化保存数据(&S)\tCtrl+S");
    AppendMenuW(hFile, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hFile, MF_STRING, IDM_FILE_EXIT,       L"退出自习室(&X)");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(hFile), L"文件(&F)");

    HMENU hScene = CreatePopupMenu();
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_0,          L"切换至：深夜考研自习室(&1)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_1,          L"切换至：雨夜静音图书馆(&2)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_2,          L"切换至：街角早咖自习舱(&3)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_3,          L"切换至：清晨森林木屋(&4)");
    AppendMenuW(hScene, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_AUTO_GLIDE, L"开启/锁定 舞台自动水平轮播动效(&G)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_RAIN_AUDIO, L"开启/关闭 沉浸窗外雨声白噪音(&R)");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(hScene), L"自习室场景(&S)");

    HMENU hTimer = CreatePopupMenu();
    AppendMenuW(hTimer, MF_STRING, IDM_TIMER_25,        L"25 分钟 · 经典番茄钟(&2)");
    AppendMenuW(hTimer, MF_STRING, IDM_TIMER_50,        L"50 分钟 · 考研深度刷题(&5)");
    AppendMenuW(hTimer, MF_STRING, IDM_TIMER_90,        L"90 分钟 · 真题套卷冲刺(&9)");
    AppendMenuW(hTimer, MF_STRING, IDM_TIMER_CUSTOM,    L"自定义番茄专注时长(&C)...");
    AppendMenuW(hTimer, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hTimer, MF_STRING, IDM_TIMER_EXAM_DATE, L"设置考研目标日倒计时(&D)...");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(hTimer), L"番茄钟与倒计时(&T)");

    HMENU hDemo = CreatePopupMenu();
    AppendMenuW(hDemo, MF_STRING, IDM_DEMO_EX_INPUT,  L"演示 1：非法输入异常（设置 -15 分钟非法时长）");
    AppendMenuW(hDemo, MF_STRING, IDM_DEMO_EX_FILE,   L"演示 2：文件打开失败异常（读取不存在的损坏存档）");
    AppendMenuW(hDemo, MF_STRING, IDM_DEMO_EX_BOUNDS, L"演示 3：越界访问异常（访问任务列表非法下标 999）");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(hDemo), L"异常机制演示(&E)");

    HMENU hHelp = CreatePopupMenu();
    AppendMenuW(hHelp, MF_STRING, IDM_HELP_ABOUT, L"关于系统面向对象双继承多态设计架构(&A)");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(hHelp), L"帮助(&H)");

    return bar;
}

bool MainWindow::create(HINSTANCE hInstance, int nCmdShow) {
    INITCOMMONCONTROLSEX icex = {};
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC  = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icex);

    const wchar_t* clsName = L"FocusFlowEditorialStudioWnd";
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
    int winW = (std::min)(1320, scrW - 60);
    int winH = (std::min)(820, scrH - 70);
    int winX = (scrW - winW) / 2;
    int winY = (scrH - winH) / 2;

    hwnd_ = CreateWindowExW(
        0, clsName,
        L"FocusFlow Studio · 沉浸式考研自习室与番茄钟专注系统 (C++ 面向对象程序设计)",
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
        if (msg.message == WM_KEYDOWN && msg.hwnd != edtQuickTask_) {
            if (msg.wParam == VK_LEFT)  { autoCarouselDemo_ = false; glideToScene(manager_.getActiveSceneIndex() - 1, -1); continue; }
            if (msg.wParam == VK_RIGHT) { autoCarouselDemo_ = false; glideToScene(manager_.getActiveSceneIndex() + 1,  1); continue; }
            if (msg.wParam == VK_SPACE) {
                autoCarouselDemo_ = false;
                manager_.getTimer().toggleStartPause();
                InvalidateRect(hwnd_, nullptr, FALSE);
                continue;
            }
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

void MainWindow::initControls(HWND hwnd) {
    HINSTANCE hInst = GetModuleHandleW(nullptr);

    // 1. 右侧一行秒加考研任务无边框输入框（嵌入圆角浅灰胶囊底内）
    edtQuickTask_ = CreateWindowExW(
        0, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        0, 0, 260, 22, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_QUICK_TASK_EDIT)), hInst, nullptr);
    SendMessageW(edtQuickTask_, WM_SETFONT, reinterpret_cast<WPARAM>(hFontEdit_), TRUE);
    SendMessageW(edtQuickTask_, 0x1501 /* EM_SETCUEBANNER */, TRUE,
                 reinterpret_cast<LPARAM>(L"输入考研任务按回车秒加（含“单词/真题”自动匹配多态子类）..."));

    // 2. 右侧原生功能按钮组（满足要求 6：真正的按钮控件）
    auto makeBtn = [&](const wchar_t* label, int id) -> HWND {
        HWND b = CreateWindowExW(
            0, L"BUTTON", label,
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            0, 0, 80, 30, hwnd,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hInst, nullptr);
        SendMessageW(b, WM_SETFONT, reinterpret_cast<WPARAM>(hFontUi_), TRUE);
        return b;
    };

    btnAddTask_    = makeBtn(L"＋ 添加任务", IDC_BTN_ADD_TASK);
    btnDoneTask_   = makeBtn(L"✓ 标记完成",  IDC_BTN_DONE_TASK);
    btnDelTask_    = makeBtn(L"✕ 删除任务",  IDC_BTN_DEL_TASK);
    btnSwitchList_ = makeBtn(L"切换打卡流水", IDC_BTN_TOGGLE_VIEW);

    // 3. 右侧下半区原生表格列表 SysListView32（满足要求 6：真正的列表控件）
    listView_ = CreateWindowExW(
        0, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        0, 0, 400, 260, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_TASK_LISTVIEW)), hInst, nullptr);
    SendMessageW(listView_, WM_SETFONT, reinterpret_cast<WPARAM>(hFontUi_), TRUE);
    ListView_SetExtendedListViewStyle(
        listView_, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(listView_, RGB(255, 255, 255));
    ListView_SetTextBkColor(listView_, RGB(255, 255, 255));
    ListView_SetTextColor(listView_, RGB(24, 24, 27));

    refreshTaskListView();

    // 启动 60FPS 舞台丝滑轮播定时器与 1Hz 番茄钟秒脉冲定时器
    SetTimer(hwnd, kTimerIdAnim60Fps, 16, nullptr);
    SetTimer(hwnd, kTimerIdOneSec, 1000, nullptr);
}

void MainWindow::layoutControls(int clientW, int clientH) {
    if (!edtQuickTask_ || !listView_) return;

    int stageW = static_cast<int>(clientW * 0.56f);
    if (stageW < 480) stageW = 480;
    int rightX = stageW;
    int rightW = clientW - rightX;
    int pad    = 28;
    int innerW = (std::max)(260, rightW - pad * 2);

    // 秒加输入框嵌套在 y=292 的圆角灰胶囊中
    MoveWindow(edtQuickTask_, rightX + pad + 16, 302, innerW - 32, 22, TRUE);

    // 4 个简洁操作按钮排布在 y=344
    int gap = 8;
    int bw  = (innerW - gap * 3) / 4;
    MoveWindow(btnAddTask_,    rightX + pad + (bw + gap) * 0, 344, bw, 31, TRUE);
    MoveWindow(btnDoneTask_,   rightX + pad + (bw + gap) * 1, 344, bw, 31, TRUE);
    MoveWindow(btnDelTask_,    rightX + pad + (bw + gap) * 2, 344, bw, 31, TRUE);
    MoveWindow(btnSwitchList_, rightX + pad + (bw + gap) * 3, 344, innerW - (bw + gap) * 3, 31, TRUE);

    // 原生任务/专注记录列表排布在 y=412 直至底部
    int listY = 412;
    int listH = (std::max)(140, clientH - listY - 22);
    MoveWindow(listView_, rightX + pad, listY, innerW, listH, TRUE);
}

void MainWindow::refreshTaskListView() {
    if (!listView_) return;
    syncingList_ = true;
    SendMessageW(listView_, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(listView_);

    // 清空旧列并按当前视图模式重建列头
    while (ListView_DeleteColumn(listView_, 0)) {}

    if (!showingHistoryMode_) {
        SetWindowTextW(btnSwitchList_, L"查看打卡流水");
        struct Col { const wchar_t* name; int w; };
        const Col cols[] = {
            {L"状态",         62},
            {L"科目",         78},
            {L"考研学习任务", 196},
            {L"多态进度摘要", 136}
        };
        for (int i = 0; i < 4; ++i) {
            LVCOLUMNW c = {};
            c.mask    = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
            c.pszText = const_cast<LPWSTR>(cols[i].name);
            c.cx      = cols[i].w;
            c.iSubItem= i;
            ListView_InsertColumn(listView_, i, &c);
        }

        auto visibleTasks = manager_.queryTasks(activeTagFilter_);
        int row = 0;
        int selRow = -1;
        for (const StudyTask* t : visibleTasks) {
            std::wstring stStr = t->isFinished() ? L"✓ 已完" : (t->getId() == manager_.getSelectedTaskId() ? L"▶ 专注" : L"○ 待办");
            std::wstring tag   = t->getSubjectTag();
            std::wstring title = t->getTitle();
            std::wstring prog  = t->getProgressSummary();

            LVITEMW item = {};
            item.mask    = LVIF_TEXT | LVIF_PARAM;
            item.iItem   = row;
            item.pszText = const_cast<LPWSTR>(stStr.c_str());
            item.lParam  = static_cast<LPARAM>(t->getId());
            ListView_InsertItem(listView_, &item);

            ListView_SetItemText(listView_, row, 1, const_cast<LPWSTR>(tag.c_str()));
            ListView_SetItemText(listView_, row, 2, const_cast<LPWSTR>(title.c_str()));
            ListView_SetItemText(listView_, row, 3, const_cast<LPWSTR>(prog.c_str()));

            if (t->getId() == manager_.getSelectedTaskId()) {
                selRow = row;
            }
            ++row;
        }
        if (selRow >= 0) {
            ListView_SetItemState(listView_, selRow, LVIS_SELECTED | LVIS_FOCUSED,
                                  LVIS_SELECTED | LVIS_FOCUSED);
        }
    } else {
        SetWindowTextW(btnSwitchList_, L"返回待办清单");
        struct Col { const wchar_t* name; int w; };
        const Col cols[] = {
            {L"完成时刻",   112},
            {L"自习室场景", 104},
            {L"专注内容",   168},
            {L"时长/能量",  88}
        };
        for (int i = 0; i < 4; ++i) {
            LVCOLUMNW c = {};
            c.mask    = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
            c.pszText = const_cast<LPWSTR>(cols[i].name);
            c.cx      = cols[i].w;
            c.iSubItem= i;
            ListView_InsertColumn(listView_, i, &c);
        }

        int row = 0;
        for (const auto& rec : manager_.getHistory()) {
            std::wstring timeShort = rec.finishedAt.size() >= 16 ? rec.finishedAt.substr(5) : rec.finishedAt;
            std::wstring reward    = std::to_wstring(rec.durationMinutes) + L"m / +" + std::to_wstring(rec.earnedPoints);

            LVITEMW item = {};
            item.mask    = LVIF_TEXT | LVIF_PARAM;
            item.iItem   = row;
            item.pszText = const_cast<LPWSTR>(timeShort.c_str());
            item.lParam  = -1;
            ListView_InsertItem(listView_, &item);

            ListView_SetItemText(listView_, row, 1, const_cast<LPWSTR>(rec.sceneName.c_str()));
            ListView_SetItemText(listView_, row, 2, const_cast<LPWSTR>(rec.taskTitle.c_str()));
            ListView_SetItemText(listView_, row, 3, const_cast<LPWSTR>(reward.c_str()));
            ++row;
        }
    }

    SendMessageW(listView_, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(listView_, nullptr, TRUE);
    syncingList_ = false;
}

void MainWindow::glideToScene(int sceneIndex, int directionHint) {
    int n = static_cast<int>(manager_.getSceneCount());
    if (n <= 0) return;
    int wrapped = ((sceneIndex % n) + n) % n;
    manager_.setActiveSceneIndex(wrapped);

    // 计算沿着最短或指定方向的连续无限轮播目标位置（形成参考视频首尾无缝传送带效果！）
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
}

void MainWindow::onAnimTick() {
    animTimeSec_ += 0.016f;

    // 自动水平巡航展示（复刻参考视频 00:00->00:08 停留约 2.4 秒后丝滑滑向下一场景的节奏）
    if (autoCarouselDemo_ && !manager_.getTimer().isRunning()) {
        autoSlideCooldown_ -= 0.016f;
        if (autoSlideCooldown_ <= 0.0f) {
            glideToScene(manager_.getActiveSceneIndex() + 1, 1);
            autoSlideCooldown_ = 2.8f;
        }
    }

    // 弹簧阻尼平滑插值推进水平轮播坐标
    float delta = carouselTargetPos_ - carouselCurrentPos_;
    if (std::fabs(delta) > 0.001f) {
        carouselCurrentPos_ += delta * 0.105f;
    } else {
        carouselCurrentPos_ = carouselTargetPos_;
    }

    // 仅局部重绘左侧动画舞台（若正在专注倒计时或轮播中也同步刷新），不打扰右侧原生输入框焦点
    RECT rc;
    GetClientRect(hwnd_, &rc);
    int stageW = (std::max)(480, static_cast<int>((rc.right - rc.left) * 0.56f));
    RECT dirtyStage = {0, 0, stageW, rc.bottom};
    InvalidateRect(hwnd_, &dirtyStage, FALSE);
}

void MainWindow::onPomodoroSecondTick() {
    bool finishedNow = manager_.getTimer().tickOneSecond();
    if (finishedNow) {
        bool wasRainOn = audio_.isRainNoisePlaying();
        audio_.playCompletionChime();
        std::wstring summary = manager_.completeCurrentFocusSession(false);
        refreshTaskListView();
        InvalidateRect(hwnd_, nullptr, FALSE);

        MessageBoxW(hwnd_, summary.c_str(), L"番茄钟专注完成 · 多态结算打卡", MB_OK | MB_ICONINFORMATION);
        if (wasRainOn) {
            audio_.setRainNoiseEnabled(true);
        }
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

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
    HBITMAP oldBmp = static_cast<HBITMAP>(SelectObject(memDC, memBmp));

    {
        Gdiplus::Graphics g(memDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        hitZones_.clear();

        int stageW = (std::max)(480, static_cast<int>(w * 0.56f));
        Gdiplus::RectF stageRc(0.0f, 0.0f, static_cast<float>(stageW), static_cast<float>(h));
        Gdiplus::RectF rightRc(static_cast<float>(stageW), 0.0f,
                               static_cast<float>((std::max)(200, w - stageW)), static_cast<float>(h));

        drawEditorialCarouselStage(g, stageRc);
        drawRightWhiteWorkspace(g, rightRc);
    }

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

void MainWindow::drawEditorialCarouselStage(Gdiplus::Graphics& g, const Gdiplus::RectF& stageRc) {
    Gdiplus::GraphicsState clipSt = g.Save();
    g.SetClip(stageRc);

    const StudyScene& activeScene = manager_.getActiveScene();
    ScenePalette pal = activeScene.getPalette();

    // 1. 摄影棚浅冷灰底色 + 中心径向柔光灯晕（精准还原参考视频灰白渐变质感）
    Gdiplus::SolidBrush outerBg(pal.stageOuterBg);
    g.FillRectangle(&outerBg, stageRc);

    Gdiplus::GraphicsPath spotPath;
    float spotR = (std::max)(stageRc.Width, stageRc.Height) * 0.62f;
    spotPath.AddEllipse(stageRc.X + stageRc.Width * 0.5f - spotR,
                        stageRc.Y + stageRc.Height * 0.46f - spotR * 0.85f,
                        spotR * 2.0f, spotR * 1.7f);
    Gdiplus::PathGradientBrush spotGrad(&spotPath);
    spotGrad.SetCenterColor(pal.stageInnerGlow);
    Gdiplus::Color surroundCols[1] = {Gdiplus::Color(0, pal.stageOuterBg.GetR(),
                                                      pal.stageOuterBg.GetG(),
                                                      pal.stageOuterBg.GetB())};
    int cnt = 1;
    spotGrad.SetSurroundColors(surroundCols, &cnt);
    g.FillPath(&spotGrad, &spotPath);

    // 2. 当前场景的多态环境粒子动效（雨丝 / 台灯微尘 / 咖啡热气 / 森系微光）
    activeScene.renderAmbientMotion(g, stageRc, animTimeSec_);

    // 3. 顶部考研目标日倒计时胶囊（点击可自定义目标日期）
    int daysLeft = manager_.getDaysUntilExam();
    std::wstring examPillStr = L"🎯 距考研目标日 (" + manager_.getConfig().examDate +
                               L") 还有 " + std::to_wstring(daysLeft) + L" 天  ·  点击修改";
    Gdiplus::Font smallBold(L"Microsoft YaHei UI", 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    Gdiplus::RectF examRc(stageRc.X + stageRc.Width * 0.5f - 175.0f, 18.0f, 350.0f, 28.0f);
    hitZones_.push_back({ZONE_EXAM_COUNTDOWN, examRc});
    bool hovExam = (hoveredZoneId_ == ZONE_EXAM_COUNTDOWN);
    Gdiplus::SolidBrush glassWhite(Gdiplus::Color(hovExam ? 235 : 185, 255, 255, 255));
    fillPill(g, glassWhite, examRc, 14.0f);
    Gdiplus::SolidBrush inkBlack(Gdiplus::Color(255, 13, 13, 15));
    g.DrawString(examPillStr.c_str(), -1, &smallBold, examRc, &centerFmt, &inkBlack);

    // 4. 背景层：巨幅双行粗黑紧缩无衬线海报宣言（致敬参考视频 "FOOD. / NO FEES."，被前景 3D 物件自然局部遮挡！）
    Gdiplus::Font heroDisplayFont(L"Impact", 62.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    g.DrawString(activeScene.getPosterLine1().c_str(), -1, &heroDisplayFont,
                 Gdiplus::RectF(stageRc.X, 54.0f, stageRc.Width, 74.0f), &centerFmt, &inkBlack);
    g.DrawString(activeScene.getPosterLine2().c_str(), -1, &heroDisplayFont,
                 Gdiplus::RectF(stageRc.X, 118.0f, stageRc.Width, 76.0f), &centerFmt, &inkBlack);

    // 5. 核心动效层：水平无限传送带轮播（中心主物件 + 左右两侧边缘窥视相邻场景物件！）
    int sceneCount = static_cast<int>(manager_.getSceneCount());
    float spacing  = stageRc.Width * 0.57f; // 0.57 倍舞台宽度使左右相邻物件恰好露出约 20% 窥视边缘！
    float centerY  = stageRc.Y + stageRc.Height * 0.44f;

    for (int i = 0; i < sceneCount; ++i) {
        // 计算第 i 个场景相对于当前连续浮点位置 carouselCurrentPos_ 的环绕最短偏移 [-N/2, N/2]
        float rel = static_cast<float>(i) - std::fmod(carouselCurrentPos_, static_cast<float>(sceneCount));
        while (rel > sceneCount * 0.5f)  rel -= static_cast<float>(sceneCount);
        while (rel < -sceneCount * 0.5f) rel += static_cast<float>(sceneCount);

        if (std::fabs(rel) > 1.35f) continue; // 屏幕视野之外不绘制

        float itemX = stageRc.X + stageRc.Width * 0.5f + rel * spacing;
        float itemScale = 1.0f - 0.14f * (std::min)(1.0f, std::fabs(rel));
        manager_.getSceneAt(static_cast<size_t>(i)).renderHeroTotem(
            g, itemX, centerY, itemScale, animTimeSec_);
    }

    // 左右轻巧圆形切换箭头按钮 (< / >)
    Gdiplus::RectF prevBtn(stageRc.X + 16.0f, centerY - 22.0f, 40.0f, 40.0f);
    Gdiplus::RectF nextBtn(stageRc.GetRight() - 56.0f, centerY - 22.0f, 40.0f, 40.0f);
    hitZones_.push_back({ZONE_STAGE_PREV, prevBtn});
    hitZones_.push_back({ZONE_STAGE_NEXT, nextBtn});
    Gdiplus::SolidBrush navCircleBr(Gdiplus::Color(hoveredZoneId_ == ZONE_STAGE_PREV ? 240 : 175, 255, 255, 255));
    Gdiplus::SolidBrush navCircleBr2(Gdiplus::Color(hoveredZoneId_ == ZONE_STAGE_NEXT ? 240 : 175, 255, 255, 255));
    g.FillEllipse(&navCircleBr, prevBtn);
    g.FillEllipse(&navCircleBr2, nextBtn);
    Gdiplus::Font arrowFont(L"Segoe UI", 16.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    g.DrawString(L"‹", -1, &arrowFont, prevBtn, &centerFmt, &inkBlack);
    g.DrawString(L"›", -1, &arrowFont, nextBtn, &centerFmt, &inkBlack);

    // 6. 舞台中下部：悬浮毛玻璃番茄钟实时倒计时舱
    float dockW = (std::min)(460.0f, stageRc.Width - 56.0f);
    float dockX = stageRc.X + (stageRc.Width - dockW) * 0.5f;
    float dockY = stageRc.GetBottom() - 214.0f;
    Gdiplus::RectF dockRc(dockX, dockY, dockW, 122.0f);
    Gdiplus::SolidBrush dockBg(Gdiplus::Color(225, 255, 255, 255));
    fillPill(g, dockBg, dockRc, 22.0f);
    Gdiplus::Pen dockBorder(Gdiplus::Color(160, 220, 222, 218), 1.0f);
    strokePill(g, dockBorder, dockRc, 22.0f);

    // 左侧大号倒计时数字 (如 25:00)
    std::wstring mmss = manager_.getTimer().formatRemainingMMSS();
    Gdiplus::Font clockFont(L"Segoe UI Black", 40.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    g.DrawString(mmss.c_str(), -1, &clockFont,
                 Gdiplus::RectF(dockX + 18.0f, dockY + 12.0f, 165.0f, 54.0f), nullptr, &inkBlack);

    // 当前绑定专注任务与状态标签
    const StudyTask* curTask = manager_.findTaskById(manager_.getSelectedTaskId());
    std::wstring boundName = curTask
        ? (curTask->getSubjectTag() + L" · " + curTask->getTitle())
        : L"#自由自习 · 点击右侧列表选择考研任务";
    Gdiplus::Font taskSubFont(L"Microsoft YaHei UI", 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::StringFormat ellipsisLine;
    ellipsisLine.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    ellipsisLine.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    Gdiplus::SolidBrush subGray(Gdiplus::Color(255, 82, 82, 90));
    g.DrawString(boundName.c_str(), -1, &taskSubFont,
                 Gdiplus::RectF(dockX + 190.0f, dockY + 20.0f, dockW - 206.0f, 20.0f),
                 &ellipsisLine, &inkBlack);

    std::wstring statusSub = manager_.getTimer().getPhaseLabel() + L"  ·  当前场景加成 ×" +
                             std::to_wstring(activeScene.getFocusScoreMultiplier()).substr(0, 4);
    Gdiplus::Font tinyFont(L"Microsoft YaHei UI", 10.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    g.DrawString(statusSub.c_str(), -1, &tinyFont,
                 Gdiplus::RectF(dockX + 190.0f, dockY + 42.0f, dockW - 206.0f, 18.0f),
                 &ellipsisLine, &subGray);

    // 荧光绿进度条
    Gdiplus::RectF progTrack(dockX + 22.0f, dockY + 70.0f, dockW - 44.0f, 7.0f);
    Gdiplus::SolidBrush trackGray(Gdiplus::Color(255, 228, 228, 225));
    fillPill(g, trackGray, progTrack, 3.5f);
    float ratio = manager_.getTimer().getProgressRatio();
    if (ratio > 0.005f) {
        Gdiplus::SolidBrush neonFill(pal.stickerNeon);
        fillPill(g, neonFill, Gdiplus::RectF(progTrack.X, progTrack.Y, progTrack.Width * ratio, 7.0f), 3.5f);
    }

    // 舱内 4 个丝滑圆角控制胶囊：开始/暂停 | 完成本轮打卡 | 重置 | 轮播开关
    float btnY = dockY + 84.0f;
    Gdiplus::RectF bPlay(dockX + 22.0f, btnY, 114.0f, 28.0f);
    Gdiplus::RectF bFin(dockX + 144.0f, btnY, 112.0f, 28.0f);
    Gdiplus::RectF bRst(dockX + 264.0f, btnY, 68.0f, 28.0f);
    Gdiplus::RectF bAuto(dockX + 340.0f, btnY, dockW - 362.0f, 28.0f);

    hitZones_.push_back({ZONE_STAGE_START_PAUSE, bPlay});
    hitZones_.push_back({ZONE_STAGE_FINISH_NOW,  bFin});
    hitZones_.push_back({ZONE_STAGE_RESET,       bRst});
    hitZones_.push_back({ZONE_STAGE_AUTOGLIDE,   bAuto});

    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::SolidBrush neonBtnBr(pal.stickerNeon);
    Gdiplus::SolidBrush softBtnBr(Gdiplus::Color(255, 236, 236, 233));

    fillPill(g, manager_.getTimer().isRunning() ? neonBtnBr : inkBlack, bPlay, 14.0f);
    g.DrawString(manager_.getTimer().isRunning() ? L"⏸ 暂停专注" : L"▶ 开始专注",
                 -1, &smallBold, bPlay, &centerFmt,
                 manager_.getTimer().isRunning() ? &inkBlack : &whiteBr);

    fillPill(g, softBtnBr, bFin, 14.0f);
    g.DrawString(L"✓ 完成打卡", -1, &smallBold, bFin, &centerFmt, &inkBlack);

    fillPill(g, softBtnBr, bRst, 14.0f);
    g.DrawString(L"↺ 重置", -1, &smallBold, bRst, &centerFmt, &inkBlack);

    fillPill(g, autoCarouselDemo_ ? neonBtnBr : softBtnBr, bAuto, 14.0f);
    g.DrawString(autoCarouselDemo_ ? L"轮播:开" : L"轮播:锁", -1, &tinyFont, bAuto, &centerFmt, &inkBlack);

    // 7. 舞台底部宣言与荧光绿品牌徽标（完美致敬参考视频底部 "NO OVERDRAFT FEES. EVER." + 绿色方块 Cash App 标）
    float footY = stageRc.GetBottom() - 78.0f;
    Gdiplus::Font footSloganFont(L"Impact", 19.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    g.DrawString(activeScene.getBottomSlogan().c_str(), -1, &footSloganFont,
                 Gdiplus::RectF(stageRc.X, footY, stageRc.Width, 26.0f), &centerFmt, &inkBlack);

    // 绿色圆角小方块图标 + 自习室场景名与伴学寄语
    std::wstring brandLine = activeScene.getSceneName() + L"  ·  " + activeScene.getCompanionQuote();
    Gdiplus::RectF mBrand;
    g.MeasureString(brandLine.c_str(), -1, &smallBold, Gdiplus::PointF(0, 0), &mBrand);
    float totalFootW = 24.0f + 8.0f + mBrand.Width;
    float startFootX = stageRc.X + (stageRc.Width - totalFootW) * 0.5f;

    Gdiplus::RectF greenLogoRc(startFootX, footY + 32.0f, 22.0f, 22.0f);
    fillPill(g, neonBtnBr, greenLogoRc, 5.5f);
    g.DrawString(L"F", -1, &smallBold, greenLogoRc, &centerFmt, &whiteBr);

    g.DrawString(brandLine.c_str(), -1, &tinyFont,
                 Gdiplus::PointF(startFootX + 28.0f, footY + 35.0f), &inkBlack);

    // 右侧极细分隔线
    Gdiplus::Pen splitPen(Gdiplus::Color(255, 228, 228, 226), 1.0f);
    g.DrawLine(&splitPen, stageRc.GetRight() - 1.0f, 0.0f, stageRc.GetRight() - 1.0f, stageRc.GetBottom());

    g.Restore(clipSt);
}

void MainWindow::drawRightWhiteWorkspace(Gdiplus::Graphics& g, const Gdiplus::RectF& rightRc) {
    // 纯白极简工作台背景（还原参考视频右侧留白设计感）
    Gdiplus::SolidBrush pureWhite(Gdiplus::Color(255, 255, 255, 255));
    g.FillRectangle(&pureWhite, rightRc);

    const StudyScene& scene = manager_.getActiveScene();
    ScenePalette pal = scene.getPalette();

    float pad = 28.0f;
    float rx  = rightRc.X + pad;
    float rw  = (std::max)(260.0f, rightRc.Width - pad * 2.0f);

    Gdiplus::SolidBrush inkBlack(Gdiplus::Color(255, 17, 17, 19));
    Gdiplus::SolidBrush mutedGray(Gdiplus::Color(255, 108, 108, 115));
    Gdiplus::SolidBrush pillLightGray(Gdiplus::Color(255, 233, 233, 230));
    Gdiplus::SolidBrush pillHoverGray(Gdiplus::Color(255, 220, 220, 216));

    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    Gdiplus::Font bold13(L"Microsoft YaHei UI", 13.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font reg12(L"Microsoft YaHei UI", 12.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font bold11(L"Microsoft YaHei UI", 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

    // 1. 顶栏：致敬参考视频 "♡ 66   💬   ↑   •••        [红色保存按钮]" 布局！
    // 左侧：心形/番茄累计完成数 + 雨声白噪音胶囊 + 导出周报胶囊
    std::wstring pomoCountStr = L"♥ " + std::to_wstring(manager_.getConfig().totalPomodoroCount) + L" 番茄";
    g.DrawString(pomoCountStr.c_str(), -1, &bold13, Gdiplus::PointF(rx, 24.0f), &inkBlack);

    Gdiplus::RectF audioPill(rx + 92.0f, 18.0f, 98.0f, 34.0f);
    hitZones_.push_back({ZONE_TOP_AUDIO_BTN, audioPill});
    bool rainOn = audio_.isRainNoisePlaying();
    Gdiplus::SolidBrush neonBr(pal.stickerNeon);
    fillPill(g, rainOn ? neonBr : (hoveredZoneId_ == ZONE_TOP_AUDIO_BTN ? pillHoverGray : pillLightGray),
             audioPill, 17.0f);
    g.DrawString(rainOn ? L"🔊 雨声开启" : L"🔈 雨声静音", -1, &bold11, audioPill, &centerFmt, &inkBlack);

    Gdiplus::RectF exportPill(rx + 198.0f, 18.0f, 88.0f, 34.0f);
    hitZones_.push_back({ZONE_TOP_EXPORT_BTN, exportPill});
    fillPill(g, hoveredZoneId_ == ZONE_TOP_EXPORT_BTN ? pillHoverGray : pillLightGray, exportPill, 17.0f);
    g.DrawString(L"↑ 导出周报", -1, &bold11, exportPill, &centerFmt, &inkBlack);

    // 右上角高饱和亮红主行动胶囊按钮 (#E60023，对应参考视频右上角“保存”)
    Gdiplus::RectF redCtaRc(rx + rw - 104.0f, 16.0f, 104.0f, 38.0f);
    hitZones_.push_back({ZONE_TOP_RED_CTA, redCtaRc});
    Gdiplus::SolidBrush pinRed(Gdiplus::Color(255, 230, 0, 35));
    fillPill(g, pinRed, redCtaRc, 19.0f);
    g.DrawString(manager_.getTimer().isRunning() ? L"专注进行中" : L"立即专注",
                 -1, &bold13, redCtaRc, &centerFmt, &pureWhite);

    // 2. 通栏圆角浅灰胶囊条（精准复刻参考视频 y=72 处宽幅灰色圆角长按钮 "访问网站" 的视觉比例！）
    // 内置 4 个一键番茄时长切换档位：25m 经典 | 50m 刷题 | 90m 套卷 | 自定义...
    Gdiplus::RectF wideBarRc(rx, 72.0f, rw, 44.0f);
    fillPill(g, pillLightGray, wideBarRc, 22.0f);

    int curDur = manager_.getTimer().getFocusDurationMinutes();
    struct DurOpt { int zoneId; int mins; const wchar_t* label; };
    const DurOpt durs[4] = {
        {ZONE_DUR_25,     25, L"25m 经典番茄"},
        {ZONE_DUR_50,     50, L"50m 深度刷题"},
        {ZONE_DUR_90,     90, L"90m 真题模考"},
        {ZONE_DUR_CUSTOM, -1, L"自定义时长..."}
    };
    float segW = (rw - 8.0f) / 4.0f;
    for (int i = 0; i < 4; ++i) {
        Gdiplus::RectF segRc(rx + 4.0f + i * segW, 76.0f, segW - 2.0f, 36.0f);
        hitZones_.push_back({durs[i].zoneId, segRc});
        bool active = (durs[i].mins == curDur) ||
                      (durs[i].mins == -1 && curDur != 25 && curDur != 50 && curDur != 90);
        if (active) {
            fillPill(g, pureWhite, segRc, 18.0f);
            g.DrawString(durs[i].label, -1, &bold11, segRc, &centerFmt, &inkBlack);
        } else {
            if (hoveredZoneId_ == durs[i].zoneId) {
                fillPill(g, pillHoverGray, segRc, 18.0f);
            }
            g.DrawString(durs[i].label, -1, &reg12, segRc, &centerFmt, &mutedGray);
        }
    }

    // 3. 描述标题与 4 大自习室场景快速切换胶囊（点击即驱动左侧 3D 传送带丝滑轮播过去！）
    g.DrawString(L"自习室场景切换  ·  今日已专注 ", -1, &bold13, Gdiplus::PointF(rx, 132.0f), &inkBlack);
    std::wstring todayStat = std::to_wstring(manager_.getTodayFocusedMinutes()) + L" 分钟  |  累计能量 " +
                             std::to_wstring(manager_.getConfig().totalFocusPoints) + L" 分";
    g.DrawString(todayStat.c_str(), -1, &reg12, Gdiplus::PointF(rx + 195.0f, 133.0f), &mutedGray);

    const wchar_t* sceneNames[4] = {L"深夜考研室", L"雨夜图书馆", L"早咖自习舱", L"森林木屋"};
    float chipGap = 8.0f;
    float chipW   = (rw - chipGap * 3.0f) / 4.0f;
    for (int i = 0; i < 4; ++i) {
        Gdiplus::RectF scRc(rx + i * (chipW + chipGap), 160.0f, chipW, 32.0f);
        int zid = ZONE_SCENE_CHIP_0 + i;
        hitZones_.push_back({zid, scRc});
        bool isCur = (manager_.getActiveSceneIndex() == i);
        if (isCur) {
            fillPill(g, inkBlack, scRc, 16.0f);
            g.DrawString(sceneNames[i], -1, &bold11, scRc, &centerFmt, &pureWhite);
        } else {
            fillPill(g, hoveredZoneId_ == zid ? pillHoverGray : pillLightGray, scRc, 16.0f);
            g.DrawString(sceneNames[i], -1, &reg12, scRc, &centerFmt, &inkBlack);
        }
    }

    // 4. 蓝色 #话题标签群（精准还原参考视频右侧 "#ui #uidesign #webdesign..." 蓝色标签视觉语言！）
    // 点击任意考研科目 #标签，即可一键筛选下方任务并设为新建任务的默认科目
    g.DrawString(L"考研科目频道（点击 #标签 筛选任务或指定新增科目）：", -1, &reg12,
                 Gdiplus::PointF(rx, 206.0f), &mutedGray);

    struct TagLink { int id; const wchar_t* text; const wchar_t* filterVal; };
    const TagLink tagLinks[5] = {
        {ZONE_TAG_ALL,  L"#全部科目", L""},
        {ZONE_TAG_MATH, L"#考研数学", L"#考研数学"},
        {ZONE_TAG_ENG,  L"#考研英语", L"#考研英语"},
        {ZONE_TAG_POL,  L"#考研政治", L"#考研政治"},
        {ZONE_TAG_PRO,  L"#专业课",   L"#专业课"}
    };

    Gdiplus::Font tagFont(L"Microsoft YaHei UI", 12.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font tagRegFont(L"Microsoft YaHei UI", 12.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush tagBlueBr(pal.tagBlue);
    Gdiplus::SolidBrush tagActiveBg(Gdiplus::Color(255, 239, 246, 255));

    float tx = rx;
    for (const auto& tl : tagLinks) {
        Gdiplus::RectF m;
        g.MeasureString(tl.text, -1, &tagFont, Gdiplus::PointF(0, 0), &m);
        Gdiplus::RectF trc(tx, 230.0f, m.Width + 12.0f, 26.0f);
        hitZones_.push_back({tl.id, trc});

        bool isSelectedTag = (activeTagFilter_ == tl.filterVal);
        if (isSelectedTag) {
            fillPill(g, tagActiveBg, trc, 8.0f);
        }
        g.DrawString(tl.text, -1, isSelectedTag ? &tagFont : &tagRegFont, trc, &centerFmt, &tagBlueBr);
        tx += trc.Width + 6.0f;
    }

    // 5. 秒加任务圆角浅灰输入胶囊外壳（内部承载原生无边框 EDIT 控件 edtQuickTask_）
    std::wstring addHint = L"快速新建学习任务（当前归属科目 " + selectedQuickTag_ + L"）：";
    g.DrawString(addHint.c_str(), -1, &bold11, Gdiplus::PointF(rx, 270.0f), &inkBlack);

    Gdiplus::RectF inputShell(rx, 293.0f, rw, 40.0f);
    Gdiplus::SolidBrush inputShellBr(Gdiplus::Color(255, 241, 241, 238));
    fillPill(g, inputShellBr, inputShell, 20.0f);

    // 6. 列表标题（位于原生按钮组 y=344 与原生 ListView y=412 之间）
    std::wstring listHeader = showingHistoryMode_
        ? L"专注打卡历史流水（文件流持久化记录 history.dat）："
        : L"考研冲刺任务清单（单击列表绑定左侧番茄钟，支持多态结算）：";
    g.DrawString(listHeader.c_str(), -1, &bold11, Gdiplus::PointF(rx, 388.0f), &inkBlack);
}

void MainWindow::onMouseMove(int x, int y) {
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

    switch (hit) {
        case ZONE_STAGE_PREV:
            autoCarouselDemo_ = false;
            glideToScene(manager_.getActiveSceneIndex() - 1, -1);
            break;
        case ZONE_STAGE_NEXT:
            autoCarouselDemo_ = false;
            glideToScene(manager_.getActiveSceneIndex() + 1, 1);
            break;
        case ZONE_STAGE_START_PAUSE:
        case ZONE_TOP_RED_CTA:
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
            autoSlideCooldown_ = 1.2f;
            break;
        case ZONE_EXAM_COUNTDOWN:
            actionCustomExamDate();
            break;
        case ZONE_TOP_AUDIO_BTN:
            audio_.toggleRainNoise();
            break;
        case ZONE_TOP_EXPORT_BTN:
            actionExportCsv();
            break;
        case ZONE_DUR_25:
            manager_.applyCustomFocusMinutes(25);
            break;
        case ZONE_DUR_50:
            manager_.applyCustomFocusMinutes(50);
            break;
        case ZONE_DUR_90:
            manager_.applyCustomFocusMinutes(90);
            break;
        case ZONE_DUR_CUSTOM:
            actionCustomDuration();
            break;
        case ZONE_SCENE_CHIP_0:
        case ZONE_SCENE_CHIP_1:
        case ZONE_SCENE_CHIP_2:
        case ZONE_SCENE_CHIP_3:
            autoCarouselDemo_ = false;
            glideToScene(hit - ZONE_SCENE_CHIP_0, 0);
            break;
        case ZONE_TAG_ALL:
            activeTagFilter_ = L"";
            showingHistoryMode_ = false;
            refreshTaskListView();
            break;
        case ZONE_TAG_MATH:
            activeTagFilter_ = L"#考研数学";
            selectedQuickTag_ = L"#考研数学";
            showingHistoryMode_ = false;
            refreshTaskListView();
            break;
        case ZONE_TAG_ENG:
            activeTagFilter_ = L"#考研英语";
            selectedQuickTag_ = L"#考研英语";
            showingHistoryMode_ = false;
            refreshTaskListView();
            break;
        case ZONE_TAG_POL:
            activeTagFilter_ = L"#考研政治";
            selectedQuickTag_ = L"#考研政治";
            showingHistoryMode_ = false;
            refreshTaskListView();
            break;
        case ZONE_TAG_PRO:
            activeTagFilter_ = L"#专业课";
            selectedQuickTag_ = L"#专业课";
            showingHistoryMode_ = false;
            refreshTaskListView();
            break;
    }

    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::onListViewNotify(LPNMHDR nmhdr) {
    if (syncingList_ || showingHistoryMode_ || !nmhdr || nmhdr->idFrom != IDC_TASK_LISTVIEW) return;

    if (nmhdr->code == LVN_ITEMCHANGED) {
        auto* nmlv = reinterpret_cast<LPNMLISTVIEW>(nmhdr);
        if ((nmlv->uChanged & LVIF_STATE) && (nmlv->uNewState & LVIS_SELECTED)) {
            int taskId = static_cast<int>(nmlv->lParam);
            if (taskId > 0 && taskId != manager_.getSelectedTaskId()) {
                manager_.setSelectedTaskId(taskId);
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
        }
    } else if (nmhdr->code == NM_DBLCLK) {
        actionToggleTaskDone();
    }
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
        showingHistoryMode_ = false;
        refreshTaskListView();
        InvalidateRect(hwnd_, nullptr, FALSE);
    } catch (const FocusException& ex) {
        MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(),
                    L"非法输入异常拦截", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::actionCompleteCurrentPomodoro() {
    bool wasRain = audio_.isRainNoisePlaying();
    audio_.playCompletionChime();
    std::wstring msg = manager_.completeCurrentFocusSession(true);
    refreshTaskListView();
    InvalidateRect(hwnd_, nullptr, FALSE);
    MessageBoxW(hwnd_, msg.c_str(), L"专注打卡完成 · 多态结算报告", MB_OK | MB_ICONINFORMATION);
    if (wasRain) {
        audio_.setRainNoiseEnabled(true);
    }
}

void MainWindow::actionToggleTaskDone() {
    if (showingHistoryMode_) {
        showingHistoryMode_ = false;
        refreshTaskListView();
        return;
    }
    int id = manager_.getSelectedTaskId();
    if (id < 0) {
        MessageBoxW(hwnd_, L"请先在列表中点击选择一条考研任务！", L"提示", MB_OK | MB_ICONINFORMATION);
        return;
    }
    try {
        manager_.toggleTaskFinishedById(id);
        refreshTaskListView();
        InvalidateRect(hwnd_, nullptr, FALSE);
    } catch (const FocusException& ex) {
        MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(), L"异常提示", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::actionDeleteSelectedTask() {
    if (showingHistoryMode_) {
        MessageBoxW(hwnd_, L"当前处于历史流水只读视图，请先切回待办清单再删除任务。",
                    L"提示", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const StudyTask* sel = manager_.findTaskById(manager_.getSelectedTaskId());
    if (!sel) {
        MessageBoxW(hwnd_, L"请先选中一条要删除的任务！", L"提示", MB_OK | MB_ICONINFORMATION);
        return;
    }
    std::wstring ask = L"确定删除学习任务「" + sel->getTitle() + L"」吗？";
    if (MessageBoxW(hwnd_, ask.c_str(), L"确认删除", MB_YESNO | MB_ICONQUESTION) == IDYES) {
        try {
            manager_.deleteTaskById(sel->getId());
            refreshTaskListView();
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
        if (clean.empty()) {
            throw InvalidInputException("输入的分钟数不能为空！");
        }
        size_t idx = 0;
        int val = 0;
        try {
            val = std::stoi(clean, &idx);
        } catch (...) {
            throw InvalidInputException("输入包含非数字字符或数值溢出，请输入纯整数分钟！");
        }
        if (idx != clean.size()) {
            throw InvalidInputException("输入中包含非法非数字字符，请输入 1~240 的整数！");
        }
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
            showingHistoryMode_ = false;
            refreshTaskListView();
            InvalidateRect(hwnd_, nullptr, FALSE);
            MessageBoxW(hwnd_, L"外部考研任务文件流导入成功并已自动持久化！",
                        L"导入成功", MB_OK | MB_ICONINFORMATION);
        } catch (const FocusException& ex) {
            MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(),
                        L"文件流读取异常捕获", MB_OK | MB_ICONERROR);
        }
    }
}

void MainWindow::actionExportCsv() {
    wchar_t buf[MAX_PATH] = L"FocusFlow_考研专注打卡周报.csv";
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
            std::wstring tip = std::wstring(L"考研专注任务与历史打卡周报已通过 std::ofstream 导出至：\r\n") +
                               buf + L"\r\n（带 UTF-8 BOM 头，可直接用 Excel 打开）";
            MessageBoxW(hwnd_, tip.c_str(), L"导出周报成功", MB_OK | MB_ICONINFORMATION);
        } catch (const FocusException& ex) {
            MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(),
                        L"文件导出异常", MB_OK | MB_ICONERROR);
        }
    }
}

// ==================== 答辩现场 3 类核心异常一键演示 ====================

void MainWindow::demoInvalidInputException() {
    try {
        manager_.getTimer().setFocusDurationMinutes(-15);
    } catch (const FocusException& ex) {
        std::wstring msg = L"【实验要求 5：非法输入异常演示】\r\n\r\n" +
                           StringUtils::toWide(ex.what()) +
                           L"\r\n错误码: " + StringUtils::toWide(ex.getErrorCode()) +
                           L"\r\n\r\n说明：向 PomodoroTimer::setFocusDurationMinutes(-15) 传入非法负数时，"
                           L"主动抛出 InvalidInputException 并安全捕获恢复！";
        MessageBoxW(hwnd_, msg.c_str(), L"非法输入异常捕获演示", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::demoFileOpenException() {
    try {
        FileStorage::loadTasks("Z:/non_existent_drive/broken_tasks_archive.dat");
    } catch (const FocusException& ex) {
        std::wstring msg = L"【实验要求 5：文件打开失败异常演示】\r\n\r\n" +
                           StringUtils::toWide(ex.what()) +
                           L"\r\n错误码: " + StringUtils::toWide(ex.getErrorCode()) +
                           L"\r\n\r\n说明：std::ifstream 打开不存在的路径时抛出 FileStorageException，"
                           L"系统捕获后优雅提示，现有自习数据毫发无损！";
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
                           L"\r\n错误码: " + StringUtils::toWide(ex.getErrorCode()) +
                           L"\r\n\r\n说明：访问 StudyRoomManager::getTaskAt(999) 触发下标边界守卫，"
                           L"抛出 OutOfBoundsException 并安全恢复！";
        MessageBoxW(hwnd_, msg.c_str(), L"越界访问异常捕获演示", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::showAboutDialog() {
    std::wstring text =
        L"FocusFlow Studio · 沉浸式考研自习室与番茄钟专注系统\r\n"
        L"━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\r\n"
        L"【面向对象核心类设计（共 15 个职责清晰的类）】\r\n"
        L"• 场景继承多态族 (5个类)：StudyScene 抽象基类 → ExamDeskScene / RainyLibraryScene / AmberCafeScene / ForestBonsaiScene\r\n"
        L"• 任务继承多态族 (4个类)：StudyTask 抽象基类 → ExamSubjectTask / DailyHabitTask / MockPaperTask（含 static 计数与 friend 流重载）\r\n"
        L"• 核心业务与硬件合成 (4个类)：PomodoroTimer / StudyRoomManager / FileStorage(<fstream>) / AmbientAudio(程序化雨声合成)\r\n"
        L"• 异常与交互窗口 (6个类)：FocusException 及 3 个派生异常类 + MainWindow + InputDialog\r\n\r\n"
        L"快捷键提示：空格键 开始/暂停番茄钟  |  左右方向键 切换自习室场景  |  回车键 秒加任务";
    MessageBoxW(hwnd_, text.c_str(), L"关于系统面向对象架构", MB_OK | MB_ICONINFORMATION);
}

void MainWindow::onCommand(int cmdId) {
    switch (cmdId) {
        case IDC_BTN_ADD_TASK:
            actionQuickAddTask();
            break;
        case IDC_BTN_DONE_TASK:
            actionToggleTaskDone();
            break;
        case IDC_BTN_DEL_TASK:
            actionDeleteSelectedTask();
            break;
        case IDC_BTN_TOGGLE_VIEW:
            showingHistoryMode_ = !showingHistoryMode_;
            refreshTaskListView();
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;

        case IDM_FILE_IMPORT:
            actionImportTasks();
            break;
        case IDM_FILE_EXPORT_CSV:
            actionExportCsv();
            break;
        case IDM_FILE_SAVE:
            try {
                manager_.saveAll();
                MessageBoxW(hwnd_, L"考研任务、专注历史流水与自习室配置已全部通过文件流持久化至 data/ 目录！",
                            L"持久化保存成功", MB_OK | MB_ICONINFORMATION);
            } catch (const FocusException& ex) {
                MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(), L"保存错误", MB_OK | MB_ICONERROR);
            }
            break;
        case IDM_FILE_EXIT:
            SendMessageW(hwnd_, WM_CLOSE, 0, 0);
            break;

        case IDM_SCENE_0:
        case IDM_SCENE_1:
        case IDM_SCENE_2:
        case IDM_SCENE_3:
            autoCarouselDemo_ = false;
            glideToScene(cmdId - IDM_SCENE_0, 0);
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;
        case IDM_SCENE_AUTO_GLIDE:
            autoCarouselDemo_ = !autoCarouselDemo_;
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;
        case IDM_SCENE_RAIN_AUDIO:
            audio_.toggleRainNoise();
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;

        case IDM_TIMER_25:
            manager_.applyCustomFocusMinutes(25);
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;
        case IDM_TIMER_50:
            manager_.applyCustomFocusMinutes(50);
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;
        case IDM_TIMER_90:
            manager_.applyCustomFocusMinutes(90);
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;
        case IDM_TIMER_CUSTOM:
            actionCustomDuration();
            break;
        case IDM_TIMER_EXAM_DATE:
            actionCustomExamDate();
            break;

        case IDM_DEMO_EX_INPUT:
            demoInvalidInputException();
            break;
        case IDM_DEMO_EX_FILE:
            demoFileOpenException();
            break;
        case IDM_DEMO_EX_BOUNDS:
            demoOutOfBoundsException();
            break;
        case IDM_HELP_ABOUT:
            showAboutDialog();
            break;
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
            mmi->ptMinTrackSize.x = 960;
            mmi->ptMinTrackSize.y = 640;
            return 0;
        }

        case WM_TIMER:
            if (wParam == kTimerIdAnim60Fps) self->onAnimTick();
            else if (wParam == kTimerIdOneSec) self->onPomodoroSecondTick();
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

        case WM_CTLCOLOREDIT: {
            if (reinterpret_cast<HWND>(lParam) == self->edtQuickTask_) {
                HDC hdc = reinterpret_cast<HDC>(wParam);
                SetBkColor(hdc, RGB(241, 241, 238));
                SetTextColor(hdc, RGB(20, 20, 24));
                return reinterpret_cast<LRESULT>(self->hInputBgBrush_);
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
            self->onCommand(LOWORD(wParam));
            return 0;

        case WM_NOTIFY:
            self->onListViewNotify(reinterpret_cast<LPNMHDR>(lParam));
            return 0;

        case WM_CLOSE:
            KillTimer(hwnd, kTimerIdAnim60Fps);
            KillTimer(hwnd, kTimerIdOneSec);
            self->audio_.setRainNoiseEnabled(false);
            try {
                self->manager_.saveAll();
            } catch (...) {}
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace FocusFlow
