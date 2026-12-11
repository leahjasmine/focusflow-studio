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

    // 右侧原生子控件 ID
    IDC_QUICK_TASK_EDIT   = 4101,
    IDC_TASK_LISTVIEW     = 4102,
    IDC_BTN_ADD_TASK      = 4103,
    IDC_BTN_DONE_TASK     = 4104,
    IDC_BTN_DEL_TASK      = 4105,
    IDC_BTN_TOGGLE_VIEW   = 4106
};

enum ZoneIds {
    ZONE_STAGE_PREV        = 5001,
    ZONE_STAGE_NEXT        = 5002,
    ZONE_STAGE_HERO_CENTER = 5003, // 点击舞台中央小木屋直接推门/掩门！
    ZONE_STAGE_START_PAUSE = 5004,
    ZONE_STAGE_FINISH_NOW  = 5005,
    ZONE_STAGE_RESET       = 5006,
    ZONE_STAGE_AUTOGLIDE   = 5007,
    ZONE_EXAM_COUNTDOWN    = 5008,

    // 小木屋音乐控制舱按钮
    ZONE_CABIN_DOOR_BTN    = 5010,
    ZONE_MUSIC_PREV        = 5011,
    ZONE_MUSIC_PLAY_PAUSE  = 5012,
    ZONE_MUSIC_NEXT        = 5013,
    ZONE_MUSIC_IMPORT      = 5014,

    // 右侧顶栏胶囊
    ZONE_TOP_AUDIO_BTN     = 5020,
    ZONE_TOP_MUSIC_PILL    = 5021,
    ZONE_TOP_EXPORT_BTN    = 5022,
    ZONE_TOP_PRIMARY_CTA   = 5023,

    // iOS 分段时长器
    ZONE_DUR_25            = 5030,
    ZONE_DUR_50            = 5031,
    ZONE_DUR_90            = 5032,
    ZONE_DUR_CUSTOM        = 5033,

    // 5 枚美式拼贴场景切换贴纸 Logo (5040..5044)
    ZONE_SCENE_LOGO_BASE   = 5040,

    // 多巴胺科目贴纸胶囊与歌单视图切换
    ZONE_TAG_ALL           = 5050,
    ZONE_TAG_MATH          = 5051,
    ZONE_TAG_ENG           = 5052,
    ZONE_TAG_POL           = 5053,
    ZONE_TAG_PRO           = 5054,
    ZONE_TAG_PLAYLIST      = 5055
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
      btnSwitchList_(nullptr),
      hFontUi_(nullptr),
      hFontEdit_(nullptr),
      hInputBgBrush_(CreateSolidBrush(RGB(242, 242, 247))),
      animTimeSec_(0.0f),
      carouselCurrentPos_(static_cast<float>(manager.getActiveSceneIndex())),
      carouselTargetPos_(static_cast<float>(manager.getActiveSceneIndex())),
      autoCarouselDemo_(false),
      autoSlideCooldown_(3.2f),
      cabinDoorCurrent_(0.0f),
      cabinDoorTarget_(0.0f),
      activeTagFilter_(L""),
      selectedQuickTag_(L"#考研数学"),
      listMode_(RightListMode::Tasks),
      hoveredZoneId_(-1),
      hoveredBtnCtrlId_(-1),
      syncingList_(false) {
    hFontUi_ = CreateFontW(-13, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
    hFontEdit_ = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");

    // 恢复用户持久化保存的五月天小木屋歌单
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

    const wchar_t* clsName = L"FocusFlowDopamineAppleWnd";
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
    int winW = (std::min)(1380, scrW - 50);
    int winH = (std::min)(860, scrH - 60);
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
        if (msg.message == WM_KEYDOWN && msg.hwnd != edtQuickTask_) {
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
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

void MainWindow::initControls(HWND hwnd) {
    HINSTANCE hInst = GetModuleHandleW(nullptr);

    // 1. 苹果圆角灰胶囊内的无边框快捷任务编辑框
    edtQuickTask_ = CreateWindowExW(
        0, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        0, 0, 260, 22, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_QUICK_TASK_EDIT)), hInst, nullptr);
    SendMessageW(edtQuickTask_, WM_SETFONT, reinterpret_cast<WPARAM>(hFontEdit_), TRUE);
    SendMessageW(edtQuickTask_, 0x1501 /* EM_SETCUEBANNER */, TRUE,
                 reinterpret_cast<LPARAM>(L"输入考研任务按回车秒加（如：刷数一真题 / 每日背词150个）..."));

    // 2. 原生 BUTTON 控件启用 BS_OWNERDRAW，由 GDI+ 绘制成苹果风多巴胺圆角胶囊按钮！
    auto makeAppleBtn = [&](const wchar_t* label, int id) -> HWND {
        HWND b = CreateWindowExW(
            0, L"BUTTON", label,
            WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
            0, 0, 88, 34, hwnd,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hInst, nullptr);
        SendMessageW(b, WM_SETFONT, reinterpret_cast<WPARAM>(hFontUi_), TRUE);
        return b;
    };

    btnAddTask_    = makeAppleBtn(L"＋ 添加任务", IDC_BTN_ADD_TASK);
    btnDoneTask_   = makeAppleBtn(L"✓ 完成打卡",  IDC_BTN_DONE_TASK);
    btnDelTask_    = makeAppleBtn(L"删除任务",    IDC_BTN_DEL_TASK);
    btnSwitchList_ = makeAppleBtn(L"打卡流水",    IDC_BTN_TOGGLE_VIEW);

    // 3. 苹果极简无边框高行距原生列表控件 SysListView32
    listView_ = CreateWindowExW(
        0, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        0, 0, 400, 240, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_TASK_LISTVIEW)), hInst, nullptr);
    SendMessageW(listView_, WM_SETFONT, reinterpret_cast<WPARAM>(hFontUi_), TRUE);
    ListView_SetExtendedListViewStyle(
        listView_, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(listView_, RGB(255, 255, 255));
    ListView_SetTextBkColor(listView_, RGB(255, 255, 255));
    ListView_SetTextColor(listView_, RGB(27, 27, 38));

    // 利用 1x32 透明 ImageList 将原生 SysListView32 行高撑开为清爽的 Apple 32px 行距！
    rowHeightImgList_ = ImageList_Create(1, 32, ILC_COLOR32, 1, 1);
    ListView_SetImageList(listView_, rowHeightImgList_, LVSIL_SMALL);

    refreshListView();

    SetTimer(hwnd, kTimerAnim60Fps, 16, nullptr);
    SetTimer(hwnd, kTimerOneSec, 1000, nullptr);
}

void MainWindow::layoutControls(int clientW, int clientH) {
    if (!edtQuickTask_ || !listView_) return;

    int stageOuterW = (std::max)(500, static_cast<int>(clientW * 0.54f));
    int rightX = stageOuterW + 8;
    int rightW = clientW - rightX - 18;
    if (rightW < 340) rightW = 340;

    int cardInnerX = rightX + 18;
    int cardInnerW = rightW - 36;

    // 任务 Bento 卡片内部控件坐标
    MoveWindow(edtQuickTask_, cardInnerX + 18, 369, cardInnerW - 36, 22, TRUE);

    int btnY = 410;
    int gap  = 8;
    int bw   = (cardInnerW - gap * 3) / 4;
    MoveWindow(btnAddTask_,    cardInnerX + (bw + gap) * 0, btnY, bw, 34, TRUE);
    MoveWindow(btnDoneTask_,   cardInnerX + (bw + gap) * 1, btnY, bw, 34, TRUE);
    MoveWindow(btnDelTask_,    cardInnerX + (bw + gap) * 2, btnY, bw, 34, TRUE);
    MoveWindow(btnSwitchList_, cardInnerX + (bw + gap) * 3, btnY, cardInnerW - (bw + gap) * 3, 34, TRUE);

    int listY = 480;
    int listH = (std::max)(120, clientH - listY - 30);
    MoveWindow(listView_, cardInnerX, listY, cardInnerW, listH, TRUE);
}

void MainWindow::refreshListView() {
    if (!listView_) return;
    syncingList_ = true;
    SendMessageW(listView_, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(listView_);
    while (ListView_DeleteColumn(listView_, 0)) {}

    RECT lrc = {0, 0, 480, 240};
    GetClientRect(listView_, &lrc);
    int totalW = (std::max)(420, static_cast<int>(lrc.right - lrc.left) - 8);

    if (listMode_ == RightListMode::Tasks) {
        SetWindowTextW(btnSwitchList_, L"打卡流水");
        struct Col { const wchar_t* name; int w; };
        int c0 = 66, c1 = 86, c3 = 142;
        int c2 = (std::max)(140, totalW - c0 - c1 - c3);
        const Col cols[4] = {
            {L"状态",         c0},
            {L"科目频道",     c1},
            {L"考研学习任务", c2},
            {L"多态进度摘要", c3}
        };
        for (int i = 0; i < 4; ++i) {
            LVCOLUMNW col = {};
            col.mask    = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
            col.pszText = const_cast<LPWSTR>(cols[i].name);
            col.cx      = cols[i].w;
            col.iSubItem= i;
            ListView_InsertColumn(listView_, i, &col);
        }

        auto visible = manager_.queryTasks(activeTagFilter_);
        int row = 0, selRow = -1;
        for (const StudyTask* t : visible) {
            std::wstring stStr = t->isFinished() ? L"✓ 完成" :
                                 (t->getId() == manager_.getSelectedTaskId() ? L"● 专注" : L"○ 待办");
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
    } else if (listMode_ == RightListMode::History) {
        SetWindowTextW(btnSwitchList_, L"木屋歌单");
        int c0 = 104, c1 = 104, c3 = 88;
        int c2 = (std::max)(130, totalW - c0 - c1 - c3);
        const wchar_t* names[4] = {L"打卡时间", L"自习场景", L"专注任务", L"时长/能量"};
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
            std::wstring tm = rec.finishedAt.size() >= 16 ? rec.finishedAt.substr(5) : rec.finishedAt;
            std::wstring rw = std::to_wstring(rec.durationMinutes) + L"m / +" + std::to_wstring(rec.earnedPoints);
            LVITEMW item = {};
            item.mask    = LVIF_TEXT | LVIF_PARAM;
            item.iItem   = row;
            item.pszText = const_cast<LPWSTR>(tm.c_str());
            item.lParam  = -1;
            ListView_InsertItem(listView_, &item);
            ListView_SetItemText(listView_, row, 1, const_cast<LPWSTR>(rec.sceneName.c_str()));
            ListView_SetItemText(listView_, row, 2, const_cast<LPWSTR>(rec.taskTitle.c_str()));
            ListView_SetItemText(listView_, row, 3, const_cast<LPWSTR>(rw.c_str()));
            ++row;
        }
    } else {
        // RightListMode::Playlist —— 五月天音乐小木屋专属点歌台列表！
        SetWindowTextW(btnSwitchList_, L"返回任务");
        int c0 = 68, c2 = 160;
        int c1 = (std::max)(160, totalW - c0 - c2);
        const wchar_t* names[3] = {L"状态", L"五月天小木屋曲目 (单击即播)", L"氛围 / 来源"};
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
            std::wstring st = (active && musicPlayer_.isPlaying()) ? L"♪ 播放" : (active ? L"❚❚ 当前" : L"○ 待播");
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
    }

    SendMessageW(listView_, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(listView_, nullptr, TRUE);
    InvalidateRect(btnSwitchList_, nullptr, FALSE);
    syncingList_ = false;
}

void MainWindow::glideToScene(int sceneIndex, int directionHint) {
    int n = static_cast<int>(manager_.getSceneCount());
    if (n <= 0) return;
    int wrapped = ((sceneIndex % n) + n) % n;
    manager_.setActiveSceneIndex(wrapped);

    // 切离小木屋时轻轻把门掩上（但音乐可继续作为背景陪伴，也可随时在顶栏暂停）
    if (!manager_.getActiveScene().isMusicRelaxScene()) {
        cabinDoorTarget_ = 0.0f;
    } else if (listMode_ == RightListMode::Tasks) {
        // 切入五月天音乐屋时右侧列表自动贴心切换到木屋点歌单（用户仍可随时点回任务）
        listMode_ = RightListMode::Playlist;
        refreshListView();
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
    // 若不在五月天小木屋场景，先滑过去并自动推开门！
    if (!manager_.getActiveScene().isMusicRelaxScene()) {
        glideToScene(4, 0);
        cabinDoorTarget_ = 1.0f;
        audio_.setRainNoiseEnabled(false);
        musicPlayer_.play();
        listMode_ = RightListMode::Playlist;
        refreshListView();
        return;
    }

    if (cabinDoorTarget_ < 0.5f) {
        // 推开木门进入小木屋：关闭雨声，自动响起五月天木屋吉他音乐！
        cabinDoorTarget_ = 1.0f;
        audio_.setRainNoiseEnabled(false);
        if (!musicPlayer_.isPlaying()) {
            musicPlayer_.play();
        }
        listMode_ = RightListMode::Playlist;
        refreshListView();
    } else {
        // 掩上木门走出小木屋：暂停音乐
        cabinDoorTarget_ = 0.0f;
        musicPlayer_.pause();
        refreshListView();
    }
}

void MainWindow::onAnimTick() {
    animTimeSec_ += 0.016f;

    if (autoCarouselDemo_ && !manager_.getTimer().isRunning() && cabinDoorTarget_ < 0.1f) {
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

    // 小木屋推门/掩门丝滑缓动
    float doorDelta = cabinDoorTarget_ - cabinDoorCurrent_;
    if (std::fabs(doorDelta) > 0.002f) {
        cabinDoorCurrent_ += doorDelta * 0.095f;
    } else {
        cabinDoorCurrent_ = cabinDoorTarget_;
    }

    RECT rc;
    GetClientRect(hwnd_, &rc);
    int stageOuterW = (std::max)(500, static_cast<int>((rc.right - rc.left) * 0.54f));
    RECT dirtyStage = {0, 0, stageOuterW + 10, rc.bottom};
    InvalidateRect(hwnd_, &dirtyStage, FALSE);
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

        // 全局 Apple 银白空间底色 (#F5F5F7)
        Gdiplus::SolidBrush appleCanvas(Dopamine::AppleBg());
        g.FillRectangle(&appleCanvas, 0, 0, w, h);

        hitZones_.clear();

        int stageOuterW = (std::max)(500, static_cast<int>(w * 0.54f));
        Gdiplus::RectF stageCardRc(16.0f, 14.0f,
                                   static_cast<float>(stageOuterW - 18),
                                   static_cast<float>((std::max)(200, h - 28)));
        Gdiplus::RectF rightArea(static_cast<float>(stageOuterW + 8), 14.0f,
                                 static_cast<float>((std::max)(340, w - stageOuterW - 26)),
                                 static_cast<float>((std::max)(200, h - 28)));

        drawStageCard(g, stageCardRc);
        drawRightBentoWorkspace(g, rightArea);
    }

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

void MainWindow::drawStageCard(Gdiplus::Graphics& g, const Gdiplus::RectF& cardRc) {
    // 苹果空间大圆角卡片弥散投影
    CollageArt::softShadow(g, cardRc, 26.0f, 16.0f, 58);

    Gdiplus::GraphicsState clipSt = g.Save();
    Gdiplus::GraphicsPath cardClip;
    CollageArt::addRoundRect(cardClip, cardRc, 26.0f);
    g.SetClip(&cardClip, Gdiplus::CombineModeIntersect);

    const StudyScene& activeScene = manager_.getActiveScene();
    ScenePalette pal = activeScene.getPalette();

    // 1. 多巴胺高饱和主舞台底色 + 顶部柔光渐变
    Gdiplus::LinearGradientBrush bgGrad(
        Gdiplus::PointF(cardRc.X, cardRc.Y),
        Gdiplus::PointF(cardRc.X, cardRc.GetBottom()),
        CollageArt::lerp(pal.stageBaseBg, Gdiplus::Color(255, 255, 255, 255), 0.14f),
        CollageArt::darker(pal.stageBaseBg, 0.88f));
    g.FillRectangle(&bgGrad, cardRc);

    // 2. 多态绘制场景拼贴底纹与动态环境粒子
    activeScene.renderAmbientMotion(g, cardRc, animTimeSec_);

    // 3. 顶部苹果磨砂胶囊：考研目标日倒计时（点击可改日期）
    int daysLeft = manager_.getDaysUntilExam();
    std::wstring examStr = L"距考研 (" + manager_.getConfig().examDate + L") 冲刺 " +
                           std::to_wstring(daysLeft) + L" 天  ·  点击设置";
    Gdiplus::RectF examRc(cardRc.X + cardRc.Width * 0.5f - 156.0f, cardRc.Y + 16.0f, 312.0f, 30.0f);
    hitZones_.push_back({ZONE_EXAM_COUNTDOWN, examRc});
    Gdiplus::SolidBrush examPillBg(Gdiplus::Color(hoveredZoneId_ == ZONE_EXAM_COUNTDOWN ? 245 : 220, 255, 255, 255));
    CollageArt::fillRound(g, examPillBg, examRc, 15.0f);
    CollageArt::icon(g, CollageArt::Icon::Calendar,
                     Gdiplus::RectF(examRc.X + 12.0f, examRc.Y + 6.0f, 18.0f, 18.0f), Dopamine::Tomato(), 2.0f);

    Gdiplus::Font smallBold(CollageArt::cjkFamily(), 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::SolidBrush inkBr(Dopamine::Ink());
    g.DrawString(examStr.c_str(), -1, &smallBold,
                 Gdiplus::RectF(examRc.X + 26.0f, examRc.Y, examRc.Width - 34.0f, examRc.Height),
                 &centerFmt, &inkBr);

    // 4. 美式拼贴气泡白边模切大字标题（致敬参考图1/3 的立体贴纸标题！）
    CollageArt::bubbleText(g, activeScene.getPosterLine1(), CollageArt::bubbleFamily(),
                           Gdiplus::FontStyleBold, 54.0f,
                           Gdiplus::PointF(cardRc.X + cardRc.Width * 0.5f, cardRc.Y + 86.0f), -2.5f,
                           pal.secondaryPop, Gdiplus::Color(255, 255, 255, 255), 7.5f,
                           Dopamine::Ink(210), Gdiplus::PointF(4.0f, 5.0f), cardRc.Width - 80.0f);
    CollageArt::bubbleText(g, activeScene.getPosterLine2(), CollageArt::bubbleFamily(),
                           Gdiplus::FontStyleBold, 52.0f,
                           Gdiplus::PointF(cardRc.X + cardRc.Width * 0.5f, cardRc.Y + 144.0f), 2.0f,
                           Gdiplus::Color(255, 255, 255, 255), Dopamine::Ink(), 6.5f,
                           pal.primaryPop, Gdiplus::PointF(4.0f, 5.0f), cardRc.Width - 80.0f);

    // 5. 60FPS 水平无限轮播主视觉层（中心物件 + 左右两侧相邻场景边缘窥视！）
    int sceneCount = static_cast<int>(manager_.getSceneCount());
    float spacing  = cardRc.Width * 0.60f;
    float heroCenterY = cardRc.Y + cardRc.Height * 0.46f;

    for (int i = 0; i < sceneCount; ++i) {
        float rel = static_cast<float>(i) - std::fmod(carouselCurrentPos_, static_cast<float>(sceneCount));
        while (rel > sceneCount * 0.5f)  rel -= static_cast<float>(sceneCount);
        while (rel < -sceneCount * 0.5f) rel += static_cast<float>(sceneCount);
        if (std::fabs(rel) > 1.35f) continue;

        float itemX = cardRc.X + cardRc.Width * 0.5f + rel * spacing;
        float itemScale = 1.0f - 0.16f * (std::min)(1.0f, std::fabs(rel));
        const StudyScene& sc = manager_.getSceneAt(static_cast<size_t>(i));
        float doorVal = sc.isMusicRelaxScene() ? cabinDoorCurrent_ : 0.0f;
        sc.renderHeroTotem(g, itemX, heroCenterY, itemScale, animTimeSec_,
                           doorVal, musicPlayer_.isPlaying());
    }

    // 若当前在五月天小木屋场景，整个舞台中央木屋本体支持点击直接推门/掩门！
    if (activeScene.isMusicRelaxScene()) {
        Gdiplus::RectF cabinHit(cardRc.X + cardRc.Width * 0.5f - 150.0f,
                                heroCenterY - 120.0f, 300.0f, 255.0f);
        hitZones_.push_back({ZONE_STAGE_HERO_CENTER, cabinHit});
    }

    // 舞台左右苹果毛玻璃圆形切换按钮 (< / >)
    Gdiplus::RectF prevRc(cardRc.X + 16.0f, heroCenterY - 22.0f, 42.0f, 42.0f);
    Gdiplus::RectF nextRc(cardRc.GetRight() - 58.0f, heroCenterY - 22.0f, 42.0f, 42.0f);
    hitZones_.push_back({ZONE_STAGE_PREV, prevRc});
    hitZones_.push_back({ZONE_STAGE_NEXT, nextRc});

    Gdiplus::SolidBrush navGlass1(Gdiplus::Color(hoveredZoneId_ == ZONE_STAGE_PREV ? 245 : 200, 255, 255, 255));
    Gdiplus::SolidBrush navGlass2(Gdiplus::Color(hoveredZoneId_ == ZONE_STAGE_NEXT ? 245 : 200, 255, 255, 255));
    g.FillEllipse(&navGlass1, prevRc);
    g.FillEllipse(&navGlass2, nextRc);
    CollageArt::icon(g, CollageArt::Icon::ChevronLeft,
                     Gdiplus::RectF(prevRc.X + 10.0f, prevRc.Y + 10.0f, 22.0f, 22.0f), Dopamine::Ink(), 2.4f);
    CollageArt::icon(g, CollageArt::Icon::ChevronRight,
                     Gdiplus::RectF(nextRc.X + 10.0f, nextRc.Y + 10.0f, 22.0f, 22.0f), Dopamine::Ink(), 2.4f);

    // 6. 舞台底部 Apple Frosted Glass 悬浮毛玻璃控制舱（根据自习室/音乐小木屋智能切换形态！）
    float dockW = (std::min)(488.0f, cardRc.Width - 40.0f);
    float dockX = cardRc.X + (cardRc.Width - dockW) * 0.5f;
    float dockY = cardRc.GetBottom() - 182.0f;
    Gdiplus::RectF dockRc(dockX, dockY, dockW, 124.0f);

    if (activeScene.isMusicRelaxScene()) {
        drawMusicCabinFloatingDock(g, dockRc);
    } else {
        drawStudyFloatingDock(g, dockRc, pal);
    }

    // 7. 最底部伴学宣言胶带贴条
    Gdiplus::RectF footPill(cardRc.X + cardRc.Width * 0.5f - 190.0f,
                            cardRc.GetBottom() - 44.0f, 380.0f, 26.0f);
    Gdiplus::SolidBrush footBg(Gdiplus::Color(195, 20, 20, 32));
    CollageArt::fillRound(g, footBg, footPill, 13.0f);
    Gdiplus::Font footFont(CollageArt::cjkFamily(), 11.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));
    g.DrawString(activeScene.getBottomSlogan().c_str(), -1, &footFont, footPill, &centerFmt, &whiteBr);

    g.Restore(clipSt);

    // 苹果空间卡片外层精致内高光环
    Gdiplus::Pen glassRim(Gdiplus::Color(120, 255, 255, 255), 1.5f);
    CollageArt::strokeRound(g, glassRim, cardRc, 26.0f);
}

void MainWindow::drawStudyFloatingDock(Gdiplus::Graphics& g,
                                       const Gdiplus::RectF& dockRc,
                                       const ScenePalette& pal) {
    CollageArt::frostedCard(g, dockRc, 24.0f, 236);

    Gdiplus::SolidBrush inkBr(Dopamine::Ink());
    Gdiplus::SolidBrush grayBr(Dopamine::AppleGray());
    Gdiplus::SolidBrush whiteBr(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    // Apple Display 大号数字时钟
    std::wstring mmss = manager_.getTimer().formatRemainingMMSS();
    Gdiplus::Font clockFont(CollageArt::displayFamily(), 40.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    g.DrawString(mmss.c_str(), -1, &clockFont,
                 Gdiplus::RectF(dockRc.X + 18.0f, dockRc.Y + 10.0f, 162.0f, 54.0f), nullptr, &inkBr);

    // 当前绑定任务与场景加成
    const StudyTask* curTask = manager_.findTaskById(manager_.getSelectedTaskId());
    std::wstring boundTitle = curTask
        ? (curTask->getSubjectTag() + L" · " + curTask->getTitle())
        : L"#自由自习 · 单击右侧列表绑定任务";
    Gdiplus::Font titleFont(CollageArt::cjkFamily(), 12.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::StringFormat noWrap;
    noWrap.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    noWrap.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    g.DrawString(boundTitle.c_str(), -1, &titleFont,
                 Gdiplus::RectF(dockRc.X + 182.0f, dockRc.Y + 18.0f, dockRc.Width - 198.0f, 20.0f),
                 &noWrap, &inkBr);

    std::wstring subLine = manager_.getTimer().getPhaseLabel() + L"  ·  " +
                           manager_.getActiveScene().getSceneName() + L" ×" +
                           std::to_wstring(manager_.getActiveScene().getFocusScoreMultiplier()).substr(0, 4);
    Gdiplus::Font subFont(CollageArt::cjkFamily(), 11.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    g.DrawString(subLine.c_str(), -1, &subFont,
                 Gdiplus::RectF(dockRc.X + 182.0f, dockRc.Y + 40.0f, dockRc.Width - 198.0f, 18.0f),
                 &noWrap, &grayBr);

    // 多巴胺进度条
    Gdiplus::RectF trackRc(dockRc.X + 20.0f, dockRc.Y + 68.0f, dockRc.Width - 40.0f, 7.0f);
    Gdiplus::SolidBrush trackBr(Gdiplus::Color(255, 228, 228, 234));
    CollageArt::fillRound(g, trackBr, trackRc, 3.5f);
    float ratio = manager_.getTimer().getProgressRatio();
    if (ratio > 0.005f) {
        Gdiplus::SolidBrush progBr(pal.primaryPop);
        CollageArt::fillRound(g, progBr,
                              Gdiplus::RectF(trackRc.X, trackRc.Y, trackRc.Width * ratio, 7.0f), 3.5f);
    }

    // 底部 4 个圆角胶囊动作按钮
    float by = dockRc.Y + 83.0f;
    Gdiplus::RectF bPlay(dockRc.X + 20.0f, by, 126.0f, 30.0f);
    Gdiplus::RectF bFin(dockRc.X + 154.0f, by, 118.0f, 30.0f);
    Gdiplus::RectF bRst(dockRc.X + 280.0f, by, 82.0f, 30.0f);
    Gdiplus::RectF bAuto(dockRc.X + 370.0f, by, dockRc.Width - 390.0f, 30.0f);

    hitZones_.push_back({ZONE_STAGE_START_PAUSE, bPlay});
    hitZones_.push_back({ZONE_STAGE_FINISH_NOW,  bFin});
    hitZones_.push_back({ZONE_STAGE_RESET,       bRst});
    hitZones_.push_back({ZONE_STAGE_AUTOGLIDE,   bAuto});

    bool running = manager_.getTimer().isRunning();
    Gdiplus::SolidBrush playBg(running ? Dopamine::Tomato() : Dopamine::Cobalt());
    CollageArt::fillRound(g, playBg, bPlay, 15.0f);
    Gdiplus::Font btnFont(CollageArt::cjkFamily(), 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    g.DrawString(running ? L"❚❚ 暂停专注" : L"▶ 开始专注", -1, &btnFont, bPlay, &centerFmt, &whiteBr);

    Gdiplus::SolidBrush softGray(Gdiplus::Color(255, 238, 238, 243));
    CollageArt::fillRound(g, softGray, bFin, 15.0f);
    g.DrawString(L"✓ 完成打卡", -1, &btnFont, bFin, &centerFmt, &inkBr);

    CollageArt::fillRound(g, softGray, bRst, 15.0f);
    g.DrawString(L"重置", -1, &btnFont, bRst, &centerFmt, &inkBr);

    Gdiplus::SolidBrush autoBg(autoCarouselDemo_ ? Dopamine::Sunny() : Gdiplus::Color(255, 238, 238, 243));
    CollageArt::fillRound(g, autoBg, bAuto, 15.0f);
    g.DrawString(autoCarouselDemo_ ? L"轮播:开" : L"轮播:锁", -1, &btnFont, bAuto, &centerFmt, &inkBr);
}

void MainWindow::drawMusicCabinFloatingDock(Gdiplus::Graphics& g, const Gdiplus::RectF& dockRc) {
    // Apple Music 风格毛玻璃点歌台悬浮控制舱！
    CollageArt::frostedCard(g, dockRc, 24.0f, 240);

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

    // 左侧专辑圆角封面色块 + 音符图标
    Gdiplus::RectF coverRc(dockRc.X + 18.0f, dockRc.Y + 14.0f, 50.0f, 50.0f);
    Gdiplus::LinearGradientBrush covBr(
        Gdiplus::PointF(coverRc.X, coverRc.Y), Gdiplus::PointF(coverRc.GetRight(), coverRc.GetBottom()),
        Dopamine::Cobalt(), Dopamine::Pink());
    CollageArt::fillRound(g, covBr, coverRc, 13.0f);
    CollageArt::icon(g, CollageArt::Icon::Note,
                     Gdiplus::RectF(coverRc.X + 11.0f, coverRc.Y + 11.0f, 28.0f, 28.0f),
                     Gdiplus::Color(255, 255, 255, 255), 2.2f);

    // 曲目主副标题
    std::wstring trackTitle = !doorOpened
        ? L"五月天 · MojoFamily 森林小木屋"
        : (cur ? cur->title : L"选择一首曲目开始放松");
    std::wstring trackSub = !doorOpened
        ? L"门外串灯已亮起 · 点击下方「推门进屋」或直接点击木屋大门听歌！"
        : (cur ? (cur->subtitle + (musicPlayer_.isPlaying() ? L"  ·  正在播放" : L"  ·  已暂停")) : L"");

    Gdiplus::Font tFont(CollageArt::cjkFamily(), 13.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font sFont(CollageArt::cjkFamily(), 11.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    g.DrawString(trackTitle.c_str(), -1, &tFont,
                 Gdiplus::RectF(dockRc.X + 80.0f, dockRc.Y + 16.0f, dockRc.Width - 96.0f, 22.0f),
                 &noWrap, &inkBr);
    g.DrawString(trackSub.c_str(), -1, &sFont,
                 Gdiplus::RectF(dockRc.X + 80.0f, dockRc.Y + 40.0f, dockRc.Width - 96.0f, 18.0f),
                 &noWrap, &grayBr);

    // 下排交互按钮：推门进屋/掩门 | 上一首 | 播放/暂停 | 下一首 | 导入本地 MP3
    float by = dockRc.Y + 78.0f;
    Gdiplus::RectF bDoor(dockRc.X + 18.0f, by, 132.0f, 32.0f);
    Gdiplus::RectF bPrev(dockRc.X + 158.0f, by, 44.0f, 32.0f);
    Gdiplus::RectF bPlay(dockRc.X + 208.0f, by, 96.0f, 32.0f);
    Gdiplus::RectF bNext(dockRc.X + 310.0f, by, 44.0f, 32.0f);
    Gdiplus::RectF bImp(dockRc.X + 362.0f, by, dockRc.Width - 380.0f, 32.0f);

    hitZones_.push_back({ZONE_CABIN_DOOR_BTN,   bDoor});
    hitZones_.push_back({ZONE_MUSIC_PREV,       bPrev});
    hitZones_.push_back({ZONE_MUSIC_PLAY_PAUSE, bPlay});
    hitZones_.push_back({ZONE_MUSIC_NEXT,       bNext});
    hitZones_.push_back({ZONE_MUSIC_IMPORT,     bImp});

    Gdiplus::Font btnFont(CollageArt::cjkFamily(), 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

    Gdiplus::SolidBrush doorBg(doorOpened ? Dopamine::Sunny() : Dopamine::Orange());
    CollageArt::fillRound(g, doorBg, bDoor, 16.0f);
    g.DrawString(doorOpened ? L"掩上木门" : L"推门进屋听歌", -1, &btnFont, bDoor, &centerFmt,
                 doorOpened ? &inkBr : &whiteBr);

    Gdiplus::SolidBrush softPill(Gdiplus::Color(255, 236, 236, 242));
    CollageArt::fillRound(g, softPill, bPrev, 16.0f);
    CollageArt::icon(g, CollageArt::Icon::Prev,
                     Gdiplus::RectF(bPrev.X + 13.0f, bPrev.Y + 7.0f, 18.0f, 18.0f), Dopamine::Ink(), 1.8f);

    Gdiplus::SolidBrush playBg(musicPlayer_.isPlaying() ? Dopamine::Pink() : Dopamine::Cobalt());
    CollageArt::fillRound(g, playBg, bPlay, 16.0f);
    g.DrawString(musicPlayer_.isPlaying() ? L"❚❚ 暂停" : L"▶ 播放", -1, &btnFont, bPlay, &centerFmt, &whiteBr);

    CollageArt::fillRound(g, softPill, bNext, 16.0f);
    CollageArt::icon(g, CollageArt::Icon::Next,
                     Gdiplus::RectF(bNext.X + 13.0f, bNext.Y + 7.0f, 18.0f, 18.0f), Dopamine::Ink(), 1.8f);

    Gdiplus::SolidBrush impBg(Gdiplus::Color(255, 232, 240, 254));
    CollageArt::fillRound(g, impBg, bImp, 16.0f);
    Gdiplus::SolidBrush cobaltText(Dopamine::Cobalt());
    g.DrawString(L"＋ 导入MP3", -1, &btnFont, bImp, &centerFmt, &cobaltText);
}

void MainWindow::drawRightBentoWorkspace(Gdiplus::Graphics& g, const Gdiplus::RectF& rightArea) {
    Gdiplus::SolidBrush whiteCard(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::SolidBrush inkBr(Dopamine::Ink());
    Gdiplus::SolidBrush grayBr(Dopamine::AppleGray());
    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    Gdiplus::Font bold12(CollageArt::cjkFamily(), 12.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font bold11(CollageArt::cjkFamily(), 11.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font reg11(CollageArt::cjkFamily(), 11.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

    // ==================== Bento Card 1：顶栏苹果灵动状态胶囊卡 ====================
    Gdiplus::RectF topCard(rightArea.X, rightArea.Y, rightArea.Width, 60.0f);
    CollageArt::softShadow(g, topCard, 20.0f, 8.0f, 30);
    CollageArt::fillRound(g, whiteCard, topCard, 20.0f);

    // 多巴胺番茄徽章
    Gdiplus::RectF tomPill(topCard.X + 14.0f, topCard.Y + 13.0f, 102.0f, 34.0f);
    Gdiplus::SolidBrush tomBg(Gdiplus::Color(255, 255, 241, 240));
    CollageArt::fillRound(g, tomBg, tomPill, 17.0f);
    CollageArt::icon(g, CollageArt::Icon::Tomato,
                     Gdiplus::RectF(tomPill.X + 10.0f, tomPill.Y + 7.0f, 19.0f, 19.0f), Dopamine::Tomato(), 2.0f);
    std::wstring tomTxt = std::to_wstring(manager_.getConfig().totalPomodoroCount) + L" 番茄";
    Gdiplus::SolidBrush tomFg(Dopamine::Tomato());
    g.DrawString(tomTxt.c_str(), -1, &bold12,
                 Gdiplus::RectF(tomPill.X + 28.0f, tomPill.Y, tomPill.Width - 32.0f, tomPill.Height),
                 &centerFmt, &tomFg);

    // 细雨白噪音开关胶囊
    bool rainOn = audio_.isRainNoisePlaying();
    Gdiplus::RectF rainPill(tomPill.GetRight() + 8.0f, topCard.Y + 13.0f, 94.0f, 34.0f);
    hitZones_.push_back({ZONE_TOP_AUDIO_BTN, rainPill});
    Gdiplus::SolidBrush rainBg(rainOn ? Dopamine::Lime() : Gdiplus::Color(255, 242, 242, 247));
    CollageArt::fillRound(g, rainBg, rainPill, 17.0f);
    CollageArt::icon(g, rainOn ? CollageArt::Icon::Speaker : CollageArt::Icon::SpeakerMute,
                     Gdiplus::RectF(rainPill.X + 10.0f, rainPill.Y + 8.0f, 18.0f, 18.0f), Dopamine::Ink(), 1.9f);
    g.DrawString(rainOn ? L"雨声开" : L"雨声关", -1, &bold11,
                 Gdiplus::RectF(rainPill.X + 26.0f, rainPill.Y, rainPill.Width - 30.0f, rainPill.Height),
                 &centerFmt, &inkBr);

    // Apple Dynamic Island 风格木屋音乐随身听胶囊（随时一键切歌/跳去五月天木屋！）
    bool musOn = musicPlayer_.isPlaying();
    Gdiplus::RectF musPill(rainPill.GetRight() + 8.0f, topCard.Y + 13.0f, 108.0f, 34.0f);
    hitZones_.push_back({ZONE_TOP_MUSIC_PILL, musPill});
    Gdiplus::SolidBrush musBg(musOn ? Dopamine::Ink() : Gdiplus::Color(255, 242, 242, 247));
    CollageArt::fillRound(g, musBg, musPill, 17.0f);
    g.DrawString(musOn ? L"♪ 木屋播放中" : L"♪ 五月天木屋", -1, &bold11, musPill, &centerFmt,
                 musOn ? &whiteCard : &inkBr);

    // 导出周报胶囊 & 右上角主行动胶囊
    Gdiplus::RectF ctaPill(topCard.GetRight() - 108.0f, topCard.Y + 12.0f, 94.0f, 36.0f);
    hitZones_.push_back({ZONE_TOP_PRIMARY_CTA, ctaPill});
    bool inCabin = manager_.getActiveScene().isMusicRelaxScene();
    Gdiplus::SolidBrush ctaBg(inCabin ? Dopamine::Orange() : Dopamine::Cobalt());
    CollageArt::fillRound(g, ctaBg, ctaPill, 18.0f);
    g.DrawString(inCabin ? (cabinDoorTarget_ > 0.5f ? L"掩上木门" : L"推门听歌")
                         : (manager_.getTimer().isRunning() ? L"暂停专注" : L"立即专注"),
                 -1, &bold12, ctaPill, &centerFmt, &whiteCard);

    if (ctaPill.X - (musPill.GetRight() + 8.0f) >= 72.0f) {
        Gdiplus::RectF expPill(musPill.GetRight() + 8.0f, topCard.Y + 13.0f, 76.0f, 34.0f);
        hitZones_.push_back({ZONE_TOP_EXPORT_BTN, expPill});
        Gdiplus::SolidBrush expBg(Gdiplus::Color(255, 242, 242, 247));
        CollageArt::fillRound(g, expBg, expPill, 17.0f);
        g.DrawString(L"导出周报", -1, &bold11, expPill, &centerFmt, &inkBr);
    }

    // ==================== Bento Card 2：美式模切拼贴场景切换贴纸墙 (5 枚拼贴 Logo) ====================
    Gdiplus::RectF sceneCard(rightArea.X, rightArea.Y + 72.0f, rightArea.Width, 118.0f);
    CollageArt::softShadow(g, sceneCard, 22.0f, 8.0f, 30);
    CollageArt::fillRound(g, whiteCard, sceneCard, 22.0f);

    g.DrawString(L"SCENE COLLAGE · 美式拼贴场景切换（含五月天 MojoFamily 音乐屋）", -1, &bold11,
                 Gdiplus::PointF(sceneCard.X + 18.0f, sceneCard.Y + 11.0f), &inkBr);

    int nScenes = static_cast<int>(manager_.getSceneCount());
    float padX = 16.0f;
    float gapS = 9.0f;
    float badgeW = (sceneCard.Width - padX * 2.0f - gapS * (nScenes - 1)) / static_cast<float>(nScenes);
    for (int i = 0; i < nScenes; ++i) {
        Gdiplus::RectF bRc(sceneCard.X + padX + i * (badgeW + gapS),
                           sceneCard.Y + 36.0f, badgeW, 70.0f);
        int zid = ZONE_SCENE_LOGO_BASE + i;
        hitZones_.push_back({zid, bRc});
        bool isAct = (manager_.getActiveSceneIndex() == i);
        bool isHov = (hoveredZoneId_ == zid);
        manager_.getSceneAt(static_cast<size_t>(i)).renderCollageLogo(
            g, bRc, isAct, isHov, animTimeSec_);
    }

    // ==================== Bento Card 3：iOS 分段番茄时长器 + 多巴胺科目贴纸频道 ====================
    Gdiplus::RectF modeCard(rightArea.X, rightArea.Y + 202.0f, rightArea.Width, 116.0f);
    CollageArt::softShadow(g, modeCard, 22.0f, 8.0f, 30);
    CollageArt::fillRound(g, whiteCard, modeCard, 22.0f);

    // Apple iOS Segmented Control 轨道
    Gdiplus::RectF segTrack(modeCard.X + 16.0f, modeCard.Y + 14.0f, modeCard.Width - 32.0f, 40.0f);
    Gdiplus::SolidBrush segTrackBr(Gdiplus::Color(255, 239, 239, 244));
    CollageArt::fillRound(g, segTrackBr, segTrack, 13.0f);

    int curDur = manager_.getTimer().getFocusDurationMinutes();
    struct SegOpt { int zid; int mins; const wchar_t* label; };
    const SegOpt segs[4] = {
        {ZONE_DUR_25,     25, L"25m 经典番茄"},
        {ZONE_DUR_50,     50, L"50m 深度刷题"},
        {ZONE_DUR_90,     90, L"90m 真题模考"},
        {ZONE_DUR_CUSTOM, -1, L"自定义时长..."}
    };
    float sw = (segTrack.Width - 6.0f) / 4.0f;
    for (int i = 0; i < 4; ++i) {
        Gdiplus::RectF sRc(segTrack.X + 3.0f + i * sw, segTrack.Y + 3.0f, sw - 1.0f, 34.0f);
        hitZones_.push_back({segs[i].zid, sRc});
        bool act = (segs[i].mins == curDur) ||
                   (segs[i].mins == -1 && curDur != 25 && curDur != 50 && curDur != 90);
        if (act) {
            CollageArt::softShadow(g, sRc, 10.0f, 4.0f, 28);
            CollageArt::fillRound(g, whiteCard, sRc, 10.0f);
            g.DrawString(segs[i].label, -1, &bold11, sRc, &centerFmt, &inkBr);
        } else {
            g.DrawString(segs[i].label, -1, &reg11, sRc, &centerFmt, &grayBr);
        }
    }

    // 多巴胺彩色科目筛选胶囊 + 音乐歌单入口
    struct TagChip { int zid; const wchar_t* text; const wchar_t* val; Gdiplus::Color popCol; };
    const TagChip chips[6] = {
        {ZONE_TAG_ALL,      L"全部任务",  L"",         Dopamine::Ink()},
        {ZONE_TAG_MATH,     L"#考研数学", L"#考研数学", Dopamine::Cobalt()},
        {ZONE_TAG_ENG,      L"#考研英语", L"#考研英语", Dopamine::Pink()},
        {ZONE_TAG_POL,      L"#考研政治", L"#考研政治", Dopamine::Tomato()},
        {ZONE_TAG_PRO,      L"#专业课",   L"#专业课",   Dopamine::Kelly()},
        {ZONE_TAG_PLAYLIST, L"♪ 木屋歌单", L"__MUSIC__", Dopamine::Orange()}
    };
    float tx = modeCard.X + 16.0f;
    float chipGap = 7.0f;
    float chipW = (modeCard.Width - 32.0f - chipGap * 5.0f) / 6.0f;
    for (int i = 0; i < 6; ++i) {
        Gdiplus::RectF cRc(tx + i * (chipW + chipGap), modeCard.Y + 68.0f, chipW, 32.0f);
        hitZones_.push_back({chips[i].zid, cRc});

        bool selected = false;
        if (chips[i].zid == ZONE_TAG_PLAYLIST) {
            selected = (listMode_ == RightListMode::Playlist);
        } else {
            selected = (listMode_ == RightListMode::Tasks && activeTagFilter_ == chips[i].val);
        }

        if (selected) {
            Gdiplus::SolidBrush popBr(chips[i].popCol);
            CollageArt::fillRound(g, popBr, cRc, 16.0f);
            g.DrawString(chips[i].text, -1, &bold11, cRc, &centerFmt, &whiteCard);
        } else {
            Gdiplus::SolidBrush tintBg(CollageArt::withAlpha(chips[i].popCol, 22));
            CollageArt::fillRound(g, tintBg, cRc, 16.0f);
            Gdiplus::SolidBrush fgBr(chips[i].popCol);
            g.DrawString(chips[i].text, -1, &bold11, cRc, &centerFmt, &fgBr);
        }
    }

    // ==================== Bento Card 4：考研冲刺任务秒加 & 列表工作舱 ====================
    Gdiplus::RectF listCard(rightArea.X, rightArea.Y + 330.0f,
                            rightArea.Width, rightArea.GetBottom() - (rightArea.Y + 330.0f));
    CollageArt::softShadow(g, listCard, 24.0f, 10.0f, 32);
    CollageArt::fillRound(g, whiteCard, listCard, 24.0f);

    // Apple 浅灰圆角输入槽外壳（包裹 edtQuickTask_）
    Gdiplus::RectF inputPill(listCard.X + 18.0f, listCard.Y + 15.0f, listCard.Width - 36.0f, 40.0f);
    Gdiplus::SolidBrush inputBg(Gdiplus::Color(255, 242, 242, 247));
    CollageArt::fillRound(g, inputBg, inputPill, 14.0f);

    // 列表小标题（位于自绘按钮组下方、原生列表上方）
    std::wstring secTitle;
    if (listMode_ == RightListMode::Tasks) {
        secTitle = L"今日冲刺清单（当前新增科目 " + selectedQuickTag_ +
                   L"  ·  今日已专注 " + std::to_wstring(manager_.getTodayFocusedMinutes()) + L" 分钟）";
    } else if (listMode_ == RightListMode::History) {
        secTitle = L"专注打卡历史流水（本地文件流自动持久化 history.dat）";
    } else {
        secTitle = L"五月天小木屋歌单（单击曲目立即播放 · 支持导入本地 MP3）";
    }
    g.DrawString(secTitle.c_str(), -1, &bold11,
                 Gdiplus::PointF(listCard.X + 18.0f, listCard.Y + 112.0f), &grayBr);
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

        // 先铺上 Bento 卡片纯白底色，使圆角按钮四角完全无毛边！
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
        } else if (dis->CtlID == IDC_BTN_TOGGLE_VIEW) {
            bgCol = pressed ? CollageArt::darker(Dopamine::Sunny(), 0.9f) : Gdiplus::Color(255, 255, 246, 212);
            fgCol = Dopamine::Ink();
        }

        Gdiplus::RectF pillRc(1.0f, 1.0f, static_cast<float>(w - 2), static_cast<float>(h - 2));
        Gdiplus::SolidBrush pillBr(bgCol);
        CollageArt::fillRound(g, pillBr, pillRc, 14.0f);

        wchar_t label[64] = {0};
        GetWindowTextW(dis->hwndItem, label, 63);
        Gdiplus::Font btnFont(CollageArt::cjkFamily(), 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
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
            // 苹果极简斑马浅底色
            lvcd->clrTextBk = (row % 2 == 0) ? RGB(255, 255, 255) : RGB(249, 249, 252);
            lvcd->clrText   = RGB(27, 27, 38);
            return CDRF_NOTIFYSUBITEMDRAW;
        }
        case CDDS_ITEMPREPAINT | CDDS_SUBITEM: {
            if (listMode_ == RightListMode::Tasks && lvcd->iSubItem == 1) {
                wchar_t buf[64] = {0};
                ListView_GetItemText(listView_, static_cast<int>(lvcd->nmcd.dwItemSpec), 1, buf, 63);
                std::wstring tag(buf);
                if (tag.find(L"数学") != std::wstring::npos) lvcd->clrText = RGB(37, 79, 232);
                else if (tag.find(L"英语") != std::wstring::npos) lvcd->clrText = RGB(219, 39, 119);
                else if (tag.find(L"政治") != std::wstring::npos) lvcd->clrText = RGB(225, 45, 45);
                else if (tag.find(L"专业") != std::wstring::npos) lvcd->clrText = RGB(22, 163, 92);
            } else if (listMode_ == RightListMode::Playlist && lvcd->iSubItem == 0) {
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

    // 5 枚美式拼贴场景切换 Logo 点击
    if (hit >= ZONE_SCENE_LOGO_BASE && hit < ZONE_SCENE_LOGO_BASE + 10) {
        autoCarouselDemo_ = false;
        glideToScene(hit - ZONE_SCENE_LOGO_BASE, 0);
        InvalidateRect(hwnd_, nullptr, FALSE);
        return;
    }

    switch (hit) {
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
        case ZONE_TOP_PRIMARY_CTA:
            if (manager_.getActiveScene().isMusicRelaxScene()) {
                toggleCabinDoor();
            } else {
                autoCarouselDemo_ = false;
                manager_.getTimer().toggleStartPause();
            }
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
        case ZONE_EXAM_COUNTDOWN:
            actionCustomExamDate();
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

        case ZONE_TOP_AUDIO_BTN:
            if (!audio_.isRainNoisePlaying()) {
                musicPlayer_.pause();
                audio_.setRainNoiseEnabled(true);
            } else {
                audio_.setRainNoiseEnabled(false);
            }
            refreshListView();
            break;
        case ZONE_TOP_MUSIC_PILL:
            if (musicPlayer_.isPlaying()) {
                musicPlayer_.pause();
                refreshListView();
            } else {
                glideToScene(4, 0);
                cabinDoorTarget_ = 1.0f;
                audio_.setRainNoiseEnabled(false);
                musicPlayer_.play();
                listMode_ = RightListMode::Playlist;
                refreshListView();
            }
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

        case ZONE_TAG_ALL:
            activeTagFilter_ = L"";
            listMode_ = RightListMode::Tasks;
            refreshListView();
            break;
        case ZONE_TAG_MATH:
            activeTagFilter_  = L"#考研数学";
            selectedQuickTag_ = L"#考研数学";
            listMode_ = RightListMode::Tasks;
            refreshListView();
            break;
        case ZONE_TAG_ENG:
            activeTagFilter_  = L"#考研英语";
            selectedQuickTag_ = L"#考研英语";
            listMode_ = RightListMode::Tasks;
            refreshListView();
            break;
        case ZONE_TAG_POL:
            activeTagFilter_  = L"#考研政治";
            selectedQuickTag_ = L"#考研政治";
            listMode_ = RightListMode::Tasks;
            refreshListView();
            break;
        case ZONE_TAG_PRO:
            activeTagFilter_  = L"#专业课";
            selectedQuickTag_ = L"#专业课";
            listMode_ = RightListMode::Tasks;
            refreshListView();
            break;
        case ZONE_TAG_PLAYLIST:
            listMode_ = RightListMode::Playlist;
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
            if (listMode_ == RightListMode::Tasks && param > 0) {
                manager_.setSelectedTaskId(param);
                InvalidateRect(hwnd_, nullptr, FALSE);
            } else if (listMode_ == RightListMode::Playlist && param >= 0) {
                try {
                    audio_.setRainNoiseEnabled(false);
                    if (manager_.getActiveScene().isMusicRelaxScene()) {
                        cabinDoorTarget_ = 1.0f;
                    }
                    musicPlayer_.playTrackAt(param);
                    InvalidateRect(hwnd_, nullptr, FALSE);
                } catch (const FocusException& ex) {
                    MessageBoxW(hwnd_, StringUtils::toWide(ex.what()).c_str(),
                                L"音乐播放异常捕获", MB_OK | MB_ICONWARNING);
                }
            }
        }
    } else if (nmhdr->code == NM_DBLCLK) {
        if (listMode_ == RightListMode::Tasks) {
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
        listMode_ = RightListMode::Tasks;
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
    if (listMode_ != RightListMode::Tasks) {
        listMode_ = RightListMode::Tasks;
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
    if (listMode_ != RightListMode::Tasks) {
        listMode_ = RightListMode::Tasks;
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
            listMode_ = RightListMode::Tasks;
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
            glideToScene(4, 0);
            cabinDoorTarget_ = 1.0f;
            audio_.setRainNoiseEnabled(false);
            musicPlayer_.playTrackAt(newIdx);
            listMode_ = RightListMode::Playlist;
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
                           L"\r\n错误码: " + StringUtils::toWide(ex.getErrorCode()) +
                           L"\r\n\r\n说明：传入非法负数专注时长时主动抛出 InvalidInputException 并安全恢复！";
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
                           L"\r\n\r\n说明：std::ifstream 打开不存在的路径时抛出 FileStorageException 并安全恢复！";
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
                           L"\r\n\r\n说明：访问 StudyRoomManager::getTaskAt(999) 触发边界守卫并安全捕获！";
        MessageBoxW(hwnd_, msg.c_str(), L"越界访问异常捕获演示", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::showAboutDialog() {
    std::wstring text =
        L"FocusFlow Studio v2.0 · 美式多巴胺考研自习室 & 五月天音乐木屋\r\n"
        L"━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\r\n"
        L"【面向对象核心类划分（共 18 个职责清晰的类）】\r\n"
        L"• 场景继承多态族 (6个类)：StudyScene → ExamDeskScene / RainyLibraryScene / AmberCafeScene / ForestBonsaiScene / MaydayCabinScene(3D推门木屋)\r\n"
        L"• 任务继承多态族 (4个类)：StudyTask → ExamSubjectTask / DailyHabitTask / MockPaperTask\r\n"
        L"• 核心引擎与多媒体 (5个类)：PomodoroTimer / StudyRoomManager / FileStorage(<fstream>) / AmbientAudio / MusicPlayer(多轨和弦+MCI本地MP3)\r\n"
        L"• 美术渲染、异常与窗口 (8个类)：CollageArt / FocusException 及 4 个异常子类 / MainWindow / InputDialog";
    MessageBoxW(hwnd_, text.c_str(), L"关于系统面向对象架构", MB_OK | MB_ICONINFORMATION);
}

void MainWindow::onCommand(int cmdId) {
    switch (cmdId) {
        case IDC_BTN_ADD_TASK:  actionQuickAddTask(); break;
        case IDC_BTN_DONE_TASK: actionToggleTaskDone(); break;
        case IDC_BTN_DEL_TASK:  actionDeleteSelectedTask(); break;
        case IDC_BTN_TOGGLE_VIEW:
            if (listMode_ == RightListMode::Tasks) listMode_ = RightListMode::History;
            else if (listMode_ == RightListMode::History) listMode_ = RightListMode::Playlist;
            else listMode_ = RightListMode::Tasks;
            refreshListView();
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;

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
            autoCarouselDemo_ = false;
            glideToScene(cmdId - IDM_SCENE_0, 0);
            InvalidateRect(hwnd_, nullptr, FALSE);
            break;
        case IDM_SCENE_PUSH_DOOR:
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
            mmi->ptMinTrackSize.x = 1040;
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
