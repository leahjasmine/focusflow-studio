#include "../include/InputDialog.h"
#include "../include/CollageArt.h"

namespace FocusFlow {

namespace {
const int IDC_PROMPT_EDIT   = 3101;
const int IDC_PROMPT_OK     = 3102;
const int IDC_PROMPT_CANCEL = 3103;
}

bool InputDialog::promptText(HWND parent,
                             const std::wstring& windowTitle,
                             const std::wstring& promptLabel,
                             const std::wstring& defaultValue,
                             std::wstring& outValue) {
    InputDialog dlg(parent, windowTitle, promptLabel, defaultValue);
    if (dlg.run()) {
        outValue = dlg.value_;
        return true;
    }
    return false;
}

InputDialog::InputDialog(HWND parent,
                         const std::wstring& title,
                         const std::wstring& label,
                         const std::wstring& defVal)
    : parent_(parent),
      hwnd_(nullptr),
      edtInput_(nullptr),
      title_(title),
      label_(label),
      value_(defVal),
      hFont_(nullptr),
      hBgBrush_(CreateSolidBrush(RGB(255, 255, 255))),
      confirmed_(false),
      closed_(false) {
    hFont_ = CreateFontW(-16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                         CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS,
                         CollageArt::gdiFontName(CollageArt::FontRole::Poster));
}

InputDialog::~InputDialog() {
    if (hFont_) DeleteObject(hFont_);
    if (hBgBrush_) DeleteObject(hBgBrush_);
}

bool InputDialog::run() {
    static bool reg = false;
    const wchar_t* cls = L"FocusFlowInputPromptWnd";
    HINSTANCE hInst = GetModuleHandleW(nullptr);
    if (!reg) {
        WNDCLASSEXW wc = {};
        wc.cbSize        = sizeof(WNDCLASSEXW);
        wc.lpfnWndProc   = InputDialog::WndProc;
        wc.hInstance     = hInst;
        wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        wc.lpszClassName = cls;
        RegisterClassExW(&wc);
        reg = true;
    }

    RECT prc = {200, 200, 900, 700};
    if (parent_ && IsWindow(parent_)) GetWindowRect(parent_, &prc);
    int w = 520;
    int h = 230;
    int x = prc.left + ((prc.right - prc.left) - w) / 2;
    int y = prc.top + ((prc.bottom - prc.top) - h) / 2;

    if (parent_) EnableWindow(parent_, FALSE);

    hwnd_ = CreateWindowExW(WS_EX_DLGMODALFRAME, cls, title_.c_str(),
                            WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                            x, y, w, h, parent_, nullptr, hInst, this);

    MSG msg;
    while (!closed_ && GetMessageW(&msg, nullptr, 0, 0)) {
        if (!IsDialogMessageW(hwnd_, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (parent_) {
        EnableWindow(parent_, TRUE);
        SetForegroundWindow(parent_);
    }
    if (hwnd_ && IsWindow(hwnd_)) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
    return confirmed_;
}

LRESULT CALLBACK InputDialog::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    InputDialog* self = reinterpret_cast<InputDialog*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = reinterpret_cast<InputDialog*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    if (!self) return DefWindowProcW(hwnd, msg, wParam, lParam);

    switch (msg) {
        case WM_CREATE: {
            HINSTANCE hInst = GetModuleHandleW(nullptr);
            HWND hLbl = CreateWindowExW(0, L"STATIC", self->label_.c_str(),
                                        WS_CHILD | WS_VISIBLE | SS_LEFT,
                                        24, 18, 464, 46, hwnd, nullptr, hInst, nullptr);
            SendMessageW(hLbl, WM_SETFONT, reinterpret_cast<WPARAM>(self->hFont_), TRUE);

            self->edtInput_ = CreateWindowExW(
                WS_EX_CLIENTEDGE, L"EDIT", self->value_.c_str(),
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                24, 72, 464, 34, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_PROMPT_EDIT)), hInst, nullptr);
            SendMessageW(self->edtInput_, WM_SETFONT, reinterpret_cast<WPARAM>(self->hFont_), TRUE);

            HWND hOk = CreateWindowExW(
                0, L"BUTTON", L"确定",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                284, 126, 98, 36, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_PROMPT_OK)), hInst, nullptr);
            SendMessageW(hOk, WM_SETFONT, reinterpret_cast<WPARAM>(self->hFont_), TRUE);

            HWND hCancel = CreateWindowExW(
                0, L"BUTTON", L"取消",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                390, 126, 98, 36, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_PROMPT_CANCEL)), hInst, nullptr);
            SendMessageW(hCancel, WM_SETFONT, reinterpret_cast<WPARAM>(self->hFont_), TRUE);

            SetFocus(self->edtInput_);
            SendMessageW(self->edtInput_, EM_SETSEL, 0, -1);
            return 0;
        }
        case WM_CTLCOLORSTATIC: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetBkMode(hdc, TRANSPARENT);
            return reinterpret_cast<LRESULT>(self->hBgBrush_);
        }
        case WM_ERASEBKGND: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            RECT rc;
            GetClientRect(hwnd, &rc);
            FillRect(hdc, &rc, self->hBgBrush_);
            return 1;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDC_PROMPT_OK || id == IDOK) {
                int len = GetWindowTextLengthW(self->edtInput_);
                std::wstring buf(static_cast<size_t>(len) + 1, L'\0');
                if (len > 0) GetWindowTextW(self->edtInput_, &buf[0], len + 1);
                buf.resize(static_cast<size_t>(len));
                self->value_     = buf;
                self->confirmed_ = true;
                self->closed_    = true;
                return 0;
            }
            if (id == IDC_PROMPT_CANCEL || id == IDCANCEL) {
                self->closed_ = true;
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            self->closed_ = true;
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace FocusFlow
