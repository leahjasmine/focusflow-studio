# 团队协作与贡献指南（CONTRIBUTING）

欢迎参与 **FocusFlow Studio** 维护与改进！为保持双端仓库（GitHub 与 Gitee）提交记录整洁、可追溯，请遵循以下规范。

## 一、成员与仓库地址
- **GitHub 主仓库**：https://github.com/leahjasmine/focusflow-studio
- **Gitee 开源镜像**：https://gitee.com/leahjasmine/focusflow-studio
- **核心与技术负责（管理员）**：李文清（`202405318107`）— `leahjasmine`
- **协作与功能完善（开发者）**：项甜甜（`202405318115`）— Gitee `xtiantian784` / GitHub `xtiantian784-ui`

## 二、推荐提交流程（避免双端冲突）
1. 优先在 **GitHub** 仓库拉取最新 `master` 分支并提交改动。
2. 每次提交只做一类清晰改动，commit message 使用约定式前缀：
   - `feat:` 新增功能
   - `fix:` 修复问题
   - `docs:` 文档与说明补充
   - `style:` 配色、排版或 UI 样式调整
   - `refactor:` 结构重构
   - `chore:` 协议、配置或工程维护
3. GitHub 推送完成后，由管理员在 Gitee 仓库名旁点击同步刷新按钮 `↻`，即可将提交完整镜像至 Gitee。
4. 若曾在 Gitee 网页端直接新建/修改文件，请勿再点击「强制从 GitHub 同步」，以免覆盖 Gitee 端提交。

## 三、代码与文档提交前自检
- 修改 `.h` / `.cpp` 后请在 MSVC（`build.bat` 或 `FocusFlowStudio.sln`）下确认 **0 错误 0 警告**通过编译。
- 新增或删除源文件时，请同步更新 `build.bat`、`CMakeLists.txt`、`FocusFlowStudio.vcxproj` 与 `FocusFlowStudio.dev`。
- 切勿提交临时文件（如 Word 的 `~$*.docx`、`*.tmp`、本地编译产物 `build_obj/`）。
