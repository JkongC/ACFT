# ACFT 项目记录

> 新增、拆分或移动文档前，请先阅读 [文档约定](conventions.md)。

## 当前状态

- 记录日期：2026-12-20（Asia/Shanghai）
- 代码基线：分支 `render_dev`，`8852c22`（2026-12-20 RED-01/02 残留清理；前序 `f960749` GEN-04 日志/配置契约、`c5301e8` 应用内坐标与指针语义、`7f5a3c7` RUN-06 验证补口文档、`47740bb` RUN-06 执行、`9c75f15` REN-06 执行、`2c01438` REN-08 执行、`e6f7e3d` 工具契约收尾、`ef710fe` EVT-01 执行、`d30bce3` 工具边界收口、`65efd4f` SER-02 修复、`16f905f` 序列化安全提交、`7a670fc`、`9148bbc`、`ee2971b`、`62b916b`，原审阅基线 `6ce6db6`）
- 最新记录：[RED-01/02 残留清理执行快照](reviews/2026-12-20-red-cleanup.md#summary)；此前有[GEN-04 日志/配置契约执行快照](reviews/2026-12-20-gen-04-contracts.md#summary)、[应用内坐标与指针语义执行快照](reviews/2026-12-20-application-coordinates.md#summary)、[RUN-06 验证补口执行快照](reviews/2026-12-20-run-06-verification-closure.md#summary)、[RUN-06 固定步长执行快照](reviews/2026-12-20-run-06-frame-pacing.md#summary)、[REN-06 相机执行快照](reviews/2026-12-20-ren-06-camera.md#summary)、[REN-08 显示补验](reviews/2026-12-20-ren-08-visual.md#summary)、[REN-08 执行快照](reviews/2026-12-20-ren-08-textures.md#summary)、[工具契约收尾执行快照](reviews/2026-12-20-utility-contracts.md#summary)、[EVT-01 执行快照](reviews/2026-12-20-evt-01.md#summary)、[工具边界收口执行快照](reviews/2026-12-20-util-boundaries.md#summary)、[SER-02 修复执行快照](reviews/2026-12-20-ser-02.md#summary)、[验证收口执行快照](reviews/2026-12-20-verification.md#summary)、[序列化与缓冲区安全执行快照](reviews/2026-12-20-serialization.md#summary)、[事件信息与输入语义执行快照](reviews/2026-12-20-event-api.md#summary)、[渲染健壮性执行快照](reviews/2026-12-20-render-robustness.md#summary)、[鼠标复验补记](reviews/2026-12-19-mouse.md#summary)、[后续执行快照](reviews/2026-12-19-followup.md#summary)、[提交记录](reviews/2026-12-19-commit.md#summary)与[执行记录](reviews/2026-12-19-execution.md#summary)
- 构建：Visual Studio 2026 / v145 下 Release、Debug 与 Dist 均 clean Rebuild 通过（0 error / 0 warning）；[build.bat](../build.bat) 默认使用 `--cc=msc-v145 vs2022`
- 运行：默认 Release Sandbox 启动、六帧动画、真实系统鼠标左键点击移动、顶部 80px 手形光标、ESC 退出、保存与重启恢复均已实测
- 验收边界：只验收 Windows + MSVC + 默认 `ACFT_RENDER_THREAD`；UI/Maths 源码保留但不参与构建；GLFW 跨线程仍是 `RUN-05` 已知架构债
- 已修问题：`EVT-02`、`REN-02`、`REN-03`（2026-12-19）；`REN-05`、`REN-07`、`RUN-07`（2026-12-20）；`EVT-04`、`EVT-05`（2026-12-20 事件批次）；`SER-01`（2026-12-20 序列化批次）；`SER-02`（2026-12-20 修复批次）；`MEM-06`（2026-12-20 工具边界批次）；`EVT-01`（2026-12-20 EVT-01 批次）；`MEM-05`、`GEN-01`、`GEN-02`（2026-12-20 工具契约批次）；`REN-08`（2026-12-20 REN-08 批次）；`REN-06`（2026-12-20 REN-06 批次）；`RUN-06`（2026-12-20 RUN-06 批次）；`GEN-04`（2026-12-20 GEN-04 批次）；`RED-01`、`RED-02`（2026-12-20 RED 清理批次）。其余状态以 [issues.md](issues.md) 为准
- 验证：2026-12-20 完成临时 MSVC ASan Release / Debug 自测（各 4,076 checks）与普通 Release `--scale=200` 高频回归（19.35 s / 800,076 checks）；受控越界探针确认 ASan 生效；未改生产代码
- SER-02：`IsReadable` 的 EOF 状态副作用已修；新增 16 条断言后全套 4,092 checks 在 Release / Debug 通过，最终 clean Rebuild 0 error / 0 warning（见[SER-02 修复执行快照](reviews/2026-12-20-ser-02.md#summary)）
- 工具边界：`MEM-06` 已修（ObjectPool 地址边界/回退块/重复释放）；`MEM-07`、`EVT-03` 只做无选型清理，边界仍 open。selftest 4,097 checks（见[工具边界收口执行快照](reviews/2026-12-20-util-boundaries.md#summary)）
- EVT-01：默认同步回调未改；补全可选手动事件队列、恢复 `ScrollCallback`、resize 每帧排空取最新。4,115 checks、实窗探针与最终 clean Rebuild 通过（见[EVT-01 执行快照](reviews/2026-12-20-evt-01.md#summary)）
- 工具契约收尾：`MEM-05` 指针辅助、`GEN-01` Timer/ScopedTimer 与 MathHelper include、`GEN-02` 线程安全 UUID 已修；4,135 checks、实窗 smoke 与最终 clean Rebuild 通过（见[工具契约收尾执行快照](reviews/2026-12-20-utility-contracts.md#summary)）
- REN-08：多行 Atlas V 带改为按写入顺序、`Image` 加载统一转 RGBA 并对非 RGBA 源记 warn；4,143 checks、ASan Release 与最终 clean Rebuild 通过（见[REN-08 执行快照](reviews/2026-12-20-ren-08-textures.md#summary)）
- REN-08 显示补验：真实窗口中 2×2、3 通道 PPM 图集四色显示/象限正确，CUA 截图 + Pillow 像素核对，4 条转换 warn；复原后 clean Rebuild 与默认截图未变（见[REN-08 显示补验](reviews/2026-12-20-ren-08-visual.md#summary)）
- REN-06：正交相机的世界空间旋转/缩放与 `AppPosToWorldPos`（REN-06 时名 `WindowPosToWorldPos`）逆变换、`PerspectiveCamera` 补齐、相机视口尺寸改取实际 `SetWindowDrawArea` 尺寸已修；4,166 checks、+90° 实窗旋转/中心点击探针与最终 clean Rebuild 通过（见[REN-06 执行快照](reviews/2026-12-20-ren-06-camera.md#summary)）
- RUN-06：默认 Render-only 主循环改为 **60 Hz 固定步长**（16.666666 ms/步、100 ms 补帧上限、`steady_clock` 累加后 sleep 到下一步）；4,177 checks、实窗探针平均间隔 16.663 ms、最终 clean Rebuild 通过（见[RUN-06 执行快照](reviews/2026-12-20-run-06-frame-pacing.md#summary)）
- RUN-06 验证补口：复用 4,177-check selftest，补跑 ASan Debug（4,177 checks / 1,092 ms）与 Release `--scale=10` / `--scale=200`（40,177 / 800,177 checks）均 0 failure、exit 0、stderr 空；复原后 Release / Debug clean Rebuild 0 diagnostics，默认 Sandbox 截图 / Escape / 16 字节存档 hash 正常（见[验证补口执行快照](reviews/2026-12-20-run-06-verification-closure.md#summary)）
- 应用内坐标与指针语义（REN-11 的 DPI 切片）：`ApplicationPosition` / `GetCursorPos` / `MousePosInfo` 统一为应用内坐标（左上原点、framebuffer 像素，不随显示缩放）；`AppPosToWorldPos` 仅作相机场景反算；`SetCursorCaptured` / `IsCursorCaptured` 使用 GLFW 隐藏抓取的虚拟位置。新增 6 checks（4,183 总数）、ASan Release、`--scale=10/200`、200% 实窗未捕获/捕获探针与最终 clean Rebuild 通过（见[应用内坐标执行快照](reviews/2026-12-20-application-coordinates.md#summary)）
- GEN-04：`ACFT_LOG_FATAL` 为不可返回（有日志 critical+flush，所有构建 exit 1），`Logger::Init` 幂等与非致命空 logger 安全，GL 日志按 info/warn/error 分级；7 个 Config setter 锁后返回 false、保持原值并记 warn，删无消费者 texture path API；FPS 保持默认关闭的显式诊断，Dist 仍有意无日志。18 条新 checks（4,201 总数）、ASan Release、`--scale=10/200`、Release/Debug/Dist clean Rebuild、默认及 Dist 实窗 Escape/存档回归通过（见[GEN-04 执行快照](reviews/2026-12-20-gen-04-contracts.md#summary)）
- RED-01/02 残留清理：删除旧 `ACFT/include/ACFTEngine.h`、空 `Application.cpp`、无消费者 `Base_glm.ixx`，以及 `AppExisted`/`SetPrimitive`/`Atlas::AddTexture(Image&&)` 等无引用 API；保留 `ACFT/src/ACFTEngine.h`、冻结 Maths 的 `Reflection.h` 及在用项。不新增 checks；4,201 checks、ASan Release、`--scale=10/200`、Release/Debug/Dist clean Rebuild、默认 Release 实窗 Escape/存档回归通过（见[RED 清理执行快照](reviews/2026-12-20-red-cleanup.md#summary)）
- 文档状态：已按[拆分方案](reviews/2026-12-19-doc-split.md)拆出常驻文档；[12-19 计划](plan.md)、[12-20 渲染计划](plans/2026-12-20-render-robustness.md)、[12-20 事件计划](plans/2026-12-20-event-api.md)、[12-20 序列化计划](plans/2026-12-20-serialization.md)、[12-20 验证计划](plans/2026-12-20-verification.md)、[12-20 SER-02 修复计划](plans/2026-12-20-ser-02.md)、[12-20 工具边界计划](plans/2026-12-20-util-boundaries.md)、[12-20 EVT-01 计划](plans/2026-12-20-evt-01.md)、[12-20 工具契约计划](plans/2026-12-20-utility-contracts.md)、[12-20 REN-08 计划](plans/2026-12-20-ren-08-textures.md)、[12-20 REN-06 计划](plans/2026-12-20-ren-06-camera.md)与[12-20 RUN-06 计划](plans/2026-12-20-run-06-frame-pacing.md)、[12-20 RUN-06 验证补口计划](plans/2026-12-20-run-06-verification-closure.md)、[12-20 应用内坐标与指针语义计划](plans/2026-12-20-application-coordinates.md)、[12-20 GEN-04 计划](plans/2026-12-20-gen-04-contracts.md)、[12-20 RED 清理计划](plans/2026-12-20-red-cleanup.md)均已完成

## 一句话理解

这是一个个人自研的 C++23 游戏引擎原型：当前基线可恢复编译并运行默认 2D 精灵 Sandbox；UI、RenderPipeline、FBO、Particle、Physics 等未接线功能不是现有功能。原始 `6ce6db6` 不能编译，其证据与旧结论只保留在[原审阅快照](reviews/2026-12-19.md)里。

## 整体结构

```text
Sandbox（MyApp / MyLayer）→ Engine::Start → Application / LayerStack / EventManager / Renderer
Renderer → OpenGLRenderer → Window(OpenGLWindow) + Camera / ShaderLib / Atlas / Sprite / Tesselator
基础层：Types ← Memory（Ref / Scope / View）← TemplateHelper.Type
冻结：UI / Maths；未接线：RenderPipeline / FBO / Particle / Physics
```

细节见 [architecture.md](architecture.md)。

## 验证入口

- 原清理轮：见[执行记录](reviews/2026-12-19-execution.md#verification)，含 Release/Debug clean build、默认 Sandbox 的启动/点击/退出/保存恢复与 `Ref`/`Scope`/`View` 153 checks。
- 本轮：见[后续执行快照](reviews/2026-12-19-followup.md#verification)，含 build.bat、EVT-02/REN-02/REN-03 自测与最终 clean Rebuild。
- 鼠标复验：见[鼠标复验补记](reviews/2026-12-19-mouse.md#summary)，确认真实系统鼠标点击移动、顶部 80px 手形光标及保存/重启。
- 2026-12-20：见[渲染健壮性执行快照](reviews/2026-12-20-render-robustness.md#verification)，含 REN-05/REN-07/RUN-07 的自测与最终 clean Rebuild。
- 2026-12-20 事件批次：见[事件信息与输入语义执行快照](reviews/2026-12-20-event-api.md#verification)，含 EVT-04 自测与 EVT-05 系统输入回归。
- 2026-12-20 序列化批次：见[序列化与缓冲区安全执行快照](reviews/2026-12-20-serialization.md#verification)，含 SER-01 的 15 项自测与实机存档回归。
- 2026-12-20 验证收口：见[验证收口执行快照](reviews/2026-12-20-verification.md#verification)，含临时 ASan Release / Debug、`--scale=200` 高频回归、受控越界探针与复原后 clean Rebuild。
- 2026-12-20 SER-02 修复：见[SER-02 修复执行快照](reviews/2026-12-20-ser-02.md#summary)，含 IsReadable EOF 修复、16 条新增断言、旧代码 5 FAIL 对照与复原 clean Rebuild。
- 2026-12-20 工具边界收口：见[工具边界收口执行快照](reviews/2026-12-20-util-boundaries.md#verification)，含 ObjectPool 边界回归、队列死分支清理、事件名断言与 ASan Release。
- 2026-12-20 EVT-01：见[EVT-01 执行快照](reviews/2026-12-20-evt-01.md#verification)，含可选队列 18 条新增断言（4,115 checks）、scroll/resize 实窗探针与最终 clean Rebuild。
- 2026-12-20 工具契约收尾：见[工具契约收尾执行快照](reviews/2026-12-20-utility-contracts.md#verification)，含 20 条新增 checks、Timer/UUID/指针辅助回归、ASan Release 与最终 clean Rebuild。
- 2026-12-20 REN-08：见[REN-08 执行快照](reviews/2026-12-20-ren-08-textures.md#verification)，含多行 Atlas UV、PGM/PPM 转 RGBA、2 条 warn、4,143 checks 与最终 clean Rebuild。
- 2026-12-20 REN-08 显示补验：见[REN-08 显示补验](reviews/2026-12-20-ren-08-visual.md#summary)，含真实窗口 2×2 RGB PPM 图集截图、四色 bbox/中心像素与复原后回归。
- 2026-12-20 REN-06：见[REN-06 执行快照](reviews/2026-12-20-ren-06-camera.md#verification)，含 23 条新增相机 checks（4,166 checks 总数）、+90° 实窗旋转 bbox 与系统鼠标中心点击探针、最终 clean Rebuild。
- 2026-12-20 RUN-06：见[RUN-06 执行快照](reviews/2026-12-20-run-06-frame-pacing.md#verification)，含 FixedStepAccumulator 11 条新增 checks（4,177 总数）、实窗 OnUpdate 平均间隔 16.663 ms 与 time_step 恒定的探针、最终 clean Rebuild。
- 2026-12-20 RUN-06 验证补口：见[验证补口执行快照](reviews/2026-12-20-run-06-verification-closure.md#verification)，补跑 ASan Debug（4,177 checks）与 Release `--scale=10` / `--scale=200`（40,177 / 800,177 checks），并复原做 clean Rebuild 与默认 Sandbox 回归。
- 2026-12-20 应用内坐标与指针语义：见[执行快照](reviews/2026-12-20-application-coordinates.md#verification)，含 6 条新增 checks（4,183 总数）、Release / Debug / ASan Release、Release `--scale=10` / `200`、200% 实窗未捕获/捕获探针与最终 clean Rebuild。
- 复核命令、数据目录与配置边界见[架构事实](architecture.md#build)。
- 未验证项见 [issues.md 的未验证清单](issues.md#unverified)。

## 文档地图

| 文档 | 类型 | 读它了解 |
|---|---|---|
| [architecture.md](architecture.md) | 常驻 · 事实 | 当前构建/运行、默认线程、事件、渲染链路、内存与 Sandbox |
| [issues.md](issues.md) | 常驻 · 状态 | 全部稳定 ID 的当前状态、下一步与未验证边界 |
| [plans/2026-12-20-render-robustness.md](plans/2026-12-20-render-robustness.md) | 常驻 · 计划 | 2026-12-20 的 REN-05/REN-07/RUN-07 范围、验收与完成结果 |
| [plans/2026-12-20-event-api.md](plans/2026-12-20-event-api.md) | 常驻 · 计划 | 2026-12-20 的 EVT-04/EVT-05 范围、验收与完成结果 |
| [plans/2026-12-20-serialization.md](plans/2026-12-20-serialization.md) | 常驻 · 计划 | 2026-12-20 的 SER-01 范围、验收与完成结果 |
| [plans/2026-12-20-verification.md](plans/2026-12-20-verification.md) | 常驻 · 计划 | 2026-12-20 的 ASan / 高频回归验证范围、验收与完成结果 |
| [plans/2026-12-20-ser-02.md](plans/2026-12-20-ser-02.md) | 常驻 · 计划 | 2026-12-20 的 SER-02 修复范围、验收与完成结果 |
| [plans/2026-12-20-util-boundaries.md](plans/2026-12-20-util-boundaries.md) | 常驻 · 计划 | 2026-12-20 的 MEM-06 / MEM-07 / EVT-03 无选型收口范围与完成结果 |
| [plans/2026-12-20-evt-01.md](plans/2026-12-20-evt-01.md) | 常驻 · 计划 | 2026-12-20 的 EVT-01 同步默认 + 备用队列补全范围与完成结果 |
| [plans/2026-12-20-utility-contracts.md](plans/2026-12-20-utility-contracts.md) | 常驻 · 计划 | 2026-12-20 的 MEM-05 / GEN-01 / GEN-02 工具契约收尾范围与完成结果 |
| [plans/2026-12-20-ren-08-textures.md](plans/2026-12-20-ren-08-textures.md) | 常驻 · 计划 | 2026-12-20 的 REN-08 多行 UV 与 RGBA 归一化范围与完成结果 |
| [plans/2026-12-20-ren-06-camera.md](plans/2026-12-20-ren-06-camera.md) | 常驻 · 计划 | 2026-12-20 的 REN-06 相机变换、透视相机与视口来源范围与完成结果 |
| [plans/2026-12-20-run-06-frame-pacing.md](plans/2026-12-20-run-06-frame-pacing.md) | 常驻 · 计划 | 2026-12-20 的 RUN-06 主线程 60 Hz 固定步长范围与完成结果 |
| [plans/2026-12-20-run-06-verification-closure.md](plans/2026-12-20-run-06-verification-closure.md) | 常驻 · 计划 | 2026-12-20 的 RUN-06 验证补口范围与完成结果 |
| [plans/2026-12-20-application-coordinates.md](plans/2026-12-20-application-coordinates.md) | 常驻 · 计划 | 2026-12-20 的应用内坐标、指针语义与捕获范围与完成结果 |
| [plans/2026-12-20-gen-04-contracts.md](plans/2026-12-20-gen-04-contracts.md) | 常驻 · 计划 | 2026-12-20 的 GEN-04 日志/配置/FPS 契约收口范围与完成结果 |
| [plans/2026-12-20-red-cleanup.md](plans/2026-12-20-red-cleanup.md) | 常驻 · 计划 | 2026-12-20 的 RED-01/02 残留清理范围、候选处置与完成结果 |
| [plan.md](plan.md) | 常驻 · 计划（已完成） | 2026-12-19 批次的文档拆分、build.bat、EVT/REN 与鼠标复验 |
| [conventions.md](conventions.md) | 常驻 · 规则 | 文档类型、命名、引用与维护流程 |
| [reviews/2026-12-19-followup.md](reviews/2026-12-19-followup.md) | 快照 · 本轮后续执行 | 文档拆分、build.bat、EVT-02/REN-02/REN-03 与验证 |
| [reviews/2026-12-19-mouse.md](reviews/2026-12-19-mouse.md) | 快照 · 鼠标复验 | 真实系统鼠标点击、顶部 80px 手形光标、保存/重启 |
| [reviews/2026-12-20-render-robustness.md](reviews/2026-12-20-render-robustness.md) | 快照 · 渲染健壮性 | REN-05、REN-07、RUN-07 修复与回归 |
| [reviews/2026-12-20-event-api.md](reviews/2026-12-20-event-api.md) | 快照 · 事件与输入 | EVT-04、EVT-05 修复与系统输入回归 |
| [reviews/2026-12-20-serialization.md](reviews/2026-12-20-serialization.md) | 快照 · 序列化安全 | SER-01 `.ado`/Buffer 读取边界与回归 |
| [reviews/2026-12-20-verification.md](reviews/2026-12-20-verification.md) | 快照 · 验证收口 | ASan 生效、高频压力、新发现 SER-02 与复原重建 |
| [reviews/2026-12-20-ser-02.md](reviews/2026-12-20-ser-02.md) | 快照 · SER-02 修复 | IsReadable EOF 状态修复、回归对照与最终验证 |
| [reviews/2026-12-20-util-boundaries.md](reviews/2026-12-20-util-boundaries.md) | 快照 · 工具边界收口 | ObjectPool 边界、队列死分支、事件名与 MEM-07/EVT-03 留存边界 |
| [reviews/2026-12-20-evt-01.md](reviews/2026-12-20-evt-01.md) | 快照 · EVT-01 执行 | 同步默认、可选队列补全、Scroll 来源、resize 排空取最新与验证 |
| [reviews/2026-12-20-utility-contracts.md](reviews/2026-12-20-utility-contracts.md) | 快照 · 工具契约收尾 | MEM-05 指针辅助、GEN-01 Timer、GEN-02 UUID 与 4,135 checks |
| [reviews/2026-12-20-ren-08-textures.md](reviews/2026-12-20-ren-08-textures.md) | 快照 · REN-08 执行 | Atlas 多行 UV、Image RGBA 归一化与警告、4,143 checks |
| [reviews/2026-12-20-ren-08-visual.md](reviews/2026-12-20-ren-08-visual.md) | 快照 · REN-08 显示补验 | 真实窗口 2×2 三通道图集显示、截图四色像素核对与复原后回归 |
| [reviews/2026-12-20-ren-06-camera.md](reviews/2026-12-20-ren-06-camera.md) | 快照 · REN-06 执行 | 正交相机 VP/逆变换、PerspectiveCamera、视口尺寸、23 条新 checks 与实窗探针 |
| [reviews/2026-12-20-run-06-frame-pacing.md](reviews/2026-12-20-run-06-frame-pacing.md) | 快照 · RUN-06 执行 | FixedStepAccumulator、60 Hz 固定步长主循环、11 条新 checks 与实窗计时探针 |
| [reviews/2026-12-20-run-06-verification-closure.md](reviews/2026-12-20-run-06-verification-closure.md) | 快照 · RUN-06 验证补口 | ASan Debug、Release `--scale=10` / `200`、clean Rebuild 与默认 Sandbox 回归 |
| [reviews/2026-12-20-application-coordinates.md](reviews/2026-12-20-application-coordinates.md) | 快照 · 应用内坐标与指针 | 应用内坐标查询、指针捕获、200% 实窗探针与 4,183 checks |
| [reviews/2026-12-20-gen-04-contracts.md](reviews/2026-12-20-gen-04-contracts.md) | 快照 · GEN-04 契约收口 | FATAL/日志/配置锁/FPS 口径、4,201 checks、子进程探针与实窗回归 |
| [reviews/2026-12-20-red-cleanup.md](reviews/2026-12-20-red-cleanup.md) | 快照 · RED 清理 | RED-01/02 候选处置、删除的死文件/API、4,201 checks 与实窗回归 |

## 历史快照索引

| 日期 | 快照 | 记录什么 |
|---|---|---|
| 2026-12-19 | [原审阅快照](reviews/2026-12-19.md) | `6ce6db6` 的故障证据与完整问题清单（历史，不代表当前状态） |
| 2026-12-19 | [决策补记](reviews/2026-12-19-decisions.md) | 五项确认决策与当时顺序 |
| 2026-12-19 | [执行记录](reviews/2026-12-19-execution.md) | 决策 1～4 与阶段 1～3 已做部分、验证和剩余边界 |
| 2026-12-19 | [文档拆分方案](reviews/2026-12-19-doc-split.md) | 拆分方案原文（本轮已按其执行） |
| 2026-12-19 | [提交记录](reviews/2026-12-19-commit.md) | 整理工作树提交为 `62b916b`（代码）与 `7e98192`（文档） |
| 2026-12-19 | [后续执行快照](reviews/2026-12-19-followup.md) | 本轮文档拆分、构建脚本、EVT-02、REN-02/REN-03 与复验结果 |
| 2026-12-19 | [鼠标复验补记](reviews/2026-12-19-mouse.md) | 开启系统输入后的真实鼠标点击、顶部手形光标与保存/重启复验 |
| 2026-12-20 | [渲染健壮性执行快照](reviews/2026-12-20-render-robustness.md) | REN-05 shader、REN-07 Vertex 布局、RUN-07 引用与最终回归 |
| 2026-12-20 | [事件信息与输入语义执行快照](reviews/2026-12-20-event-api.md) | EVT-04 AttachInfo/const、EVT-05 InputAction 与系统输入回归 |
| 2026-12-20 | [序列化与缓冲区安全执行快照](reviews/2026-12-20-serialization.md) | SER-01 `.ado` 读取校验、Buffer memcpy/错误标志与存档回归 |
| 2026-12-20 | [验证收口执行快照](reviews/2026-12-20-verification.md) | 临时 MSVC ASan 检查、`--scale=200` 高频回归、SER-02 新发现与 clean Rebuild |
| 2026-12-20 | [SER-02 修复执行快照](reviews/2026-12-20-ser-02.md) | IsReadable EOF 状态副作用修复、4,092 checks 回归与 clean Rebuild |
| 2026-12-20 | [工具边界收口执行快照](reviews/2026-12-20-util-boundaries.md) | MEM-06 ObjectPool 边界修复、MEM-07/EVT-03 清理、4,097 checks 与 ASan Release |
| 2026-12-20 | [EVT-01 执行快照](reviews/2026-12-20-evt-01.md) | 默认同步回调、可选队列、ScrollCallback、resize 排空取最新、4,115 checks |
| 2026-12-20 | [工具契约收尾执行快照](reviews/2026-12-20-utility-contracts.md) | MEM-05 指针辅助、GEN-01 Timer/ScopedTimer、GEN-02 UUID、4,135 checks |
| 2026-12-20 | [REN-08 执行快照](reviews/2026-12-20-ren-08-textures.md) | Atlas 多行 UV、Image RGBA 归一化与警告、4,143 checks |
| 2026-12-20 | [REN-08 显示补验](reviews/2026-12-20-ren-08-visual.md) | 真实窗口 2×2 三通道 PPM 显示、CUA 截图与 Pillow 色块核对 |
| 2026-12-20 | [REN-06 执行快照](reviews/2026-12-20-ren-06-camera.md) | 正交相机世界空间旋转/缩放与逆变换、PerspectiveCamera、视口来源、4,166 checks |
| 2026-12-20 | [RUN-06 执行快照](reviews/2026-12-20-run-06-frame-pacing.md) | 主线程 60 Hz 固定步长、FixedStepAccumulator、4,177 checks、OnUpdate 平均 16.663 ms |
| 2026-12-20 | [RUN-06 验证补口执行快照](reviews/2026-12-20-run-06-verification-closure.md) | ASan Debug、Release scale=10/200、复原 clean Rebuild、默认 Sandbox 与 sleep 决定 |
| 2026-12-20 | [应用内坐标与指针语义执行快照](reviews/2026-12-20-application-coordinates.md) | 应用内坐标、指针捕获、200% 实窗探针、4,183 checks 与 clean Rebuild |
| 2026-12-20 | [GEN-04 日志/配置契约执行快照](reviews/2026-12-20-gen-04-contracts.md) | FATAL 不可返回、Logger 幂等、Config bool 与 warn、GL 分级、4,201 checks、Dist 无日志探针与实窗回归 |
| 2026-12-20 | [RED-01/02 残留清理执行快照](reviews/2026-12-20-red-cleanup.md) | 删除死文件与无引用 API、保留项依据、4,201 checks 与三配置 clean Rebuild |

后续候选与待修项见 [issues.md](issues.md)；各批计划均已完成。
历史快照只作证据，不改写结论；文档维护规则见[文档约定](conventions.md)。
