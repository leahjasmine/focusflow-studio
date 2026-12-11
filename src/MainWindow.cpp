#include "../include/MainWindow.h"
#include "../include/CollageArt.h"
#include "../include/Exceptions.h"
#include "../include/InputDialog.h"
#include "../include/StringUtils.h"
#include <commdlg.h>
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

    IDM_TIMER_25          = 4020,
    IDM_TIMER_50          = 4021,
    IDM_TIMER_90          = 4022,
    IDM_TIMER_CUSTOM      = 4023,
    IDM_TIMER_EXAM_DATE   = 4024,

    IDM_DEMO_EX_INPUT     = 4030,
    IDM_DEMO_EX_FILE      = 4031,
    IDM_DEMO_EX_BOUNDS    = 4032,

    IDM_HELP_ABOUT        = 4040,

    // 独立设置页内的原生子控件 ID
    IDC_QUICK_TASK_EDIT   = 4101,
    IDC_TASK_LISTVIEW     = 4102,
    IDC_BTN_ADD_TASK      = 4103,
    IDC_BTN_DONE_TASK     = 4104,
    IDC_BTN_DEL_TASK      = 4105,
    IDC_BTN_EXTRA_ACTION  = 4106
};

enum ZoneIds {
    // ===== 主界面 (HomeStage) 交互热区 =====
    ZONE_HOME_OPEN_SETTINGS = 5001, // 右上角「任务与设置中心」入口按钮
    ZONE_HOME_OPEN_PLAYLIST = 5002, // 一键进入设置页的木屋歌单 Tab
    ZONE_HOME_RAIN_TOGGLE   = 5003,
    ZONE_HOME_EXAM_PILL     = 5004,

    ZONE_STAGE_PREV         = 5010,
    ZONE_STAGE_NEXT         = 5011,
    ZONE_STAGE_HERO_CENTER  = 5012,
    ZONE_STAGE_START_PAUSE  = 5013,
    ZONE_STAGE_FINISH_NOW   = 5014,
    ZONE_STAGE_RESET        = 5015,
    ZONE_STAGE_AUTOGLIDE    = 5016,
    ZONE_STAGE_TASK_JUMP    = 5017, // 点击悬浮舱上的当前任务名直接跳去设置页选任务
    ZONE_STAGE_QUICK_25     = 5018,
    ZONE_STAGE_QUICK_50     = 5019,
    ZONE_STAGE_QUICK_90     = 5020,

    ZONE_CABIN_DOOR_BTN     = 5021,
    ZONE_MUSIC_PREV         = 5022,
    ZONE_MUSIC_PLAY_PAUSE   = 5023,
    ZONE_MUSIC_NEXT         = 5024,
    ZONE_MUSIC_IMPORT       = 5025,

    // 5 枚美式模切拼贴场景切换贴纸 Logo (5040..5044)
    ZONE_SCENE_LOGO_BASE    = 5040,

    // ===== 独立设置中心页 (SettingsHub) 交互热区 =====
    ZONE_SET_BACK_HOME      = 5101, // 左上角「‹ 返回沉浸主界面」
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

} // namespace

MainWindow::MainWindow(StudyRoomManager& manager)
    : manager_(manager),
      hwnd_(nullptr),
      edtQuickTask_(nullptr),
      listView_(nullptr),
      rowHeightImgList_(nullptr),
      btnAddTask_(nullptr),
      btnDoneTask_(nullptr),
      btnDelTask_(nullptr),
      btnExtraAction_(nullptr),
      hFontUi_(nullptr),
      hFontEdit_(nullptr),
      hInputBgBrush_(CreateSolidBrush(RGB(242, 242, 247))),
      currentPage_(AppPage::HomeStage),
      settingsTab_(SettingsTab::Tasks),
      pageTransition_(0.0f),
      animTimeSec_(0.0f),
      carouselCurrentPos_(static_cast<float>(manager.getActiveSceneIndex())),
      carouselTargetPos_(static_cast<float>(manager.getActiveSceneIndex())),
      autoCarouselDemo_(false),
      autoSlideCooldown_(3.2f),
      cabinDoorCurrent_(0.0f),
      cabinDoorTarget_(0.0f),
      activeTagFilter_(L""),
      selectedQuickTag_(L"#考研数学"),
      hoveredZoneId_(-1),
      syncingList_(false) {
    hFontUi_ = CreateFontW(-13, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
    hFontEdit_ = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");

    auto savedTracks = manager_.loadMusicPlaylist();
    if (!savedTracks.empty()) {
        musicPlayer_.setPlaylist(savedTracks);
    }
}

MainWindow::~MainWindow() {
    if (rowHeightImgList_) ImageList_Destroy(rowHeightImgList_);
    if (hFontUi_) DeleteObject(hFontUi_);
    if (hFontEdit_) DeleteObject(hFontEdit_);
    if (hInputBgBrush_) DeleteObject(hInputBgBrush_);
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
    AppendMenuW(hView, MF_STRING, IDM_VIEW_SETTINGS, L"打开任务与设置中心(&S)\tTab");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(hView), L"界面切换(&V)");

    HMENU hScene = CreatePopupMenu();
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_0,          L"1. 深夜考研室 (EXAM '26 软木板)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_1,          L"2. 雨夜图书馆 (FLOW 电光蓝波普)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_2,          L"3. 早咖自习舱 (CAFE 多巴胺野餐)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_3,          L"4. 绿植储物柜 (CLUB 校园铁皮柜)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_4_MAYDAY,   L"5. 五月天音乐屋 (MAYDAY 5525 · MojoFamily)");
    AppendMenuW(hScene, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_PUSH_DOOR,  L"推开/掩上 五月天小木屋木门(&D)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_AUTO_GLIDE, L"开启/锁定 舞台自动巡航轮播(&G)");
    AppendMenuW(hScene, MF_STRING, IDM_SCENE_RAIN_AUDIO, L"开启/关闭 窗外细雨白噪音(&R)");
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
    INITCOMMONCONTROLSEX icex = {};
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC  = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icex);

    const wchar_t* clsName = L"FocusFlowFullStageAppleWnd";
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
            if (msg.wParam == VK_ESCAPE && currentPage_ == AppPage::SettingsHub) {
                navigateToPage(AppPage::HomeStage);
                continue;
            }
            if (msg.wParam == VK_TAB && msg.hwnd != edtQuickTask_) {
                navigateToPage(currentPage_ == AppPage::HomeStage ? AppPage::SettingsHub : AppPage::HomeStage,
                               settingsTab_);
                continue;
            }
            if (currentPage_ == AppPage::HomeStage) {
                if (msg.wParam == VK_LEFT)  { autoCarouselDemo_ = false; glideToScene(manager_.getActiveSceneIndex() - 1, -1); continue; }
                if (msg.wParam == VK_RIGHT) { autoCarouselDemo_ = false; glideToScene(manager_.getActiveSceneIndex() + 1,  1); continue; }
                if (msg.wParam == VK_SPACE) {
                    if (manager_.getActiveScene().isMusicRelaxScene()) {
                        toggleCabinDoor();
                    } else {
                        autoCarouselDemo_ = false;
                        manager_.getTimer().toggleStartPause();
                    }
                    InvalidateRect(hwnd_, nullptr, FALSE);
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

    // 所有表单与列表子控件初始均为隐藏状态（不设置 WS_VISIBLE），仅在进入独立设置页时优雅呈现！
    edtQuickTask_ = CreateWindowExW(
        0, L"EDIT", L"",
        WS_CHILD | ES_AUTOHSCROLL,
        0, 0, 260, 22, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_QUICK_TASK_EDIT)), hInst, nullptr);
    SendMessageW(edtQuickTask_, WM_SETFONT, reinterpret_cast<WPARAM>(hFontEdit_), TRUE);
    SendMessageW(edtQuickTask_, 0x1501 /* EM_SETCUEBANNER */, TRUE,
                 reinterpret_cast<LPARAM>(L"输入考研任务按回车秒加（如：刷张宇1000题二重积分 / 每日背单词150个）..."));

    auto makeAppleBtn = [&](const wchar_t* label, int id) -> HWND {
        HWND b = CreateWindowExW(
            0, L"BUTTON", label,
            WS_CHILD | BS_OWNERDRAW,
            0, 0, 110, 36, hwnd,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hInst, nullptr);
        SendMessageW(b, WM_SETFONT, reinterpret_cast<WPARAM>(hFontUi_), TRUE);
        return b;
    };

    btnAddTask_     = makeAppleBtn(L"＋ 添加任务",     IDC_BTN_ADD_TASK);
    btnDoneTask_    = makeAppleBtn(L"✓ 标记完成",      IDC_BTN_DONE_TASK);
    btnDelTask_     = makeAppleBtn(L"删除选中项",      IDC_BTN_DEL_TASK);
    btnExtraAction_ = makeAppleBtn(L"＋ 导入本地MP3", IDC_BTN_EXTRA_ACTION);

    listView_ = CreateWindowExW(
        0, WC_LISTVIEWW, L"",
        WS_CHILD | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        0, 0, 600, 320, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_TASK_LISTVIEW)), hInst, nullptr);
    SendMessageW(listView_, WM_SETFONT, reinterpret_cast<WPARAM>(hFontUi_), TRUE);
    ListView_SetExtendedListViewStyle(
        listView_, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(listView_, RGB(255, 255, 255));
    ListView_SetTextBkColor(listView_, RGB(255, 255, 255));
    ListView_SetTextColor(listView_, RGB(27, 27, 38));

    rowHeightImgList_ = ImageList_Create(1, 34, ILC_COLOR32, 1, 1);
    ListView_SetImageList(listView_, rowHeightImgList_, LVSIL_SMALL);

    refreshListView();
    syncChildControlsVisibility();

    SetTimer(hwnd, kTimerAnim60Fps, 16, nullptr);
    SetTimer(hwnd, kTimerOneSec, 1000, nullptr);
}

void MainWindow::layoutControls(int clientW, int clientH) {
    if (!edtQuickTask_ || !listView_) return;

    // 独立设置页采用居中的 Apple 宽幅 Bento 容器（最大宽度 1040px）
    int containerW = (std::min)(1040, clientW - 64);
    if (containerW < 560) containerW = clientW - 32;
    int containerX = (clientW - containerW) / 2;

    int innerX = containerX + 26;
    int innerW = containerW - 52;

    // 任务快捷输入栏在 y=276 的圆角灰框内
    MoveWindow(edtQuickTask_, innerX + 18, 286, innerW - 36, 22, TRUE);

    // 4 个自绘圆角操作按钮排布在 y=328
    int btnY = 328;
    int gap  = 12;
    int bw   = (innerW - gap * 3) / 4;
    MoveWindow(btnAddTask_,     innerX + (bw + gap) * 0, btnY, bw, 36, TRUE);
    MoveWindow(btnDoneTask_,    innerX + (bw + gap) * 1, btnY, bw, 36, TRUE);
    MoveWindow(btnDelTask_,     innerX + (bw + gap) * 2, btnY, bw, 36, TRUE);
    MoveWindow(btnExtraAction_, innerX + (bw + gap) * 3, btnY, innerW - (bw + gap) * 3, 36, TRUE);

    // 宽敞的列表区从 y=402 延伸到底部卡片内边距
    int listY = 402;
    int listH = (std::max)(150, clientH - listY - 42);
    MoveWindow(listView_, innerX, listY, innerW, listH, TRUE);
}

void MainWindow::syncChildControlsVisibility() {
    if (!edtQuickTask_ || !listView_) return;
    // 仅当完全切入独立设置页 (pageTransition_ > 0.94f) 时显示原生输入框、按钮和列表，
    // 确保主界面 100% 是纯净丝滑的沉浸舞台，无任何右侧面板干扰！
    bool showInSettings = (currentPage_ == AppPage::SettingsHub && pageTransition_ > 0.94f);
    int cmd = showInSettings ? SW_SHOW : SW_HIDE;

    ShowWindow(edtQuickTask_,   cmd);
    ShowWindow(btnAddTask_,     cmd);
    ShowWindow(btnDoneTask_,    cmd);
    ShowWindow(btnDelTask_,     cmd);
    ShowWindow(btnExtraAction_, cmd);
    ShowWindow(listView_,       cmd);
}

void MainWindow::navigateToPage(AppPage targetPage, SettingsTab targetTab) {
    currentPage_ = targetPage;
    if (targetPage == AppPage::SettingsHub) {
        settingsTab_ = targetTab;
        refreshListView();
    }
    syncChildControlsVisibility();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::refreshListView() {
    if (!listView_) return;
    syncingList_ = true;
    SendMessageW(listView_, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(listView_);
    while (ListView_DeleteColumn(listView_, 0)) {}

    RECT lrc = {0, 0, 860, 300};
    GetClientRect(listView_, &lrc);
    int totalW = (std::max)(620, static_cast<int>(lrc.right - lrc.left) - 12);

    if (settingsTab_ == SettingsTab::Tasks) {
        SetWindowTextW(btnExtraAction_, L"导入外部任务");
        int c0 = 96, c1 = 120, c3 = 210;
        int c2 = (std::max)(220, totalW - c0 - c1 - c3);
        const wchar_t* names[4] = {L"当前状态", L"科目频道", L"考研冲刺学习任务（单击即可绑定回主界面番茄钟）", L"多态进度摘要"};
        const int widths[4]     = {c0, c1, c2, c3};
        for (int i = 0; i < 4; ++i) {
            LVCOLUMNW col = {};
            col.mask    = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
            col.pszText = const_cast<LPWSTR>(names[i]);
            col.cx      = widths[i];
            col.iSubItem= i;
            ListView_InsertColumn(listView_, i, &col);
        }

        auto visible = manager_.queryTasks(activeTagFilter_);
        int row = 0, selRow = -1;
        for (const StudyTask* t : visible) {
            std::wstring stStr = t->isFinished() ? L"✓ 已完成" :
                                 (t->getId() == manager_.getSelectedTaskId() ? L"● 当前绑定" : L"○ 待办");
            LVITEMW item = {};
            item.mask    = LVIF_TEXT | LVIF_PARAM;
            item.iItem   = row;
            item.pszText = const_cast<LPWSTR>(stStr.c_str());
            item.lParam  = static_cast<LPARAM>(t->getId());
            ListView_InsertItem(listView_, &item);

            ListView_SetItemText(listView_, row, 1, const_cast<LPWSTR>(t->getSubjectTag().c_str()));
            ListView_SetItemText(listView_, row, 2, const_cast<LPWSTR>(t->getTitle().c_str()));
            std::wstring prog = t->getProgressSummary();
            ListView_SetItemText(listView_, row, 3, const_cast<LPWSTR>(prog.c_str()));

            if (t->getId() == manager_.getSelectedTaskId()) selRow = row;
            ++row;
        }
        if (selRow >= 0) {
            ListView_SetItemState(listView_, selRow, LVIS_SELECTED | LVIS_FOCUSED,
                                  LVIS_SELECTED | LVIS_FOCUSED);
        }
    } else if (settingsTab_ == SettingsTab::Playlist) {
        SetWindowTextW(btnExtraAction_, L"＋ 导入本地MP3");
        int c0 = 110, c2 = 250;
        int c1 = (std::max)(240, totalW - c0 - c2);
        const wchar_t* names[3] = {L"播放状态", L"五月天小木屋歌单曲目（单击任意曲目立即播放）", L"专辑氛围 / 音频来源"};
        const int widths[3]     = {c0, c1, c2};
        for (int i = 0; i < 3; ++i) {
            LVCOLUMNW col = {};
            col.mask    = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
            col.pszText = const_cast<LPWSTR>(names[i]);
            col.cx      = widths[i];
            col.iSubItem= i;
            ListView_InsertColumn(listView_, i, &col);
        }
        const auto& tracks = musicPlayer_.getPlaylist();
        for (int i = 0; i < static_cast<int>(tracks.size()); ++i) {
            bool active = (i == musicPlayer_.getCurrentIndex());
            std::wstring st = (active && musicPlayer_.isPlaying()) ? L"♪ 播放中" : (active ? L"❚❚ 当前曲目" : L"○ 待播");
            LVITEMW item = {};
            item.mask    = LVIF_TEXT | LVIF_PARAM;
            item.iItem   = i;
            item.pszText = const_cast<LPWSTR>(st.c_str());
            item.lParam  = static_cast<LPARAM>(i);
            ListView_InsertItem(listView_, &item);
            ListView_SetItemText(listView_, i, 1, const_cast<LPWSTR>(tracks[static_cast<size_t>(i)].title.c_str()));
            ListView_SetItemText(listView_, i, 2, const_cast<LPWSTR>(tracks[static_cast<size_t>(i)].subtitle.c_str()));
            if (active) {
                ListView_SetItemState(listView_, i, LVIS_SELECTED | LVIS_FOCUSED,
                                      LVIS_SELECTED | LVIS_FOCUSED);
            }
        }
    } else {
        SetWindowTextW(btnExtraAction_, L"导出Excel周报");
        int c0 = 150, c1 = 150, c3 = 140;
        int c2 = (std::max)(200, totalW - c0 - c1 - c3);
        const wchar_t* names[4] = {L"完成时间", L"所在自习室场景", L"专注考研任务", L"专注时长 / 加成能量"};
        const int widths[4]     = {c0, c1, c2, c3};
        for (int i = 0; i < 4; ++i) {
            LVCOLUMNW col = {};
            col.mask    = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
            col.pszText = const_cast<LPWSTR>(names[i]);
            col.cx      = widths[i];
            col.iSubItem= i;
            ListView_InsertColumn(listView_, i, &col);
        }
        int row = 0;
        for (const auto& rec : manager_.getHistory()) {
            std::wstring rw = std::to_wstring(rec.durationMinutes) + L" 分钟 / +" + std::to_wstring(rec.earnedPoints) + L" 分";
            LVITEMW item = {};
            item.mask    = LVIF_TEXT | LVIF_PARAM;
            item.iItem   = row;
            item.pszText = const_cast<LPWSTR>(rec.finishedAt.c_str());
            item.lParam  = -1;
            ListView_InsertItem(listView_, &item);
            ListView_SetItemText(listView_, row, 1, const_cast<LPWSTR>(rec.sceneName.c_str()));
            ListView_SetItemText(listView_, row, 2, const_cast<LPWSTR>(rec.taskTitle.c_str()));
            ListView_SetItemText(listView_, row, 3, const_cast<LPWSTR>(rw.c_str()));
            ++row;
        }
    }

    SendMessageW(listView_, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(listView_, nullptr, TRUE);
    InvalidateRect(btnExtraAction_, nullptr, FALSE);
    syncingList_ = false;
}

void MainWindow::glideToScene(int sceneIndex, int directionHint) {
    int n = static_cast<int>(manager_.getSceneCount());
    if (n <= 0) return;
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
}

void MainWindow::toggleCabinDoor() {
    if (!manager_.getActiveScene().isMusicRelaxScene()) {
        glideToScene(4, 0);
        cabinDoorTarget_ = 1.0f;
        audio_.setRainNoiseEnabled(false);
        musicPlayer_.play();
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
}

void MainWindow::onAnimTick() {
    animTimeSec_ += 0.016f;

    // 页面水平转场弹簧插值 (0.0 = 全屏沉浸主界面, 1.0 = 独立设置中心页)
    float targetTrans = (currentPage_ == AppPage::SettingsHub) ? 1.0f : 0.0f;
    bool wasSettledInSettings = (pageTransition_ > 0.94f);
    float transDiff = targetTrans - pageTransition_;
    if (std::fabs(transDiff) > 0.003f) {
        pageTransition_ += transDiff * 0.22f;
    } else {
        pageTransition_ = targetTrans;
    }
    bool nowSettledInSettings = (pageTransition_ > 0.94f);
    if (wasSettledInSettings != nowSettledInSettings) {
        syncChildControlsVisibility();
    }

    // 舞台场景轮播缓动
    if (currentPage_ == AppPage::HomeStage && autoCarouselDemo_ &&
        !manager_.getTimer().isRunning() && cabinDoorTarget_ < 0.1f) {
        autoSlideCooldown_ -= 0.016f;
        if (autoSlideCooldown_ <= 0.0f) {
            glideToScene(manager_.getActiveSceneIndex() + 1, 1);
            autoSlideCooldown_ = 3.0f;
        }
    }

    float delta = carouselTargetPos_ - carouselCurrentPos_;
    if (std::fabs(delta) > 0.001f) {
        carouselCurrentPos_ += delta * 0.115f;
    } else {
        carouselCurrentPos_ = carouselTargetPos_;
    }

    // 五月天小木屋 3D 推门缓动
    float doorDelta = cabinDoorTarget_ - cabinDoorCurrent_;
    if (std::fabs(doorDelta) > 0.002f) {
        cabinDoorCurrent_ += doorDelta * 0.095f;
    } else {
        cabinDoorCurrent_ = cabinDoorTarget_;
    }

    // 在主界面或页面转场动画期间以 60FPS 刷新；在静态设置页仅按需刷新避免打扰输入框闪烁
    if (pageTransition_ < 0.995f) {
        InvalidateRect(hwnd_, nullptr, FALSE);
    }
}

void MainWindow::onPomodoroSecondTick() {
    bool finishedNow = manager_.getTimer().tickOneSecond();
    if (finishedNow) {
        bool wasMusic = musicPlayer_.isPlaying();
        bool wasRain  = audio_.isRainNoisePlaying();
        if (wasMusic) musicPlayer_.pause();
        audio_.playCompletionChime();

        std::wstring summary = manager_.completeCurrentFocusSession(false);
        refreshListView();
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

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
    HBITMAP oldBmp = static_cast<HBITMAP>(SelectObject(memDC, memBmp));

    {
        Gdiplus::Graphics g(memDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        Gdiplus::SolidBrush appleCanvas(Dopamine::AppleBg());
        g.FillRectangle(&appleCanvas, 0, 0, w, h);

        hitZones_.clear();

        // Apple iOS 推拉式平滑页面转场：主界面向左滑出，独立设置中心页从右滑入！
        float t = CollageArt::clamp01(pageTransition_);
        if (t < 0.995f) {
            drawFullImmersiveHome(g, w, h, -t * w * 0.35f);
        }
        if (t > 0.005f) {
            drawFullSettingsPage(g, w, h, (1.0f - t) * w);
        }
    }

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

// ============================================================================
// 页面一：100% 全屏纯净沉浸主界面 (HomeStage) —— 零右侧面板打扰！
// ============================================================================
void MainWindow::drawFullImmersiveHome(Gdiplus::Graphics& g, int w, int h, float slideOffsetX) {
    Gdiplus::RectF cardRc(14.0f + slideOffsetX, 12.0f,
                          static_cast<float>((std::max)(400, w - 28)),
                          static_cast<float>((std::max)(300, h - 24)));

    CollageArt::softShadow(g, cardRc, 28.0f, 16.0f, 56);

    Gdiplus::GraphicsState clipSt = g.Save();
    Gdiplus::GraphicsPath cardClip;
    CollageArt::addRoundRect(cardClip, cardRc, 28.0f);
    g.SetClip(&cardClip, Gdiplus::CombineModeIntersect);

    const StudyScene& activeScene = manager_.getActiveScene();
    ScenePalette pal = activeScene.getPalette();

    // 1. 全屏多巴胺色彩舞台渐变底
    Gdiplus::LinearGradientBrush bgGrad(
        Gdiplus::PointF(cardRc.X, cardRc.Y),
        Gdiplus::PointF(cardRc.X, cardRc.GetBottom()),
        CollageArt::lerp(pal.stageBaseBg, Gdiplus::Color(255, 255, 255, 255), 0.12f),
        CollageArt::darker(pal.stageBaseBg, 0.86f));
    g.FillRectangle(&bgGrad, cardRc);

    // 2. 多态环境拼贴纹理与粒子动效
    activeScene.renderAmbientMotion(g, cardRc, animTimeSec_);

    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::Font bold12(CollageArt::cjkFamily(), 12.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font bold11(CollageArt::cjkFamily(), 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush inkBr(Dopamine::Ink());
    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));

    // ==================== 3. 顶部苹果悬浮灵动顶栏 ====================
    // 左上角：累计番茄勋章 + 雨声开关胶囊
    Gdiplus::RectF leftStatPill(cardRc.X + 22.0f, cardRc.Y + 18.0f, 112.0f, 36.0f);
    Gdiplus::SolidBrush glassPill(Gdiplus::Color(225, 255, 255, 255));
    CollageArt::fillRound(g, glassPill, leftStatPill, 18.0f);
    CollageArt::icon(g, CollageArt::Icon::Tomato,
                     Gdiplus::RectF(leftStatPill.X + 12.0f, leftStatPill.Y + 8.0f, 20.0f, 20.0f),
                     Dopamine::Tomato(), 2.0f);
    std::wstring tomCount = std::to_wstring(manager_.getConfig().totalPomodoroCount) + L" 番茄";
    g.DrawString(tomCount.c_str(), -1, &bold12,
                 Gdiplus::RectF(leftStatPill.X + 30.0f, leftStatPill.Y, leftStatPill.Width - 36.0f, leftStatPill.Height),
                 &centerFmt, &inkBr);

    bool rainOn = audio_.isRainNoisePlaying();
    Gdiplus::RectF rainPill(leftStatPill.GetRight() + 10.0f, cardRc.Y + 18.0f, 106.0f, 36.0f);
    if (currentPage_ == AppPage::HomeStage) hitZones_.push_back({ZONE_HOME_RAIN_TOGGLE, rainPill});
    Gdiplus::SolidBrush rainBg(rainOn ? Dopamine::Lime() : Gdiplus::Color(220, 255, 255, 255));
    CollageArt::fillRound(g, rainBg, rainPill, 18.0f);
    CollageArt::icon(g, rainOn ? CollageArt::Icon::Speaker : CollageArt::Icon::SpeakerMute,
                     Gdiplus::RectF(rainPill.X + 12.0f, rainPill.Y + 9.0f, 18.0f, 18.0f), Dopamine::Ink(), 2.0f);
    g.DrawString(rainOn ? L"雨声开启" : L"雨声静音", -1, &bold11,
                 Gdiplus::RectF(rainPill.X + 28.0f, rainPill.Y, rainPill.Width - 32.0f, rainPill.Height),
                 &centerFmt, &inkBr);

    // 正上方居中：考研冲刺倒计时胶囊
    int daysLeft = manager_.getDaysUntilExam();
    std::wstring examStr = L"距考研 (" + manager_.getConfig().examDate + L") 冲刺 " +
                           std::to_wstring(daysLeft) + L" 天";
    Gdiplus::RectF examPill(cardRc.X + cardRc.Width * 0.5f - 140.0f, cardRc.Y + 18.0f, 280.0f, 36.0f);
    if (currentPage_ == AppPage::HomeStage) hitZones_.push_back({ZONE_HOME_EXAM_PILL, examPill});
    CollageArt::fillRound(g, glassPill, examPill, 18.0f);
    CollageArt::icon(g, CollageArt::Icon::Calendar,
                     Gdiplus::RectF(examPill.X + 14.0f, examPill.Y + 9.0f, 18.0f, 18.0f), Dopamine::Tomato(), 2.0f);
    g.DrawString(examStr.c_str(), -1, &bold11,
                 Gdiplus::RectF(examPill.X + 30.0f, examPill.Y, examPill.Width - 38.0f, examPill.Height),
                 &centerFmt, &inkBr);

    // 【核心入口】右上角醒目精致的 Apple 毛玻璃胶囊按钮：「任务与设置中心 ›」
    Gdiplus::RectF settingsEntryBtn(cardRc.GetRight() - 186.0f, cardRc.Y + 16.0f, 164.0f, 40.0f);
    if (currentPage_ == AppPage::HomeStage) hitZones_.push_back({ZONE_HOME_OPEN_SETTINGS, settingsEntryBtn});
    bool hovSet = (hoveredZoneId_ == ZONE_HOME_OPEN_SETTINGS);
    CollageArt::softShadow(g, settingsEntryBtn, 20.0f, 8.0f, 52);
    Gdiplus::SolidBrush entryBg(hovSet ? Dopamine::Sunny() : Gdiplus::Color(246, 255, 255, 255));
    CollageArt::fillRound(g, entryBg, settingsEntryBtn, 20.0f);
    Gdiplus::Pen entryRim(Dopamine::Ink(), 2.0f);
    CollageArt::strokeRound(g, entryRim, settingsEntryBtn, 20.0f);

    CollageArt::icon(g, CollageArt::Icon::List,
                     Gdiplus::RectF(settingsEntryBtn.X + 14.0f, settingsEntryBtn.Y + 11.0f, 18.0f, 18.0f),
                     Dopamine::Ink(), 2.1f);
    g.DrawString(L"任务与设置  ›", -1, &bold12,
                 Gdiplus::RectF(settingsEntryBtn.X + 30.0f, settingsEntryBtn.Y, settingsEntryBtn.Width - 36.0f, settingsEntryBtn.Height),
                 &centerFmt, &inkBr);

    // ==================== 4. 宽银幕美式气泡贴纸大标题 & 5场景水平轮播主视觉 ====================
    CollageArt::bubbleText(g, activeScene.getPosterLine1(), CollageArt::bubbleFamily(),
                           Gdiplus::FontStyleBold, 52.0f,
                           Gdiplus::PointF(cardRc.X + cardRc.Width * 0.5f, cardRc.Y + 90.0f), -2.2f,
                           pal.secondaryPop, Gdiplus::Color(255, 255, 255, 255), 7.5f,
                           Dopamine::Ink(210), Gdiplus::PointF(4.0f, 5.0f), cardRc.Width - 160.0f);
    CollageArt::bubbleText(g, activeScene.getPosterLine2(), CollageArt::bubbleFamily(),
                           Gdiplus::FontStyleBold, 48.0f,
                           Gdiplus::PointF(cardRc.X + cardRc.Width * 0.5f, cardRc.Y + 144.0f), 1.8f,
                           Gdiplus::Color(255, 255, 255, 255), Dopamine::Ink(), 6.5f,
                           pal.primaryPop, Gdiplus::PointF(4.0f, 5.0f), cardRc.Width - 160.0f);

    // 宽画幅水平传送带（自适应计算标题与底部拼贴坞之间的黄金居中空间，任何分辨率均绝不重叠）
    int sceneCount = static_cast<int>(manager_.getSceneCount());
    float stripY   = cardRc.GetBottom() - 206.0f;
    float availTop = cardRc.Y + 178.0f;
    float availBot = stripY - 12.0f;
    float availH   = (std::max)(160.0f, availBot - availTop);
    float heroCenterY   = availTop + availH * 0.48f;
    float baseHeroScale = (std::min)(1.18f, (std::max)(0.68f, availH / 285.0f));
    float spacing       = cardRc.Width * 0.45f;

    for (int i = 0; i < sceneCount; ++i) {
        float rel = static_cast<float>(i) - std::fmod(carouselCurrentPos_, static_cast<float>(sceneCount));
        while (rel > sceneCount * 0.5f)  rel -= static_cast<float>(sceneCount);
        while (rel < -sceneCount * 0.5f) rel += static_cast<float>(sceneCount);
        if (std::fabs(rel) > 1.35f) continue;

        float itemX = cardRc.X + cardRc.Width * 0.5f + rel * spacing;
        float itemScale = baseHeroScale * (1.0f - 0.22f * (std::min)(1.0f, std::fabs(rel)));
        const StudyScene& sc = manager_.getSceneAt(static_cast<size_t>(i));
        float doorVal = sc.isMusicRelaxScene() ? cabinDoorCurrent_ : 0.0f;
        sc.renderHeroTotem(g, itemX, heroCenterY, itemScale, animTimeSec_,
                           doorVal, musicPlayer_.isPlaying());
    }

    if (currentPage_ == AppPage::HomeStage && activeScene.isMusicRelaxScene()) {
        Gdiplus::RectF cabinHit(cardRc.X + cardRc.Width * 0.5f - 175.0f,
                                heroCenterY - 140.0f, 350.0f, 285.0f);
        hitZones_.push_back({ZONE_STAGE_HERO_CENTER, cabinHit});
    }

    // 左右毛玻璃圆形箭头
    Gdiplus::RectF prevRc(cardRc.X + 26.0f, heroCenterY - 24.0f, 48.0f, 48.0f);
    Gdiplus::RectF nextRc(cardRc.GetRight() - 74.0f, heroCenterY - 24.0f, 48.0f, 48.0f);
    if (currentPage_ == AppPage::HomeStage) {
        hitZones_.push_back({ZONE_STAGE_PREV, prevRc});
        hitZones_.push_back({ZONE_STAGE_NEXT, nextRc});
    }
    Gdiplus::SolidBrush navBr1(Gdiplus::Color(hoveredZoneId_ == ZONE_STAGE_PREV ? 250 : 205, 255, 255, 255));
    Gdiplus::SolidBrush navBr2(Gdiplus::Color(hoveredZoneId_ == ZONE_STAGE_NEXT ? 250 : 205, 255, 255, 255));
    g.FillEllipse(&navBr1, prevRc);
    g.FillEllipse(&navBr2, nextRc);
    CollageArt::icon(g, CollageArt::Icon::ChevronLeft,
                     Gdiplus::RectF(prevRc.X + 12.0f, prevRc.Y + 12.0f, 24.0f, 24.0f), Dopamine::Ink(), 2.4f);
    CollageArt::icon(g, CollageArt::Icon::ChevronRight,
                     Gdiplus::RectF(nextRc.X + 12.0f, nextRc.Y + 12.0f, 24.0f, 24.0f), Dopamine::Ink(), 2.4f);

    // ==================== 5. 居中悬浮的 5 枚美式拼贴场景切换贴纸坞 ====================
    float stripW = (std::min)(610.0f, cardRc.Width - 80.0f);
    float stripX = cardRc.X + (cardRc.Width - stripW) * 0.5f;
    float gapS   = 12.0f;
    float logoW  = (stripW - gapS * (sceneCount - 1)) / static_cast<float>(sceneCount);
    for (int i = 0; i < sceneCount; ++i) {
        Gdiplus::RectF bRc(stripX + i * (logoW + gapS), stripY, logoW, 66.0f);
        int zid = ZONE_SCENE_LOGO_BASE + i;
        if (currentPage_ == AppPage::HomeStage) hitZones_.push_back({zid, bRc});
        bool isAct = (manager_.getActiveSceneIndex() == i);
        bool isHov = (hoveredZoneId_ == zid);
        manager_.getSceneAt(static_cast<size_t>(i)).renderCollageLogo(g, bRc, isAct, isHov, animTimeSec_);
    }

    // ==================== 6. 底部居中 Apple 毛玻璃悬浮控制舱 ====================
    float dockW = (std::min)(650.0f, cardRc.Width - 60.0f);
    float dockX = cardRc.X + (cardRc.Width - dockW) * 0.5f;
    float dockY = cardRc.GetBottom() - 128.0f;
    Gdiplus::RectF dockRc(dockX, dockY, dockW, 112.0f);

    if (activeScene.isMusicRelaxScene()) {
        drawHomeCabinMusicDock(g, dockRc);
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
    CollageArt::frostedCard(g, dockRc, 26.0f, 238);

    Gdiplus::SolidBrush inkBr(Dopamine::Ink());
    Gdiplus::SolidBrush grayBr(Dopamine::AppleGray());
    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::StringFormat noWrap;
    noWrap.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    noWrap.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    // 左侧大号倒计时
    std::wstring mmss = manager_.getTimer().formatRemainingMMSS();
    Gdiplus::Font clockFont(CollageArt::displayFamily(), 42.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    g.DrawString(mmss.c_str(), -1, &clockFont,
                 Gdiplus::RectF(dockRc.X + 22.0f, dockRc.Y + 8.0f, 165.0f, 54.0f), nullptr, &inkBr);

    // 中部：当前绑定考研任务（点击直接跳转到独立设置页切换任务！）
    const StudyTask* curTask = manager_.findTaskById(manager_.getSelectedTaskId());
    std::wstring taskText = curTask
        ? (curTask->getSubjectTag() + L" · " + curTask->getTitle() + L"  ›")
        : L"点击此处选择或新建考研冲刺任务  ›";
    Gdiplus::RectF taskJumpRc(dockRc.X + 188.0f, dockRc.Y + 12.0f, dockRc.Width - 360.0f, 26.0f);
    if (currentPage_ == AppPage::HomeStage) hitZones_.push_back({ZONE_STAGE_TASK_JUMP, taskJumpRc});

    Gdiplus::Font titleFont(CollageArt::cjkFamily(), 12.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    g.DrawString(taskText.c_str(), -1, &titleFont, taskJumpRc, &noWrap, &inkBr);

    std::wstring subLine = manager_.getTimer().getPhaseLabel() + L" · " +
                           manager_.getActiveScene().getSceneName() + L" 加成 ×" +
                           std::to_wstring(manager_.getActiveScene().getFocusScoreMultiplier()).substr(0, 4);
    Gdiplus::Font subFont(CollageArt::cjkFamily(), 11.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    g.DrawString(subLine.c_str(), -1, &subFont,
                 Gdiplus::RectF(dockRc.X + 188.0f, dockRc.Y + 38.0f, dockRc.Width - 360.0f, 18.0f),
                 &noWrap, &grayBr);

    // 右上角轻量时长速切小胶囊 (25m / 50m / 90m)
    int curDur = manager_.getTimer().getFocusDurationMinutes();
    const int qMins[3] = {25, 50, 90};
    const int qZones[3] = {ZONE_STAGE_QUICK_25, ZONE_STAGE_QUICK_50, ZONE_STAGE_QUICK_90};
    const wchar_t* qLabels[3] = {L"25m", L"50m", L"90m"};
    Gdiplus::Font tinyBold(CollageArt::cjkFamily(), 10.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    for (int i = 0; i < 3; ++i) {
        Gdiplus::RectF qRc(dockRc.GetRight() - 160.0f + i * 48.0f, dockRc.Y + 15.0f, 44.0f, 24.0f);
        if (currentPage_ == AppPage::HomeStage) hitZones_.push_back({qZones[i], qRc});
        bool act = (curDur == qMins[i]);
        Gdiplus::SolidBrush qBg(act ? Dopamine::Ink() : Gdiplus::Color(255, 236, 236, 242));
        CollageArt::fillRound(g, qBg, qRc, 12.0f);
        g.DrawString(qLabels[i], -1, &tinyBold, qRc, &centerFmt, act ? &whiteBr : &inkBr);
    }

    // 进度细条
    Gdiplus::RectF trackRc(dockRc.X + 22.0f, dockRc.Y + 62.0f, dockRc.Width - 44.0f, 6.0f);
    Gdiplus::SolidBrush trackBr(Gdiplus::Color(255, 228, 228, 234));
    CollageArt::fillRound(g, trackBr, trackRc, 3.0f);
    float ratio = manager_.getTimer().getProgressRatio();
    if (ratio > 0.005f) {
        Gdiplus::SolidBrush progBr(pal.primaryPop);
        CollageArt::fillRound(g, progBr,
                              Gdiplus::RectF(trackRc.X, trackRc.Y, trackRc.Width * ratio, 6.0f), 3.0f);
    }

    // 下排动作胶囊按钮
    float by = dockRc.Y + 74.0f;
    Gdiplus::RectF bPlay(dockRc.X + 22.0f, by, 152.0f, 29.0f);
    Gdiplus::RectF bFin(dockRc.X + 184.0f, by, 134.0f, 29.0f);
    Gdiplus::RectF bRst(dockRc.X + 328.0f, by, 92.0f, 29.0f);
    Gdiplus::RectF bAuto(dockRc.X + 430.0f, by, dockRc.Width - 452.0f, 29.0f);

    if (currentPage_ == AppPage::HomeStage) {
        hitZones_.push_back({ZONE_STAGE_START_PAUSE, bPlay});
        hitZones_.push_back({ZONE_STAGE_FINISH_NOW,  bFin});
        hitZones_.push_back({ZONE_STAGE_RESET,       bRst});
        hitZones_.push_back({ZONE_STAGE_AUTOGLIDE,   bAuto});
    }

    bool running = manager_.getTimer().isRunning();
    Gdiplus::SolidBrush playBg(running ? Dopamine::Tomato() : Dopamine::Cobalt());
    CollageArt::fillRound(g, playBg, bPlay, 14.5f);
    Gdiplus::Font btnFont(CollageArt::cjkFamily(), 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    g.DrawString(running ? L"❚❚ 暂停专注" : L"▶ 开始专注", -1, &btnFont, bPlay, &centerFmt, &whiteBr);

    Gdiplus::SolidBrush softGray(Gdiplus::Color(255, 238, 238, 243));
    CollageArt::fillRound(g, softGray, bFin, 14.5f);
    g.DrawString(L"✓ 完成本轮打卡", -1, &btnFont, bFin, &centerFmt, &inkBr);

    CollageArt::fillRound(g, softGray, bRst, 14.5f);
    g.DrawString(L"重置", -1, &btnFont, bRst, &centerFmt, &inkBr);

    Gdiplus::SolidBrush autoBg(autoCarouselDemo_ ? Dopamine::Sunny() : Gdiplus::Color(255, 238, 238, 243));
    CollageArt::fillRound(g, autoBg, bAuto, 14.5f);
    g.DrawString(autoCarouselDemo_ ? L"自动轮播: 开启" : L"自动轮播: 锁定", -1, &btnFont, bAuto, &centerFmt, &inkBr);
}

void MainWindow::drawHomeCabinMusicDock(Gdiplus::Graphics& g, const Gdiplus::RectF& dockRc) {
    CollageArt::frostedCard(g, dockRc, 26.0f, 242);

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

    Gdiplus::RectF coverRc(dockRc.X + 20.0f, dockRc.Y + 13.0f, 46.0f, 46.0f);
    Gdiplus::LinearGradientBrush covBr(
        Gdiplus::PointF(coverRc.X, coverRc.Y), Gdiplus::PointF(coverRc.GetRight(), coverRc.GetBottom()),
        Dopamine::Cobalt(), Dopamine::Pink());
    CollageArt::fillRound(g, covBr, coverRc, 12.0f);
    CollageArt::icon(g, CollageArt::Icon::Note,
                     Gdiplus::RectF(coverRc.X + 10.0f, coverRc.Y + 10.0f, 26.0f, 26.0f),
                     Gdiplus::Color(255, 255, 255, 255), 2.1f);

    std::wstring trackTitle = !doorOpened
        ? L"五月天 · MojoFamily 森林音乐小木屋"
        : (cur ? cur->title : L"选择一首曲目开始放松");
    std::wstring trackSub = !doorOpened
        ? L"点击上方小木屋大门或下方「推门进屋听歌」，进去听首五月天放松一下吧！"
        : (cur ? (cur->subtitle + (musicPlayer_.isPlaying() ? L"  ·  ♪ 正在播放" : L"  ·  已暂停")) : L"");

    Gdiplus::Font tFont(CollageArt::cjkFamily(), 13.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font sFont(CollageArt::cjkFamily(), 11.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    g.DrawString(trackTitle.c_str(), -1, &tFont,
                 Gdiplus::RectF(dockRc.X + 78.0f, dockRc.Y + 14.0f, dockRc.Width - 96.0f, 22.0f),
                 &noWrap, &inkBr);
    g.DrawString(trackSub.c_str(), -1, &sFont,
                 Gdiplus::RectF(dockRc.X + 78.0f, dockRc.Y + 38.0f, dockRc.Width - 96.0f, 18.0f),
                 &noWrap, &grayBr);

    float by = dockRc.Y + 70.0f;
    Gdiplus::RectF bDoor(dockRc.X + 20.0f, by, 142.0f, 31.0f);
    Gdiplus::RectF bPrev(dockRc.X + 172.0f, by, 48.0f, 31.0f);
    Gdiplus::RectF bPlay(dockRc.X + 226.0f, by, 108.0f, 31.0f);
    Gdiplus::RectF bNext(dockRc.X + 340.0f, by, 48.0f, 31.0f);
    Gdiplus::RectF bImp(dockRc.X + 398.0f, by, 114.0f, 31.0f);
    Gdiplus::RectF bList(dockRc.X + 520.0f, by, dockRc.Width - 540.0f, 31.0f);

    if (currentPage_ == AppPage::HomeStage) {
        hitZones_.push_back({ZONE_CABIN_DOOR_BTN,     bDoor});
        hitZones_.push_back({ZONE_MUSIC_PREV,         bPrev});
        hitZones_.push_back({ZONE_MUSIC_PLAY_PAUSE,   bPlay});
        hitZones_.push_back({ZONE_MUSIC_NEXT,         bNext});
        hitZones_.push_back({ZONE_MUSIC_IMPORT,       bImp});
        hitZones_.push_back({ZONE_HOME_OPEN_PLAYLIST, bList});
    }

    Gdiplus::Font btnFont(CollageArt::cjkFamily(), 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

    Gdiplus::SolidBrush doorBg(doorOpened ? Dopamine::Sunny() : Dopamine::Orange());
    CollageArt::fillRound(g, doorBg, bDoor, 15.5f);
    g.DrawString(doorOpened ? L"掩上木门" : L"推门进屋听歌", -1, &btnFont, bDoor, &centerFmt,
                 doorOpened ? &inkBr : &whiteBr);

    Gdiplus::SolidBrush softPill(Gdiplus::Color(255, 236, 236, 242));
    CollageArt::fillRound(g, softPill, bPrev, 15.5f);
    CollageArt::icon(g, CollageArt::Icon::Prev,
                     Gdiplus::RectF(bPrev.X + 15.0f, bPrev.Y + 6.5f, 18.0f, 18.0f), Dopamine::Ink(), 1.8f);

    Gdiplus::SolidBrush playBg(musicPlayer_.isPlaying() ? Dopamine::Pink() : Dopamine::Cobalt());
    CollageArt::fillRound(g, playBg, bPlay, 15.5f);
    g.DrawString(musicPlayer_.isPlaying() ? L"❚❚ 暂停" : L"▶ 播放", -1, &btnFont, bPlay, &centerFmt, &whiteBr);

    CollageArt::fillRound(g, softPill, bNext, 15.5f);
    CollageArt::icon(g, CollageArt::Icon::Next,
                     Gdiplus::RectF(bNext.X + 15.0f, bNext.Y + 6.5f, 18.0f, 18.0f), Dopamine::Ink(), 1.8f);

    Gdiplus::SolidBrush impBg(Gdiplus::Color(255, 232, 240, 254));
    CollageArt::fillRound(g, impBg, bImp, 15.5f);
    Gdiplus::SolidBrush cobaltText(Dopamine::Cobalt());
    g.DrawString(L"＋ 导入MP3", -1, &btnFont, bImp, &centerFmt, &cobaltText);

    CollageArt::fillRound(g, softPill, bList, 15.5f);
    g.DrawString(L"歌单管理 ›", -1, &btnFont, bList, &centerFmt, &inkBr);
}

// ============================================================================
// 页面二：Apple 系统设置风独立任务、歌单与控制中心界面 (SettingsHub)
// ============================================================================
void MainWindow::drawFullSettingsPage(Gdiplus::Graphics& g, int w, int h, float slideOffsetX) {
    Gdiplus::SolidBrush pageBg(Dopamine::AppleBg());
    g.FillRectangle(&pageBg, slideOffsetX, 0.0f, static_cast<float>(w), static_cast<float>(h));

    float containerW = static_cast<float>((std::min)(1040, w - 64));
    if (containerW < 560.0f) containerW = static_cast<float>(w - 32);
    float cx = (w - containerW) * 0.5f + slideOffsetX;

    Gdiplus::SolidBrush whiteCard(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::SolidBrush inkBr(Dopamine::Ink());
    Gdiplus::SolidBrush grayBr(Dopamine::AppleGray());
    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    Gdiplus::Font bold14(CollageArt::cjkFamily(), 13.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font bold12(CollageArt::cjkFamily(), 12.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font bold11(CollageArt::cjkFamily(), 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font reg11(CollageArt::cjkFamily(), 11.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

    // ==================== 1. 顶部 Apple 导航返回栏 ====================
    Gdiplus::RectF backBtn(cx, 20.0f, 168.0f, 40.0f);
    if (currentPage_ == AppPage::SettingsHub) hitZones_.push_back({ZONE_SET_BACK_HOME, backBtn});
    Gdiplus::SolidBrush backBg(hoveredZoneId_ == ZONE_SET_BACK_HOME
        ? CollageArt::darker(Dopamine::Cobalt(), 0.88f) : Dopamine::Ink());
    CollageArt::softShadow(g, backBtn, 20.0f, 6.0f, 36);
    CollageArt::fillRound(g, backBg, backBtn, 20.0f);
    g.DrawString(L"‹  返回沉浸主界面", -1, &bold12, backBtn, &centerFmt, &whiteCard);

    // 居中三栏式 Apple Segmented Tab
    Gdiplus::RectF tabTrack(cx + containerW * 0.5f - 220.0f, 20.0f, 440.0f, 40.0f);
    Gdiplus::SolidBrush trackBr(Gdiplus::Color(255, 229, 229, 235));
    CollageArt::fillRound(g, trackBr, tabTrack, 14.0f);

    struct TabDef { int zid; SettingsTab tab; const wchar_t* title; };
    const TabDef tabs[3] = {
        {ZONE_SET_TAB_TASKS,    SettingsTab::Tasks,    L"考研冲刺任务"},
        {ZONE_SET_TAB_PLAYLIST, SettingsTab::Playlist, L"五月天木屋歌单"},
        {ZONE_SET_TAB_HISTORY,  SettingsTab::History,  L"专注打卡流水"}
    };
    float tw = (tabTrack.Width - 8.0f) / 3.0f;
    for (int i = 0; i < 3; ++i) {
        Gdiplus::RectF tRc(tabTrack.X + 4.0f + i * tw, tabTrack.Y + 4.0f, tw - 1.0f, 32.0f);
        if (currentPage_ == AppPage::SettingsHub) hitZones_.push_back({tabs[i].zid, tRc});
        bool act = (settingsTab_ == tabs[i].tab);
        if (act) {
            CollageArt::softShadow(g, tRc, 10.0f, 4.0f, 28);
            CollageArt::fillRound(g, whiteCard, tRc, 10.0f);
            g.DrawString(tabs[i].title, -1, &bold12, tRc, &centerFmt, &inkBr);
        } else {
            g.DrawString(tabs[i].title, -1, &reg11, tRc, &centerFmt, &grayBr);
        }
    }

    // 右上角累计专注能量摘要
    std::wstring statStr = L"今日专注 " + std::to_wstring(manager_.getTodayFocusedMinutes()) +
                           L"m  ·  能量 " + std::to_wstring(manager_.getConfig().totalFocusPoints);
    Gdiplus::StringFormat rightFmt;
    rightFmt.SetAlignment(Gdiplus::StringAlignmentFar);
    rightFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    g.DrawString(statStr.c_str(), -1, &bold11,
                 Gdiplus::RectF(tabTrack.GetRight() + 10.0f, 20.0f,
                                cx + containerW - tabTrack.GetRight() - 12.0f, 40.0f),
                 &rightFmt, &grayBr);

    // ==================== 2. 番茄钟与环境偏好设置卡片 (y = 76..182) ====================
    Gdiplus::RectF prefCard(cx, 76.0f, containerW, 106.0f);
    CollageArt::softShadow(g, prefCard, 22.0f, 10.0f, 28);
    CollageArt::fillRound(g, whiteCard, prefCard, 22.0f);

    g.DrawString(L"番茄钟时长、考研目标日与环境音效设置", -1, &bold12,
                 Gdiplus::PointF(prefCard.X + 24.0f, prefCard.Y + 14.0f), &inkBr);

    // 左侧：iOS 分段时长器
    Gdiplus::RectF durTrack(prefCard.X + 24.0f, prefCard.Y + 46.0f, 440.0f, 42.0f);
    Gdiplus::SolidBrush durTrackBr(Gdiplus::Color(255, 240, 240, 245));
    CollageArt::fillRound(g, durTrackBr, durTrack, 13.0f);

    int curDur = manager_.getTimer().getFocusDurationMinutes();
    struct DurSeg { int zid; int mins; const wchar_t* text; };
    const DurSeg dsegs[4] = {
        {ZONE_SET_DUR_25,     25, L"25m 经典"},
        {ZONE_SET_DUR_50,     50, L"50m 刷题"},
        {ZONE_SET_DUR_90,     90, L"90m 模考"},
        {ZONE_SET_DUR_CUSTOM, -1, L"自定义..."}
    };
    float dw = (durTrack.Width - 6.0f) / 4.0f;
    for (int i = 0; i < 4; ++i) {
        Gdiplus::RectF dRc(durTrack.X + 3.0f + i * dw, durTrack.Y + 4.0f, dw - 1.0f, 34.0f);
        if (currentPage_ == AppPage::SettingsHub) hitZones_.push_back({dsegs[i].zid, dRc});
        bool act = (dsegs[i].mins == curDur) ||
                   (dsegs[i].mins == -1 && curDur != 25 && curDur != 50 && curDur != 90);
        if (act) {
            CollageArt::softShadow(g, dRc, 10.0f, 4.0f, 24);
            CollageArt::fillRound(g, whiteCard, dRc, 10.0f);
            g.DrawString(dsegs[i].text, -1, &bold11, dRc, &centerFmt, &inkBr);
        } else {
            g.DrawString(dsegs[i].text, -1, &reg11, dRc, &centerFmt, &grayBr);
        }
    }

    // 右侧：修改考研日期 + 雨声开关 + 导出周报
    float rx = durTrack.GetRight() + 16.0f;
    Gdiplus::RectF examSetBtn(rx, prefCard.Y + 48.0f, 198.0f, 38.0f);
    Gdiplus::RectF rainSetBtn(examSetBtn.GetRight() + 12.0f, prefCard.Y + 48.0f, 146.0f, 38.0f);
    Gdiplus::RectF csvSetBtn(rainSetBtn.GetRight() + 12.0f, prefCard.Y + 48.0f,
                             (std::max)(110.0f, prefCard.GetRight() - 24.0f - (rainSetBtn.GetRight() + 12.0f)), 38.0f);

    if (currentPage_ == AppPage::SettingsHub) {
        hitZones_.push_back({ZONE_SET_EXAM_DATE,   examSetBtn});
        hitZones_.push_back({ZONE_SET_RAIN_SWITCH, rainSetBtn});
        hitZones_.push_back({ZONE_SET_EXPORT_CSV,  csvSetBtn});
    }

    Gdiplus::SolidBrush softGrayPill(Gdiplus::Color(255, 242, 242, 247));
    CollageArt::fillRound(g, softGrayPill, examSetBtn, 14.0f);
    std::wstring exTxt = L"考研日: " + manager_.getConfig().examDate;
    g.DrawString(exTxt.c_str(), -1, &bold11, examSetBtn, &centerFmt, &inkBr);

    bool rainOn = audio_.isRainNoisePlaying();
    Gdiplus::SolidBrush rainSetBg(rainOn ? Dopamine::Lime() : Gdiplus::Color(255, 242, 242, 247));
    CollageArt::fillRound(g, rainSetBg, rainSetBtn, 14.0f);
    g.DrawString(rainOn ? L"雨声白噪音: 开" : L"雨声白噪音: 关", -1, &bold11, rainSetBtn, &centerFmt, &inkBr);

    Gdiplus::SolidBrush csvBg(Gdiplus::Color(255, 232, 240, 254));
    CollageArt::fillRound(g, csvBg, csvSetBtn, 14.0f);
    Gdiplus::SolidBrush cobaltFg(Dopamine::Cobalt());
    g.DrawString(L"导出CSV周报", -1, &bold11, csvSetBtn, &centerFmt, &cobaltFg);

    // ==================== 3. 主列表与任务管理大 Bento 卡片 (y = 198 .. 底部) ====================
    Gdiplus::RectF mainCard(cx, 198.0f, containerW, static_cast<float>((std::max)(260, h - 220)));
    CollageArt::softShadow(g, mainCard, 24.0f, 12.0f, 30);
    CollageArt::fillRound(g, whiteCard, mainCard, 24.0f);

    // 卡片顶部：多巴胺彩色科目筛选胶囊条
    struct TagChip { int zid; const wchar_t* text; const wchar_t* val; Gdiplus::Color col; };
    const TagChip chips[5] = {
        {ZONE_TAG_ALL,  L"全部科目",  L"",         Dopamine::Ink()},
        {ZONE_TAG_MATH, L"#考研数学", L"#考研数学", Dopamine::Cobalt()},
        {ZONE_TAG_ENG,  L"#考研英语", L"#考研英语", Dopamine::Pink()},
        {ZONE_TAG_POL,  L"#考研政治", L"#考研政治", Dopamine::Tomato()},
        {ZONE_TAG_PRO,  L"#专业课",   L"#专业课",   Dopamine::Kelly()}
    };
    float chipStartX = mainCard.X + 26.0f;
    for (int i = 0; i < 5; ++i) {
        Gdiplus::RectF cRc(chipStartX + i * 116.0f, mainCard.Y + 22.0f, 106.0f, 34.0f);
        if (currentPage_ == AppPage::SettingsHub) hitZones_.push_back({chips[i].zid, cRc});
        bool sel = (settingsTab_ == SettingsTab::Tasks && activeTagFilter_ == chips[i].val);
        if (sel) {
            Gdiplus::SolidBrush popBr(chips[i].col);
            CollageArt::fillRound(g, popBr, cRc, 17.0f);
            g.DrawString(chips[i].text, -1, &bold11, cRc, &centerFmt, &whiteCard);
        } else {
            Gdiplus::SolidBrush tintBr(CollageArt::withAlpha(chips[i].col, 22));
            CollageArt::fillRound(g, tintBr, cRc, 17.0f);
            Gdiplus::SolidBrush fgBr(chips[i].col);
            g.DrawString(chips[i].text, -1, &bold11, cRc, &centerFmt, &fgBr);
        }
    }

    // Apple 输入框灰色圆角底壳 (对应 edtQuickTask_ y=286)
    Gdiplus::RectF inputPill(mainCard.X + 26.0f, 276.0f, mainCard.Width - 52.0f, 42.0f);
    CollageArt::fillRound(g, softGrayPill, inputPill, 14.0f);

    // 列表上方说明行 (y=376)
    std::wstring hintText;
    if (settingsTab_ == SettingsTab::Tasks) {
        hintText = L"当前默认新增归属科目：" + selectedQuickTag_ + L"  ·  提示：单击任务即可将其绑定至主界面番茄钟，双击标记完成";
    } else if (settingsTab_ == SettingsTab::Playlist) {
        hintText = L"五月天小木屋歌单  ·  单击任意曲目立即试听，点击右上「＋ 导入本地MP3」可添加电脑中的真实音乐文件";
    } else {
        hintText = L"专注打卡历史流水  ·  所有记录均已通过 C++ <fstream> 自动持久化至本地 data/history.dat";
    }
    g.DrawString(hintText.c_str(), -1, &reg11,
                 Gdiplus::PointF(mainCard.X + 26.0f, 376.0f), &grayBr);
}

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

        Gdiplus::SolidBrush cardWhite(Gdiplus::Color(255, 255, 255, 255));
        g.FillRectangle(&cardWhite, 0, 0, w, h);

        bool pressed = (dis->itemState & ODS_SELECTED) != 0;
        Gdiplus::Color bgCol(255, 242, 242, 247);
        Gdiplus::Color fgCol = Dopamine::Ink();

        if (dis->CtlID == IDC_BTN_ADD_TASK) {
            bgCol = pressed ? CollageArt::darker(Dopamine::Cobalt(), 0.85f) : Dopamine::Cobalt();
            fgCol = Gdiplus::Color(255, 255, 255, 255);
        } else if (dis->CtlID == IDC_BTN_DONE_TASK) {
            bgCol = pressed ? CollageArt::darker(Dopamine::Kelly(), 0.85f) : Gdiplus::Color(255, 232, 248, 240);
            fgCol = pressed ? Gdiplus::Color(255, 255, 255, 255) : Dopamine::Kelly();
        } else if (dis->CtlID == IDC_BTN_DEL_TASK) {
            bgCol = pressed ? Dopamine::Tomato() : Gdiplus::Color(255, 255, 240, 238);
            fgCol = pressed ? Gdiplus::Color(255, 255, 255, 255) : Dopamine::Tomato();
        } else if (dis->CtlID == IDC_BTN_EXTRA_ACTION) {
            bgCol = pressed ? CollageArt::darker(Dopamine::Sunny(), 0.9f) : Gdiplus::Color(255, 255, 245, 208);
            fgCol = Dopamine::Ink();
        }

        Gdiplus::RectF pillRc(1.0f, 1.0f, static_cast<float>(w - 2), static_cast<float>(h - 2));
        Gdiplus::SolidBrush pillBr(bgCol);
        CollageArt::fillRound(g, pillBr, pillRc, 15.0f);

        wchar_t label[64] = {0};
        GetWindowTextW(dis->hwndItem, label, 63);
        Gdiplus::Font btnFont(CollageArt::cjkFamily(), 12.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush textBr(fgCol);
        Gdiplus::StringFormat fmt;
        fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
        fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(label, -1, &btnFont, pillRc, &fmt, &textBr);
    }

    BitBlt(dis->hDC, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, old);
    DeleteObject(bmp);
    DeleteDC(memDC);
}

LRESULT MainWindow::handleListViewCustomDraw(LPNMLVCUSTOMDRAW lvcd) {
    switch (lvcd->nmcd.dwDrawStage) {
        case CDDS_PREPAINT:
            return CDRF_NOTIFYITEMDRAW;
        case CDDS_ITEMPREPAINT: {
            int row = static_cast<int>(lvcd->nmcd.dwItemSpec);
            lvcd->clrTextBk = (row % 2 == 0) ? RGB(255, 255, 255) : RGB(249, 249, 252);
            lvcd->clrText   = RGB(27, 27, 38);
            return CDRF_NOTIFYSUBITEMDRAW;
        }
        case CDDS_ITEMPREPAINT | CDDS_SUBITEM: {
            if (settingsTab_ == SettingsTab::Tasks && lvcd->iSubItem == 1) {
                wchar_t buf[64] = {0};
                ListView_GetItemText(listView_, static_cast<int>(lvcd->nmcd.dwItemSpec), 1, buf, 63);
                std::wstring tag(buf);
                if (tag.find(L"数学") != std::wstring::npos) lvcd->clrText = RGB(37, 79, 232);
                else if (tag.find(L"英语") != std::wstring::npos) lvcd->clrText = RGB(219, 39, 119);
                else if (tag.find(L"政治") != std::wstring::npos) lvcd->clrText = RGB(225, 45, 45);
                else if (tag.find(L"专业") != std::wstring::npos) lvcd->clrText = RGB(22, 163, 92);
            } else if (settingsTab_ == SettingsTab::Playlist && lvcd->iSubItem == 0) {
                lvcd->clrText = RGB(37, 79, 232);
            } else {
                lvcd->clrText = RGB(27, 27, 38);
            }
            return CDRF_NEWFONT;
        }
    }
    return CDRF_DODEFAULT;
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

    if (hit >= ZONE_SCENE_LOGO_BASE && hit < ZONE_SCENE_LOGO_BASE + 10) {
        autoCarouselDemo_ = false;
        glideToScene(hit - ZONE_SCENE_LOGO_BASE, 0);
        InvalidateRect(hwnd_, nullptr, FALSE);
        return;
    }

    switch (hit) {
        // ===== 主界面 <-> 独立设置中心页 路由跳转 =====
        case ZONE_HOME_OPEN_SETTINGS:
        case ZONE_STAGE_TASK_JUMP:
            navigateToPage(AppPage::SettingsHub, SettingsTab::Tasks);
            return;
        case ZONE_HOME_OPEN_PLAYLIST:
            navigateToPage(AppPage::SettingsHub, SettingsTab::Playlist);
            return;
        case ZONE_SET_BACK_HOME:
            navigateToPage(AppPage::HomeStage);
            return;

        case ZONE_SET_TAB_TASKS:
            settingsTab_ = SettingsTab::Tasks;
            refreshListView();
            break;
        case ZONE_SET_TAB_PLAYLIST:
            settingsTab_ = SettingsTab::Playlist;
            refreshListView();
            break;
        case ZONE_SET_TAB_HISTORY:
            settingsTab_ = SettingsTab::History;
            refreshListView();
            break;

        // ===== 主舞台控制 =====
        case ZONE_STAGE_PREV:
            autoCarouselDemo_ = false;
            glideToScene(manager_.getActiveSceneIndex() - 1, -1);
            break;
        case ZONE_STAGE_NEXT:
            autoCarouselDemo_ = false;
            glideToScene(manager_.getActiveSceneIndex() + 1, 1);
            break;
        case ZONE_STAGE_HERO_CENTER:
        case ZONE_CABIN_DOOR_BTN:
            toggleCabinDoor();
            break;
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
            autoSlideCooldown_ = 1.5f;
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
            refreshListView();
            break;

        case ZONE_SET_EXPORT_CSV:
            actionExportCsv();
            break;

        case ZONE_MUSIC_PREV:
            if (cabinDoorTarget_ < 0.5f) cabinDoorTarget_ = 1.0f;
            audio_.setRainNoiseEnabled(false);
            musicPlayer_.prevTrack();
            refreshListView();
            break;
        case ZONE_MUSIC_PLAY_PAUSE:
            if (cabinDoorTarget_ < 0.5f) cabinDoorTarget_ = 1.0f;
            audio_.setRainNoiseEnabled(false);
            musicPlayer_.togglePlayPause();
            refreshListView();
            break;
        case ZONE_MUSIC_NEXT:
            if (cabinDoorTarget_ < 0.5f) cabinDoorTarget_ = 1.0f;
            audio_.setRainNoiseEnabled(false);
            musicPlayer_.nextTrack();
            refreshListView();
            break;
        case ZONE_MUSIC_IMPORT:
            actionImportLocalMusic();
            break;

        case ZONE_TAG_ALL:
            activeTagFilter_ = L"";
            settingsTab_ = SettingsTab::Tasks;
            refreshListView();
            break;
        case ZONE_TAG_MATH:
            activeTagFilter_  = L"#考研数学";
            selectedQuickTag_ = L"#考研数学";
            settingsTab_ = SettingsTab::Tasks;
            refreshListView();
            break;
        case ZONE_TAG_ENG:
            activeTagFilter_  = L"#考研英语";
            selectedQuickTag_ = L"#考研英语";
            settingsTab_ = SettingsTab::Tasks;
            refreshListView();
            break;
        case ZONE_TAG_POL:
            activeTagFilter_  = L"#考研政治";
            selectedQuickTag_ = L"#考研政治";
            settingsTab_ = SettingsTab::Tasks;
            refreshListView();
            break;
        case ZONE_TAG_PRO:
            activeTagFilter_  = L"#专业课";
            selectedQuickTag_ = L"#专业课";
            settingsTab_ = SettingsTab::Tasks;
            refreshListView();
            break;
    }

    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::onListViewNotify(LPNMHDR nmhdr) {
    if (!nmhdr || nmhdr->idFrom != IDC_TASK_LISTVIEW) return;
    if (syncingList_) return;

    if (nmhdr->code == LVN_ITEMCHANGED) {
        auto* nmlv = reinterpret_cast<LPNMLISTVIEW>(nmhdr);
        if ((nmlv->uChanged & LVIF_STATE) && (nmlv->uNewState & LVIS_SELECTED)) {
            int param = static_cast<int>(nmlv->lParam);
            if (settingsTab_ == SettingsTab::Tasks && param > 0) {
                manager_.setSelectedTaskId(param);
                InvalidateRect(hwnd_, nullptr, FALSE);
            } else if (settingsTab_ == SettingsTab::Playlist && param >= 0) {
                try {
                    audio_.setRainNoiseEnabled(false);
                    musicPlayer_.playTrackAt(param);
                    InvalidateRect(hwnd_, nullptr, FALSE);
                } catch (const FocusException& ex) {
                    MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(),
                                L"音乐播放异常捕获", MB_OK | MB_ICONWARNING);
                }
            }
        }
    } else if (nmhdr->code == NM_DBLCLK) {
        if (settingsTab_ == SettingsTab::Tasks) {
            actionToggleTaskDone();
        }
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
        settingsTab_ = SettingsTab::Tasks;
        refreshListView();
        InvalidateRect(hwnd_, nullptr, FALSE);
    } catch (const FocusException& ex) {
        MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(),
                    L"非法输入异常拦截", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::actionCompleteCurrentPomodoro() {
    bool wasMusic = musicPlayer_.isPlaying();
    bool wasRain  = audio_.isRainNoisePlaying();
    if (wasMusic) musicPlayer_.pause();
    audio_.playCompletionChime();

    std::wstring msg = manager_.completeCurrentFocusSession(true);
    refreshListView();
    InvalidateRect(hwnd_, nullptr, FALSE);
    MessageBoxW(hwnd_, msg.c_str(), L"专注打卡完成 · 多态结算报告", MB_OK | MB_ICONINFORMATION);
    if (wasMusic) musicPlayer_.play();
    else if (wasRain) audio_.setRainNoiseEnabled(true);
}

void MainWindow::actionToggleTaskDone() {
    if (settingsTab_ != SettingsTab::Tasks) {
        settingsTab_ = SettingsTab::Tasks;
        refreshListView();
        return;
    }
    int id = manager_.getSelectedTaskId();
    if (id < 0) {
        MessageBoxW(hwnd_, L"请先在列表中点击选择一条考研任务！", L"提示", MB_OK | MB_ICONINFORMATION);
        return;
    }
    try {
        manager_.toggleTaskFinishedById(id);
        refreshListView();
        InvalidateRect(hwnd_, nullptr, FALSE);
    } catch (const FocusException& ex) {
        MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(), L"异常提示", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::actionDeleteSelectedTask() {
    if (settingsTab_ != SettingsTab::Tasks) {
        settingsTab_ = SettingsTab::Tasks;
        refreshListView();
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
            refreshListView();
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
            refreshListView();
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
            }
            musicPlayer_.playTrackAt(newIdx);
            refreshListView();
            InvalidateRect(hwnd_, nullptr, FALSE);
        } catch (const FocusException& ex) {
            MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(),
                        L"导入或播放音乐异常捕获", MB_OK | MB_ICONWARNING);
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
            std::wstring tip = std::wstring(L"考研专注周报已通过 std::ofstream 成功导出至：\r\n") +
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
        L"FocusFlow Studio v2.1 · 全屏沉浸主舞台 + 独立 Apple 设置中心\r\n"
        L"━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\r\n"
        L"• 主界面：100% 全屏沉浸式美式多巴胺舞台 + 5 枚拼贴贴纸场景坞 + 五月天小木屋 3D 推门听歌\r\n"
        L"• 设置页：点击右上角「任务与设置 ›」（或按 Tab 键）丝滑切入独立任务、歌单与番茄参数中心，按 Esc 键一键返回\r\n"
        L"• 架构规模：共 18 个职责清晰的 C++ 面向对象类、三套继承多态体系、<fstream> 四文件持久化";
    MessageBoxW(hwnd_, text.c_str(), L"关于系统面向对象架构", MB_OK | MB_ICONINFORMATION);
}

void MainWindow::onCommand(int cmdId) {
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
                MessageBoxW(hwnd_, L"考研任务、打卡历史、自习室配置与木屋歌单已全部通过文件流持久化保存！",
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
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;
        case IDM_SCENE_PUSH_DOOR:
            navigateToPage(AppPage::HomeStage);
            toggleCabinDoor();
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;
        case IDM_SCENE_AUTO_GLIDE:
            autoCarouselDemo_ = !autoCarouselDemo_;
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

        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            if (dis && dis->CtlType == ODT_BUTTON) {
                self->drawOwnerDrawButton(dis);
                return TRUE;
            }
            break;
        }

        case WM_CTLCOLOREDIT: {
            if (reinterpret_cast<HWND>(lParam) == self->edtQuickTask_) {
                HDC hdc = reinterpret_cast<HDC>(wParam);
                SetBkColor(hdc, RGB(242, 242, 247));
                SetTextColor(hdc, RGB(27, 27, 38));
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

        case WM_NOTIFY: {
            auto* nmhdr = reinterpret_cast<LPNMHDR>(lParam);
            if (nmhdr && nmhdr->idFrom == IDC_TASK_LISTVIEW && nmhdr->code == NM_CUSTOMDRAW) {
                return self->handleListViewCustomDraw(reinterpret_cast<LPNMLVCUSTOMDRAW>(lParam));
            }
            self->onListViewNotify(nmhdr);
            return 0;
        }

        case WM_CLOSE:
            KillTimer(hwnd, kTimerAnim60Fps);
            KillTimer(hwnd, kTimerOneSec);
            self->audio_.setRainNoiseEnabled(false);
            self->musicPlayer_.stop();
            try {
                self->manager_.saveAll();
                self->manager_.saveMusicPlaylist(self->musicPlayer_.getPlaylist());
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
