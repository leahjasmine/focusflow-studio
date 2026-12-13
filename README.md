# FocusFlow Studio v3.0 · 考研手账自习室 & 五月天 5525 MojoFamily 音乐木屋

> **《（C++）程序设计》课程综合设计项目**  
> 采用 **Ins 独立杂志网格手账（Editorial Zine Grid）** 与 **手绘涂鸦插画拼贴** 视觉美学；底层基于纯正 C++ 面向对象双继承多态架构（共 **19 个职责清晰的类**、`<fstream>` 四文件自动持久化、4 类自定义异常处理、多轨分解和弦音乐合成 + MCI 本地 MP3 播放器，以及 `AssetCache` 32bppPARGB 位图缓存与按需 60FPS 零卡顿渲染管线）。

---

## 一、 个人信息（提交前请补充完善）

| 项目 | 内容 |
| :--- | :--- |
| **课程名称** | （C++）程序设计 |
| **系统名称** | FocusFlow Studio —— 考研手账自习室与五月天 5525 音乐木屋 |
| **小组成员 1** | 李文清（学号：`[请填写学号]` / 班级：`[请填写班级]`） |
| **小组成员 2** | `[单人组可删去此行；双人组请补充组员姓名与学号]` |
| **GitHub 仓库** | https://github.com/leahjasmine/focusflow-studio |
| **Gitee 仓库** | `[推送至 Gitee 后在此粘贴仓库链接]` |
| **开发工具与环境** | Windows 10/11 · C++14/17 · Visual Studio 2022/2026 或 Dev-C++ |

---

## 二、 v3.0 系统核心亮点

1. **11 张真实手绘涂鸦 Logo 与复古画报插画素材（`assets/`）**
   - 彻底告别生硬矢量拼图，全量接入 5 枚手绘涂鸦场景贴纸 Logo（`logo_exam.jpg`、`logo_rain.jpg`、`logo_cafe.jpg`、`logo_grove.jpg`、`logo_mayday.jpg`）与 6 张 4:3 复古水粉/杂志插画主视觉（`hero_exam.jpg`、`hero_rain.jpg`、`hero_cafe.jpg`、`hero_grove.jpg`、`cabin_closed.jpg`、`cabin_open.jpg`）。
   - **五月天 5525 MojoFamily 音乐小木屋**：屋外插画展现 `MOJO CABIN 5525` 雪松木屋与胡萝卜吉祥物「卜卜」；点击木门后触发平滑双门对开动画，显现屋内戴耳机挥舞蓝色荧光棒的五色微笑球团伙伴、黑胶唱机与暖色串灯，同时自动播放音乐。
2. **Ins 独立杂志手账网格设置页 + 原生自绘手账本列表**
   - 主界面保持 **100% 全屏纯净沉浸舞台**，点击右上角按钮（或按 `Tab`）滑入独立设置页，点击返回（或按 `Esc`）滑回主舞台。
   - 设置页去除 AI 圆角塑料感，采用暖棉纸色底色、1.8px 锐利黑墨线边框、硬边印刷投影、四格色块日历顶栏与自定义绘制的原生 Win32 列表控件（`LISTBOX` + `LBS_OWNERDRAWFIXED`，44px 行高横线手账纸 + 红色竖向装订线 + `Georgia` 编号）。
3. **零卡顿性能优化（`AssetCache` + 持久化双缓冲 + 按需定时器）**
   - 新增单例 `AssetCache` 类：启动时将 `assets/` 下全部插画预解码为原生 `PixelFormat32bppPARGB` 位图并按目标尺寸缓存（含邮票/画报边框预合成），渲染时直接 `1:1` 最近邻极速贴图。
   - `MainWindow` 采用仅在 `WM_SIZE` 重建的持久化 `HBITMAP` 后备缓冲 `backDC_`/`backBmp_`、仅在切场景/缩放时重绘一次的静态背景缓存 `stageBackdropCache_`，以及按需启停的 60FPS 动画定时器，静止状态下 0% 空闲 CPU 占用，场景切换与页面滑动流畅不卡顿。
4. **内置五月天氛围和弦伴奏 + 本地真实 `.mp3` 导入与 `<fstream>` 四文件持久化**
   - `MusicPlayer` 内置 4 首多声部和弦伴奏，并支持通过 Windows MCI 引擎导入电脑中的 `.mp3` / `.wav` / `.wma` 曲目，歌单自动持久化至 `data/playlist.dat`。
   - `FileStorage` 自动保存 `tasks.dat`、`history.dat`、`config.dat`、`playlist.dat`，支持导出 UTF-8 `.csv` 专注周报。

---

## 三、 编译与运行步骤

1. **一键脚本编译**：双击根目录下的 `build.bat`，自动编译全部 13 个 `.cpp` 源文件并生成 `FocusFlowStudio.exe`，双击运行即可（需同目录保留 `assets/` 文件夹）。
2. **Visual Studio 2022 / 2026**：打开 `FocusFlowStudio.sln`，选择 `Release | x64`，按 `Ctrl + F5`。
3. **Dev-C++**：打开 `FocusFlowStudio.dev`，按 `F11` 编译运行。

---

## 四、 快捷操作指南

- **全屏主舞台 <-> 独立设置中心切换**：主舞台点击右上角设置按钮或按 **`Tab` 键**进入 Ins 手账网格设置页；点击左上角返回按钮或按 **`Esc` 键**返回主舞台。
- **推开五月天 5525 小木屋**：点击底部第 5 枚 `5525` 五色微笑球贴纸 Logo 切入木屋场景，再点击中央木屋或控制按钮（/按 **`空格键`**）推开门扉聆听音乐；切歌、导入 `.mp3` 均可在主舞台音乐票根或设置页 `02 木屋唱片架` 完成。
- **考研专注与任务秒加**：在前 4 个自习室场景下按 **`空格键`** 开始/暂停番茄钟；在设置页 `01 冲刺手账` 选择科目标签、输入任务按 **`回车键`** 秒加待办。
