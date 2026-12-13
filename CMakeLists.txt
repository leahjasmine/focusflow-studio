cmake_minimum_required(VERSION 3.15)
project(FocusFlowStudio LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_SOURCE_DIR}/include)

set(SOURCES
    src/StringUtils.cpp
    src/CollageArt.cpp
    src/AssetCache.cpp
    src/StudyScenes.cpp
    src/StudyTasks.cpp
    src/PomodoroTimer.cpp
    src/AmbientAudio.cpp
    src/MusicPlayer.cpp
    src/FileStorage.cpp
    src/StudyRoomManager.cpp
    src/InputDialog.cpp
    src/MainWindow.cpp
    src/main.cpp
)

add_executable(FocusFlowStudio WIN32 ${SOURCES})

if(MSVC)
    target_compile_options(FocusFlowStudio PRIVATE /utf-8 /W3)
    target_compile_definitions(FocusFlowStudio PRIVATE UNICODE _UNICODE NOMINMAX)
else()
    target_compile_options(FocusFlowStudio PRIVATE -finput-charset=UTF-8 -Wall)
    target_compile_definitions(FocusFlowStudio PRIVATE UNICODE _UNICODE NOMINMAX)
endif()

target_link_libraries(FocusFlowStudio PRIVATE gdiplus comctl32 comdlg32 gdi32 user32 winmm)

