#include "../include/AssetCache.h"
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

std::wstring resolveExeBaseDirectory() {
    wchar_t exePath[MAX_PATH] = {0};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring pathStr(exePath);
    size_t pos = pathStr.find_last_of(L"\\/");
    return (pos != std::wstring::npos) ? pathStr.substr(0, pos) : L".";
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
        std::wstring baseDir = resolveExeBaseDirectory();
        // 预加载手绘涂鸦 Logo 与画报插画素材至 32bppPARGB 内存缓存，保证运行期极速零卡顿
        FocusFlow::AssetCache::instance().initialize(baseDir + L"\\assets");

        FocusFlow::StudyRoomManager manager(FocusFlow::StringUtils::toUtf8(baseDir + L"\\data"));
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

        FocusFlow::AssetCache::instance().shutdown();
    }

    Gdiplus::GdiplusShutdown(gdiplusToken);
    return exitCode;
}

int main() {
    return WinMain(GetModuleHandleW(nullptr), nullptr, GetCommandLineA(), SW_SHOWDEFAULT);
}
