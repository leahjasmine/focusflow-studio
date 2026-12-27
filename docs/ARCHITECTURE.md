# 代码结构与架构速览（ARCHITECTURE）

本文件用于帮助评审老师或协作者快速定位 FocusFlow Studio 的模块划分与面向对象设计。

## 一、目录结构
```text
FocusFlowStudio/
├── include/            13 个 C++17 头文件（类声明与多态接口）
├── src/                13 个 C++17 源文件（业务逻辑、渲染引擎与 Win32 UI）
├── data/               运行时持久化文件（tasks/history/config/playlist.dat）
├── docs/               UML 类图、测试用例、答辩提纲、FAQ 与本架构说明
├── build.bat           MSVC 一键批处理编译脚本
├── CMakeLists.txt      CMake 构建配置
├── FocusFlowStudio.sln Visual Studio 解决方案
└── FocusFlowStudio.dev Dev-C++ 工程文件
```

## 二、规模统计（源码实测）
- **类与结构体**：`27` 个 `class` + `11` 个 `struct`
- **入口文件**：`src/main.cpp` 仅 **`70` 行**（仅负责启动 GDI+、创建主窗口并兜底捕获 `const FocusException&`）

## 三、三套核心继承与多态体系
| 抽象基类 | 位置 | 虚析构 | 派生类 | 关键虚方法 |
| --- | --- | --- | --- | --- |
| `StudyScene` | `include/StudyScenes.h` | `virtual ~StudyScene() = default;` | `ExamDeskScene`、`RainyLibraryScene`、`AmberCafeScene`、`ForestBonsaiScene`、`MaydayCabinScene`、`FocusArchiveScene` | `getFocusScoreMultiplier()`、`renderCollageLogo()`、`renderAmbientMotion()`、`renderHeroTotem()` |
| `StudyTask` | `include/StudyTasks.h` | `virtual ~StudyTask() = default;` | `ExamSubjectTask`、`DailyHabitTask`、`MockPaperTask` | `validate()`、`onPomodoroCompleted()`、`getProgressSummary()`、`serializeExtra()` |
| `FocusException` | `include/Exceptions.h` | `virtual ~FocusException() noexcept = default;` | `InvalidInputException`、`FileStorageException`、`OutOfBoundsException`、`MediaPlaybackException` | `getErrorCode()` |

## 四、核心协作模块
- **`StudyRoomManager`**（`StudyRoomManager.h/.cpp`）：聚合 `std::vector<std::unique_ptr<StudyScene>>`、`std::vector<std::unique_ptr<StudyTask>>` 与各场景独立 `PomodoroTimer`；统一调度任务结算、场景切换与 `saveAll()`。
- **`FileStorage`**（`FileStorage.h/.cpp`）：封装 UTF-8 / 宽字符文件流读写与 UTF-8 BOM CSV 导出。
- **`Studio3D`**（`Studio3D.h/.cpp`）：三维透视相机 `Camera3D`、Blinn-Phong 双灯着色与画家算法渲染画布 `Studio3DCanvas`。
- **`CollageArt`**（`CollageArt.h/.cpp`）：美式多巴胺拼贴绘图与 `iOS Core` 圆角卡片、分段控件、阴影工具库。
- **`MainWindow` & `InputDialog`**：双页面（`HomeStage` / `SettingsHub`）双缓冲窗口、双静态底图预烘焙缓存、三层打卡防误触拦截与自绘输入弹窗。
- **`AmbientAudio` & `MusicPlayer`**：雨声白噪音/提示音合成与五月天音乐小木屋本地音频播放。
