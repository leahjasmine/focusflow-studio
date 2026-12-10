#ifndef FOCUSFLOW_INPUT_DIALOG_H
#define FOCUSFLOW_INPUT_DIALOG_H

#include <windows.h>
#include <string>

namespace FocusFlow {

/**
 * @brief 轻量通用单行输入模态子窗口类 (InputDialog)
 * 用于“自定义番茄专注分钟数”与“修改考研目标日期”，配合异常处理机制实时校验用户输入
 */
class InputDialog {
public:
    static bool promptText(HWND parent,
                           const std::wstring& windowTitle,
                           const std::wstring& promptLabel,
                           const std::wstring& defaultValue,
                           std::wstring& outValue);

private:
    InputDialog(HWND parent,
                const std::wstring& title,
                const std::wstring& label,
                const std::wstring& defVal);
    ~InputDialog();

    bool run();
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    HWND parent_;
    HWND hwnd_;
    HWND edtInput_;
    std::wstring title_;
    std::wstring label_;
    std::wstring value_;
    HFONT hFont_;
    HBRUSH hBgBrush_;
    bool confirmed_;
    bool closed_;
};

} // namespace FocusFlow

#endif // FOCUSFLOW_INPUT_DIALOG_H
