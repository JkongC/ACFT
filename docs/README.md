# ACFT

ACFT 是个人自研的 C++23 游戏引擎原型。当前可用的功能为 Windows + MSVC 下的 2D 精灵 Sandbox：支持构建、六帧动画、鼠标点击移动、ESC 渐隐退出，以及位置保存与恢复。

> 类型：常驻 · 入口 ｜ 最近核对：`render_dev` @ `8852c22`，2026-12-20（Asia/Shanghai）

## 阅读指引

- **架构与运行方式**：读 [architecture.md](architecture.md) 开头的「一分钟版本」。
- **当前问题与边界**：读 [issues.md](issues.md) 的「仍需关注」。
- **文档规范**：读 [conventions.md](conventions.md)。
- **自定义 Sandbox**：读 [creating-a-sandbox.md](creating-a-sandbox.md)。
- **最近一轮记录**：[RED-01/02 残留清理执行快照](reviews/2026-12-20-red-cleanup.md#summary)。

## 当前状态

- **运行**：默认 Release Sandbox 已通过实测：启动、六帧动画、真实系统鼠标左键点击移动、顶部 80px 手形光标、ESC 渐隐退出、存档写入与重启恢复。
- **构建**：Visual Studio 2026 / v145 下 Release、Debug、Dist 均通过 clean Rebuild（0 error / 0 warning）。
- **最近完成**：RED-01/02 清理删除旧入口副本、空实现文件和无引用 API。4,201 项既有自测、三配置 clean Rebuild 与默认窗口回归均通过；详见[执行快照](reviews/2026-12-20-red-cleanup.md#summary)。
- **仍需关注**：其它线程组合、GLFW 跨线程架构债、跨线程事件、队列并发回收、VectorRef、深度/剔除/MSAA 等 6 项。逐项见 [issues.md](issues.md#active)。
- **支持边界**：验收范围仅限 Windows + MSVC v145 + 默认 Render-only 配置。UI、Maths 已冻结；RenderPipeline、FBO、Particle、Physics 未接线，不属于现有功能。

## 文档地图

常驻文档记录当前事实或操作步骤；其余为按时间排列的过程记录。

| 文档 | 主要内容 |
|---|---|
| [architecture.md](architecture.md) | 当前架构、构建运行、线程、事件、渲染、内存、序列化 |
| [issues.md](issues.md) | 仍需关注的问题、未验证边界、冻结范围、已关闭问题索引 |
| [conventions.md](conventions.md) | 文档类型、命名、引用与维护规则 |
| [creating-a-sandbox.md](creating-a-sandbox.md) | 从最小示例出发，新增自定义 Sandbox |
| [plan.md](plan.md) | 2026-12-19 的整理计划（已完成，归档） |

<a id="records"></a>
## 全部记录

### 2026-12-20 批次（按时间顺序）

| 批次 | 计划 | 执行快照 |
|---|---|---|
| 渲染与生命周期健壮性（REN-05、REN-07、RUN-07） | [计划](plans/2026-12-20-render-robustness.md) | [快照](reviews/2026-12-20-render-robustness.md#summary) |
| 事件信息与输入语义（EVT-04、EVT-05） | [计划](plans/2026-12-20-event-api.md) | [快照](reviews/2026-12-20-event-api.md#summary) |
| 序列化与缓冲区安全（SER-01） | [计划](plans/2026-12-20-serialization.md) | [快照](reviews/2026-12-20-serialization.md#summary) |
| 验证收口（ASan、高频回归；发现 SER-02） | [计划](plans/2026-12-20-verification.md) | [快照](reviews/2026-12-20-verification.md#summary) |
| SER-02 修复：IsReadable 的 EOF 状态 | [计划](plans/2026-12-20-ser-02.md) | [快照](reviews/2026-12-20-ser-02.md#summary) |
| 工具边界收口（MEM-06、MEM-07、EVT-03） | [计划](plans/2026-12-20-util-boundaries.md) | [快照](reviews/2026-12-20-util-boundaries.md#summary) |
| EVT-01 可选事件队列与 Scroll | [计划](plans/2026-12-20-evt-01.md) | [快照](reviews/2026-12-20-evt-01.md#summary) |
| 工具契约收尾（MEM-05、GEN-01、GEN-02） | [计划](plans/2026-12-20-utility-contracts.md) | [快照](reviews/2026-12-20-utility-contracts.md#summary) |
| REN-08 多行 Atlas UV 与 RGBA 归一化 | [计划](plans/2026-12-20-ren-08-textures.md) | [执行快照](reviews/2026-12-20-ren-08-textures.md#summary)、[显示补验](reviews/2026-12-20-ren-08-visual.md#summary) |
| REN-06 相机变换与视口 | [计划](plans/2026-12-20-ren-06-camera.md) | [快照](reviews/2026-12-20-ren-06-camera.md#summary) |
| RUN-06 60 Hz 固定步长 | [计划](plans/2026-12-20-run-06-frame-pacing.md) | [快照](reviews/2026-12-20-run-06-frame-pacing.md#summary) |
| RUN-06 验证补口 | [计划](plans/2026-12-20-run-06-verification-closure.md) | [快照](reviews/2026-12-20-run-06-verification-closure.md#summary) |
| 应用内坐标与指针语义（REN-11 DPI 切片） | [计划](plans/2026-12-20-application-coordinates.md) | [快照](reviews/2026-12-20-application-coordinates.md#summary) |
| GEN-04 日志、配置与 FPS 契约 | [计划](plans/2026-12-20-gen-04-contracts.md) | [快照](reviews/2026-12-20-gen-04-contracts.md#summary) |
| RED-01/02 残留清理 | [计划](plans/2026-12-20-red-cleanup.md) | [快照](reviews/2026-12-20-red-cleanup.md#summary) |

### 2026-12-19 归档

| 记录 | 内容 |
|---|---|
| [原审阅快照](reviews/2026-12-19.md) | 基线 `6ce6db6` 的完整审阅与原始问题清单（历史，不代表现状） |
| [决策补记](reviews/2026-12-19-decisions.md) | 五项确认决策 |
| [执行记录](reviews/2026-12-19-execution.md) | 12-19 第一轮修复、验证与边界 |
| [文档拆分方案](reviews/2026-12-19-doc-split.md) | 本轮文档拆分提案（已按其执行） |
| [提交记录](reviews/2026-12-19-commit.md) | 第一次整理的提交划分与验证 |
| [后续执行快照](reviews/2026-12-19-followup.md) | 文档拆分、build.bat、EVT-02、REN-02/03 |
| [鼠标复验补记](reviews/2026-12-19-mouse.md) | 真实系统鼠标点击与顶部光标复验 |

历史快照仅作证据，不改写结论；当前状态以本页、[architecture.md](architecture.md) 与 [issues.md](issues.md) 为准。
