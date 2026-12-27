# FocusFlow Studio · 美式多巴胺考研自习室 & 五月天 MojoFamily 音乐木屋

> **《（C++）程序设计》课程综合设计项目**  
> 全局采用 **美式多巴胺海报艺术（American Dopamine Poster）+ 美式复古餐厅奶油红白棋盘格 + 自研 `Studio3D` 三维动态潮玩建模 + Apple `iOS Core` 清爽毛玻璃 UI** 视觉体系，搭配 **Mac 苹果风加粗分级字体排版与大号矢量图标**；底层基于纯正 C++17 面向对象 **3 套继承与多态体系（共 27 个职责清晰的 `class` + 11 个辅助 `struct`）**、6 大主题场景、分场景独立番茄钟与双重防刷拦截、`<fstream>` 四文件全操作实时自动持久化、4 类自定义异常处理、本地 MP3/WAV 播放与细雨白噪音合成，以及双缓冲零卡顿渲染引擎。

---

## 一、 个人信息与仓库地址

| 项目 | 内容 |
| :--- | :--- |
| **课程名称** | （C++）程序设计 |
| **系统名称** | FocusFlow Studio —— 美式多巴胺考研自习室 & 五月天 MojoFamily 音乐木屋 |
| **小组成员 1** | 李文清（学号：`202405318107` · 专业班级：`数字媒体技术 241 班` · Gitee：https://gitee.com/leahjasmine · GitHub：https://github.com/leahjasmine） |
| **小组成员 2** | 项甜甜（学号：`202405318115` · Gitee：https://gitee.com/xtiantian784 · GitHub：https://github.com/xtiantian784-ui） |
| **GitHub 仓库** | https://github.com/leahjasmine/focusflow-studio |
| **Gitee 仓库** | https://gitee.com/leahjasmine/focusflow-studio |
| **开发与运行环境** | Windows 10/11 · C++17 · MSVC（Visual Studio 2022/2026）或 MinGW `g++` · 原生 Win32 + GDI+ |

---

## 二、 系统功能与核心亮点

1. **六大策划场景 + 自研 `Studio3D` 动态建模 + 阻尼弹簧转台切换**
   - 自研纯 C++ 三维透视投影与双灯 Blinn-Phong 高光着色引擎（`Camera3D` + `Studio3DCanvas`），支持鼠标跟随 3D 视差倾斜、点击弹性反馈与阻尼弹簧旋转切换动画：
     - **深夜考研室 (`EXAM` · 50m 真题深潜舱)**：美式复古餐厅奶油瓷砖底 + 红白棋盘格腰线 + 樱桃红徽章 + 3D 撞色机械小键盘（9 颗动态按压键帽，积分加成 `×1.25`）。
     - **雨夜图书馆 (`FLOW` · 90m 全真模考舱)**：3D 双层 `5.12 MB` 复古软盘（动态滑动金属滑盖与涂鸦标签，积分加成 `×1.30`）。
     - **早咖自习舱 (`CAFE` · 25m 早咖快冲舱)**：电光柠檬黄海报 + 3D 钴蓝镂空收纳箱与多巴胺物件（积分加成 `×1.15`）。
     - **绿植储物柜 (`CLUB` · 40m 记忆复盘舱)**：3D 多层钥匙扣挂件（金属圆环、红星纸标、三星吊坠与半透明磨砂亚克力行李牌，积分加成 `×1.20`）。
     - **五月天音乐屋 (`5525` · MojoFamily 小木屋)**：3D 森林木屋，点击木门沿门轴推开并播放音乐，支持导入本地 `.mp3 / .wav`。
     - **时光总览馆 (`TOTAL` · `ALL IN SUMMARY!`)**：3D `FOCUS TERMINAL 3000` Y2K CRT 显示器，屏幕弹窗直接汇总累计专注总时长、番茄数与四科分布。
2. **Apple `iOS Core` 清爽高级 UI 体系**
   - **主页悬浮顶栏**：`MESSAGES` 风格番茄总时长通知胶囊、雨声开关胶囊、`🔍 |` 搜索框风格考研倒计时胶囊、曜石黑「任务与设置 ›」入口胶囊。
   - **主页底部坞**：Apple Music 卡片样式，集成 `25m | 50m | 90m` 黑色连体分段条（含 `▼` 指针）、细进度条与实心圆点滑块 `●` 及左右时间戳（`0:00 / -50:00`）。
   - **控制中心面板**：暖奶油外框 + 纯白 macOS/iOS Sheet 主卡、双色天蓝 `DAYS TO EXAM` 小组件、黑白连体分段标签与科目筛选栏、体育场雨声胶囊、`FOCUS ARCHIVE` 通知导出卡、`🔍 |` 输入胶囊、圆形 iOS 勾选清单及 `03 专注汇总` KPI 看板。
3. **分场景独立计时与双重专注防刷拦截**
   - 四个自习舱各自持有独立的 `PomodoroTimer` 实例；专注进行中切换场景或关闭窗口均弹出防误触二次确认。
   - 点击「完成本轮打卡」执行**三重防刷拦截**：① 未开始计时（`0s`）硬拦截；② 专注不足 `3 分钟（180s）` 硬拦截；③ 满 `3 分钟` 提前结束弹窗默认「否」，确认后仅按实际已专注分钟数折算积分与时长。
4. **全操作实时 `<fstream>` 持久化、Excel 周报导出与异常处理**
   - 切换场景、修改番茄时长、修改考研目标日、增删改任务、完成打卡与导入歌单**每次操作都会立即调用 `saveAll()` 自动落盘**保存至 `data/tasks.dat`、`history.dat`、`config.dat`、`playlist.dat`（兼容 Windows 中文路径）。
   - 一键导出带 UTF-8 BOM 的 `.csv` Excel 考研周报（含「零、考研专注总览汇总」与全部明细流水）。
   - 封装 4 类自定义异常并在顶部菜单提供「异常机制演示(&E)」一键触发验证；`InputDialog` 已升级为 `520×230` 双行自适应弹窗，完整清晰无文字截断。
5. **零外部资源依赖与双缓冲极速渲染**
   - 单文件 `FocusFlowStudio.exe` 零外部图片/字体/库依赖，双击即用；持久化 `HBITMAP` 后备缓冲 + 双静态底图预烘焙缓存保证流畅无闪烁。

---

## 三、 目录结构说明

```text
FocusFlowStudio/
├── include/                  # 13 个模块化 C++ 头文件（27 个 class + 11 个 struct）
├── src/                      # 13 个 C++ 实现文件（main.cpp 仅 70 行）
├── data/                     # 自动持久化数据目录（tasks/history/config/playlist.dat）
├── docs/                     # UML 高清类图（uml_class_diagram.png）
├── build.bat                 # 一键 MSVC/MinGW 编译脚本
├── CMakeLists.txt            # CMake 构建工程文件
├── FocusFlowStudio.sln       # Visual Studio 解决方案
├── FocusFlowStudio.vcxproj   # Visual Studio 工程文件
├── FocusFlowStudio.dev       # Dev-C++ 工程文件
├── FocusFlowStudio.exe       # 已编译好的单文件可执行程序
├── README.md                 # 本说明文档
├── 设计文档.md                # 面向对象系统设计文档
└── FocusFlowStudio_课程设计提交文档.docx  # 最终合并提交版 Word 文档
```

---

## 四、 编译与运行步骤

1. **一键脚本编译（推荐）**：双击项目根目录下的 `build.bat`，自动调用本机 MSVC 或 MinGW 编译器生成 `FocusFlowStudio.exe`，双击即可运行。
2. **Visual Studio 2022 / 2026**：打开 `FocusFlowStudio.sln`，选择 `Release | x64` 或 `Debug | x64`，按 `Ctrl + F5` 编译运行。
3. **Dev-C++ / CMake**：打开 `FocusFlowStudio.dev` 按 `F11` 编译运行，或使用 `CMakeLists.txt` 构建。

---

## 五、 操作说明与快捷键

| 操作 | 触发方式 |
| :--- | :--- |
| 切换 6 大场景 | 主页点击底部场景徽章、左右箭头，或按数字键 **`1` ~ `6`** |
| 开始/暂停番茄钟 / 推开木门 | 点击底部主按钮，或按 **`Space`（空格键）** |
| 打开/返回控制中心 | 点击右上角 **「任务与设置 ›」** / **「← 返回自习室」**，或按 **`Tab` / `Esc`** |
| 修改考研目标日倒计时 | 点击顶栏考研倒计时胶囊、控制中心 `DAYS TO EXAM` 卡片或菜单「番茄钟设置」（自动存档） |
| 查看累计专注总时长 | 切换至场景 **`6` 时光总览馆**，或点击左上角 **`番茄 · 总时长`** 胶囊进入 `03 专注汇总` |
| 调整当前自习室时长 | 点击底部坞 `25m / 50m / 90m`，或在控制中心点 `自定` 输入分钟数（自动存档） |
| 快速新建任务 | 在控制中心输入胶囊中输入任务后按 **`Enter`**，或点击「＋ 记入手账」（自动存档） |
| 立即保存 / 导出 CSV 周报 | **`Ctrl + S`** 立即保存全部存档；**`Ctrl + E`** 一键导出 Excel CSV 专注周报 |
| 演示异常处理机制 | 点击顶部菜单 **「异常机制演示(&E)」**，可触发非法输入、文件读取失败与越界访问异常 |

---

## 六、 双人小组职责分工

| 成员 | GitHub 账号 | 核心负责模块与面向对象类 |
| :--- | :--- | :--- |
| **李文清**（核心与架构） | Gitee：`leahjasmine` / GitHub：`leahjasmine` | 整体面向对象架构设计、`StudyScene` 六大场景多态体系、`Studio3D` 三维动态建模引擎、`CollageArt` 与 `iOS Core` UI 组件库、`MaydayCabinScene` 与 `MusicPlayer` / `AmbientAudio`、中文路径 `<fstream>` 修复、双缓冲预烘焙性能优化与三重打卡防刷拦截 |
| **项甜甜**（协作与功能） | Gitee：`xtiantian784` / GitHub：`xtiantian784-ui` | CSV 考研周报汇总统计表导出、全局快捷键（`1~6` / `Ctrl+S` / `Ctrl+E`）、番茄钟百分比文案与窗口关闭防误触保护、深夜考研室美式复古餐厅配色更新、日期弹窗排版与全操作实时存档完善、小组分工文档整理 |
