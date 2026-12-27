# FocusFlow Studio 边界测试用例与代码审查核对表

本清单基于系统当前源码逐项整理，覆盖文件流持久化、多态继承安全、番茄钟打卡防误触拦截、考研日期校验与三维渲染缓存五大模块。

## 一、文件流持久化与异常捕获（`FileStorage.cpp`）

| 编号 | 测试场景 | 操作 / 输入 | 预期结果 | 对应源码 / 备注 |
| --- | --- | --- | --- | --- |
| TC-01 | Windows 中文路径启动与保存 | 将可执行文件放到 `D:\桌面\考研测试\` 并运行 | 正常创建/读取 `data\tasks.dat`、`history.dat`、`config.dat`、`playlist.dat`，无乱码 | MSVC 下 `openOutFile` / `openInFile` 通过 `StringUtils::toWide` 转宽字符打开 |
| TC-02 | CSV 导出中文编码 | 点击导出 CSV 考研周报，用 Excel 打开 | 文件带 UTF-8 BOM，中文表头与任务名不乱码 | `FileStorage::exportReportCsv` |
| TC-03 | 文件只读或无权限写入 | 将 `data\tasks.dat` 设为只读后触发存档 | 抛出 `FileStorageException`（错误码 `ERR_FILE_STORAGE`） | 已知待改进项：`WM_CLOSE` 与 `completeCurrentFocusSession` 建议补显式 `try-catch` |
| TC-04 | 启动读取异常兜底 | 损坏 `data\tasks.dat` 字段列数或启动时无法打开 | `main.cpp:48` 捕获 `const FocusException&` 并弹窗提示 | 非 MSVC（MinGW）分支建议同步改用宽路径打开 |

## 二、继承体系虚析构与多态安全（`StudyScenes.h` / `StudyTasks.h` / `Exceptions.h`）

| 编号 | 核查项 | 预期标准 | 当前源码核查结论 |
| --- | --- | --- | --- |
| TC-05 | `StudyScene` 虚析构 | 公有虚析构函数 | `include/StudyScenes.h:55`：`virtual ~StudyScene() = default;` |
| TC-06 | `StudyTask` 虚析构 | 公有虚析构函数 | `include/StudyTasks.h:31`：`virtual ~StudyTask() = default;` |
| TC-07 | `FocusException` 虚析构 | 公有虚析构 + `noexcept` | `include/Exceptions.h:19`：`virtual ~FocusException() noexcept = default;` |
| TC-08 | 所有权与对象切片 | `std::unique_ptr` 管理、`const&` 捕获异常 | `scenes_` / `tasks_` 均为 `std::vector<std::unique_ptr<...>>`；全部 `catch` 均按引用捕获 |
| TC-09 | 多态派发结算 | 调用 `boundTask->onPomodoroCompleted(mins)` 无切片 | `src/StudyRoomManager.cpp:348` 按基类指针动态派发 |

> 已知待改进项：`StudyRoomManager.cpp:331` 取场景倍率时使用 `getActiveScene()`，而计时器 `getTimer()` 在音乐屋/总览馆下会回退至 `lastStudySceneIndex_`，两者可统一为 `getActiveStudyScene()`。

## 三、番茄钟打卡防误触拦截（`MainWindow::actionCompleteCurrentPomodoro`）

| 编号 | 已专注时长 | 入口路径 | 预期弹窗与行为 | 结算分钟数 | `saveAll()` 落盘 |
| --- | --- | --- | --- | --- | --- |
| TC-10 | `0` 秒 | 点击完成打卡 | 警告框「专注打卡拦截 · 尚未开始计时」并直接返回 | 不结算 | 不执行 |
| TC-11 | `179` 秒（2 分 59 秒） | 点击完成打卡 | 警告框「专注打卡拦截 · 时长未达标」并提示 `2 分 59 秒` | 不结算 | 不执行 |
| TC-12 | `180` 秒（3 分 00 秒，且剩余 > 0） | 点击完成打卡 | 二次确认「提前结束打卡确认」（默认焦点在「否」）；点「是」才结算 | `3` 分钟（整除截断） | 点「否」不落盘；点「是」立即落盘 |
| TC-13 | 自然倒计时归零 | `WM_TIMER` → `onPomodoroSecondTick()` | 无拦截弹窗，播放提示音、结算落盘后弹完成报告 | `focusMinutes_` 完整设定值 | 立即落盘 |

> 已知待改进项：`ShortBreak`（课间休息）阶段尚未与 `FocusSession` 结算隔离，建议后续加阶段判断。

## 四、考研日期校验与即时存档（`StringUtils::calcDaysUntil` & `InputDialog`）

| 编号 | 输入日期 | 预期返回值 | 预期提示 / 行为 |
| --- | --- | --- | --- |
| TC-14 | `2028-02-29`（闰年） | `true` | 校验通过并算出正整数剩余天数（如以 `2026-12-27` 为基准为 `429` 天） |
| TC-15 | `2026-02-29`（平年） | `false` | 提示「该月份不存在此日期（天数越界）」 |
| TC-16 | `2027-13-01`（非法月） | `false` | 提示「月份数值越界（01~12）」 |
| TC-17 | `2026-12-20`（已过去日期） | `true` | 静默钳位为 `0` 天（允许保留过去目标日显示「冲刺 0 天」） |
| TC-18 | `""`（空字符串） | `false` | 提示「目标日期格式必须严格为 YYYY-MM-DD（例如 2026-12-20）」 |
| TC-19 | `InputDialog` 点击确定 | 保存并刷新 | 更新 `config_.examDate`、同步全场景快照、落盘并刷新主画面胶囊；点取消/× 不改动 |

> 已知优化点：`MainWindow.cpp:2274` 在 `setExamTargetDate()` 内部已调用 `saveAll()` 后又多调用了一次 `saveAll()`，可删去冗余一次。

## 五、三维画家算法与双静态底图缓存（`Studio3D.cpp` & `MainWindow.cpp`）

| 编号 | 核查场景 | 当前实现机制 | 已知注意事项 |
| --- | --- | --- | --- |
| TC-20 | 3D 轮播切换场景 | `sortZ = 顶点相机 Z 均值 + depthBias` + `std::stable_sort` | 早咖收纳筐、深夜考研室底座、音乐屋屋顶等固定正负偏置，大角度翻转背面时可能出现反遮挡 |
| TC-21 | 页面滑动切换 | 过渡期先用 `AppleBg()` 清屏，再绘制预烘焙底图与前景卡片 | 无残影；底图坐标使用 `static_cast<int>(slideOffsetX)`，前景使用浮点坐标，过渡期最多存在 `1px` 偏移 |
| TC-22 | 窗口连续拖拽缩放 | 按 `(sceneIndex, w, h)` 缓存两张 `PixelFormat32bppPARGB` 位图 | 高频缩放时会反复重建底图，建议在窗口尺寸变更节流或分多槽缓存上继续优化 |
| TC-23 | 主舞台静止状态 | `stopAnimTimerIfSettled()` 在 `HomeStage` 可见时保持 `16ms` 定时器运行 | 维持 3D 悬停视差与律动，代价是静止时仍以 ~60 FPS 刷新 |
