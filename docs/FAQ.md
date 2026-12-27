# 编译运行与常见问题排查（FAQ）

## 1. 怎么最快运行程序？
将提交包 `2_源代码与工程文件.zip` **完整解压**到任意文件夹（不要在压缩包预览窗口里直接双击），进入 `01_程序与运行文件/` 后双击 `FocusFlowStudio.exe` 即可运行。

## 2. 重新编译有哪些方式？
进入 `02_源代码与工程文件/` 目录，任选一种：
- **Visual Studio 2022 / 2026**：打开 `FocusFlowStudio.sln`，选择 `x64 | Release` 生成解决方案。
- **批处理一键编译**：在「Developer Command Prompt for VS」中执行 `build.bat`。
- **CMake**：执行 `cmake -B build && cmake --build build --config Release`。
- **Dev-C++**：打开 `FocusFlowStudio.dev` 编译运行（注意编译器需开启 `-std=c++17`）。

## 3. 放在桌面或中文文件夹里打不开存档怎么办？
- 程序已针对 Windows MSVC 环境处理了中文路径（如 `D:\桌面\`），可正常创建和读写 `data\*.dat`。
- 若提示 `[文件流持久化异常]`：请检查当前目录是否有写入权限、是否被杀毒软件拦截，或者 `data\` 目录下某 `.dat` 文件是否被设成只读/被其他程序占用。

## 4. 如何重置测试数据？
关闭程序后，删除 `01_程序与运行文件\data\` 目录下的 `tasks.dat`、`history.dat`、`config.dat`（或备份后删除），重新启动程序会自动初始化默认考研任务与演示流水。

## 5. 导出 CSV 用 Excel 打开乱码怎么办？
系统导出的 CSV 文件头已写入 UTF-8 BOM（`0xEF 0xBB 0xBF`），正常情况下 Excel 双击即可正确显示中文。若用老版本 WPS/Excel 仍乱码，可通过「数据 → 从文本/CSV → 选择 UTF-8 (65001)」导入。

## 6. 快捷键有哪些？
- 数字键 **`1` ～ `6`**：快速切换六大自习室/总览场景
- **`Ctrl + S`**：立即保存全部数据
- **`Ctrl + E`**：导出 CSV 考研周报

## 7. Gitee 和 GitHub 仓库怎么保持同步？
- 仓库为双端镜像：
  - Gitee：https://gitee.com/leahjasmine/focusflow-studio
  - GitHub：https://github.com/leahjasmine/focusflow-studio
- 建议成员统一在 **GitHub** 提交改动，然后由管理员在 Gitee 仓库名旁点击同步刷新按钮 `↻` 即可无冲突同步；如果在 Gitee 上直接网页新建/修改了文件，则**不要**再点「强制从 GitHub 同步」，以免覆盖 Gitee 端新增提交。
