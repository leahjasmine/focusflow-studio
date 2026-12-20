@echo off
cd /d "%~dp0"
echo [FocusFlow Studio v2.0] Detecting local C++ compiler...

where g++ >nul 2>nul
if %ERRORLEVEL% EQU 0 goto :BUILD_GPP_PATH

if exist "D:\Dev-Cpp\TDM-GCC-64\bin\g++.exe" set "GPP_BIN=D:\Dev-Cpp\TDM-GCC-64\bin\g++.exe" & goto :BUILD_GPP_CUSTOM
if exist "C:\Program Files (x86)\Embarcadero\Dev-Cpp\TDM-GCC-64\bin\g++.exe" set "GPP_BIN=C:\Program Files (x86)\Embarcadero\Dev-Cpp\TDM-GCC-64\bin\g++.exe" & goto :BUILD_GPP_CUSTOM

if exist "D:\C++\VC\Auxiliary\Build\vcvars64.bat" goto :BUILD_MSVC_D

echo [ERROR] No CLI compiler found automatically. Please open FocusFlowStudio.sln or FocusFlowStudio.dev to build.
exit /b 1

:BUILD_GPP_PATH
echo [Found] g++ in PATH. Building FocusFlowStudio.exe...
if not exist build_obj mkdir build_obj
set "RES_OBJ="
where windres >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    windres resources\fonts.rc -O coff -o build_obj\fonts.res
    if exist build_obj\fonts.res set "RES_OBJ=build_obj\fonts.res"
)
g++ -std=c++14 -O2 -DUNICODE -D_UNICODE -DNOMINMAX -Iinclude src\StringUtils.cpp src\CollageArt.cpp src\StudyScenes.cpp src\StudyTasks.cpp src\PomodoroTimer.cpp src\AmbientAudio.cpp src\MusicPlayer.cpp src\FileStorage.cpp src\StudyRoomManager.cpp src\InputDialog.cpp src\MainWindow.cpp src\main.cpp %RES_OBJ% -o FocusFlowStudio.exe -mwindows -lgdiplus -lcomctl32 -lcomdlg32 -lgdi32 -luser32 -lwinmm
if %ERRORLEVEL% EQU 0 goto :SUCCESS
exit /b 1

:BUILD_GPP_CUSTOM
echo [Found] Dev-C++ compiler: %GPP_BIN%
if not exist build_obj mkdir build_obj
"%GPP_BIN%" -std=c++14 -O2 -DUNICODE -D_UNICODE -DNOMINMAX -Iinclude src\StringUtils.cpp src\CollageArt.cpp src\StudyScenes.cpp src\StudyTasks.cpp src\PomodoroTimer.cpp src\AmbientAudio.cpp src\MusicPlayer.cpp src\FileStorage.cpp src\StudyRoomManager.cpp src\InputDialog.cpp src\MainWindow.cpp src\main.cpp -o FocusFlowStudio.exe -mwindows -lgdiplus -lcomctl32 -lcomdlg32 -lgdi32 -luser32 -lwinmm
if %ERRORLEVEL% EQU 0 goto :SUCCESS
exit /b 1

:BUILD_MSVC_D
echo [Found] Visual Studio MSVC at D:\C++
set "VSCMD_START_DIR=%~dp0"
call "D:\C++\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
if not exist build_obj mkdir build_obj
"D:\Windows Kits\10\bin\10.0.26100.0\x64\rc.exe" /nologo /fo build_obj\fonts.res resources\fonts.rc
if %ERRORLEVEL% NEQ 0 exit /b 1
cl /nologo /EHsc /std:c++17 /utf-8 /W3 /O2 /DUNICODE /D_UNICODE /DNOMINMAX /Iinclude /I"D:\Windows Kits\10\Include\10.0.26100.0\ucrt" /I"D:\Windows Kits\10\Include\10.0.26100.0\um" /I"D:\Windows Kits\10\Include\10.0.26100.0\shared" /I"D:\Windows Kits\10\Include\10.0.26100.0\winrt" /Fo:build_obj\ src\StringUtils.cpp src\CollageArt.cpp src\StudyScenes.cpp src\StudyTasks.cpp src\PomodoroTimer.cpp src\AmbientAudio.cpp src\MusicPlayer.cpp src\FileStorage.cpp src\StudyRoomManager.cpp src\InputDialog.cpp src\MainWindow.cpp src\main.cpp build_obj\fonts.res /Fe:FocusFlowStudio.exe /link /SUBSYSTEM:WINDOWS /LIBPATH:"D:\Windows Kits\10\Lib\10.0.26100.0\ucrt\x64" /LIBPATH:"D:\Windows Kits\10\Lib\10.0.26100.0\um\x64" gdiplus.lib comctl32.lib comdlg32.lib gdi32.lib user32.lib winmm.lib
if %ERRORLEVEL% EQU 0 goto :SUCCESS
exit /b 1

:SUCCESS
echo [SUCCESS] Built executable: %~dp0FocusFlowStudio.exe
exit /b 0
