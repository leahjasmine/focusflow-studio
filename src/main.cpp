#include "../include/CollageArt.h"
#include "../include/Exceptions.h"
#include "../include/MainWindow.h"
#include "../include/StringUtils.h"
#include "../include/StudyRoomManager.h"
#include <windows.h>
#include <gdiplus.h>
#include <string>

#ifdef _MSC_VER
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif

namespace {

std::wstring resolveExeDirectory() {
    wchar_t exePath[MAX_PATH] = {0};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring pathStr(exePath);
    size_t pos = pathStr.find_last_of(L"\\/");
    return (pos != std::wstring::npos) ? pathStr.substr(0, pos) : L".";
}

std::string resolveDataDirectory(const std::wstring& exeDir) {
    return FocusFlow::StringUtils::toUtf8(exeDir + L"\\data");
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE /*hPrevInstance*/, LPSTR /*lpCmdLine*/, int nCmdShow) {
    SetProcessDPIAware();

    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken = 0;
    if (Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr) != Gdiplus::Ok) {
        MessageBoxW(nullptr, L"GDI+ 图形渲染引擎初始化失败！", L"错误", MB_OK | MB_ICONERROR);
        return 1;
    }

    int exitCode = 0;
    {
        std::wstring exeDir = resolveExeDirectory();
        // 初始化内置 Pinterest 风格中文字体（得意黑 / 站酷快乐体 / 站酷小薇体）
        FocusFlow::CollageArt::initFonts(exeDir);

        // main() 入口极简清晰，所有业务逻辑均解耦于各职责类中（满足实验要求 3）
        FocusFlow::StudyRoomManager manager(resolveDataDirectory(exeDir));
        try {
            manager.initialize();
        } catch (const FocusFlow::FocusException& ex) {
            std::wstring warn = L"读取本地自习存档时捕获异常：\r\n" +
                                FocusFlow::StringUtils::toWide(ex.what()) +
                                L"\r\n将以安全初始化状态启动。";
            MessageBoxW(nullptr, warn.c_str(), L"存档异常提示", MB_OK | MB_ICONWARNING);
        }

        FocusFlow::MainWindow mainWin(manager);
        if (!mainWin.create(hInstance, nCmdShow)) {
            MessageBoxW(nullptr, L"创建主界面窗口失败！", L"错误", MB_OK | MB_ICONERROR);
            exitCode = 1;
        } else {
            exitCode = mainWin.messageLoop();
        }
        FocusFlow::CollageArt::shutdownFonts();
    }

    Gdiplus::GdiplusShutdown(gdiplusToken);
    return exitCode;
}

int main() {
    return WinMain(GetModuleHandleW(nullptr), nullptr, GetCommandLineA(), SW_SHOWDEFAULT);
}
