# ACFT RUN-06 执行：主线程 60 Hz 固定步长更新节奏 — 2026-12-20

> 类型：快照 · 本轮后续执行 ｜ 依据：`render_dev` @ `47740bb`（代码）及随后的文档提交 ｜ 日期：2026-12-20（Asia/Shanghai）
> 范围：按[本批计划](../plans/2026-12-20-run-06-frame-pacing.md)修 RUN-06：用可测试的固定步长累加器替换默认 Render-only 主循环的 1 ms 空转等待。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [当前架构](../architecture.md) · [问题与状态](../issues.md) · [上一批快照](2026-12-20-ren-06-camera.md#summary)

<a id="summary"></a>
## 结论摘要

- **RUN-06 已修（resolved）**：默认 Render-only 路径的 `OnUpdate` 现在按 **60 Hz 固定步长**（每次 `time_step = 16.666666 ms`）运行，不再每 1 ms 空转一次；`steady_clock` 的实际 elapsed 进累加器，一次最多补 100 ms（6 步），然后 `sleep_for` 到下一步。
- **未做**主线程与渲染线程的硬帧同步/握手：渲染线程仍由 VSync 节流，`OnUpdate` 与 `OnRender` 仍可并发。`RUN-06` 原记录的“无固定步长、帧同步”中，固定步长与稳态节拍已解决，硬帧同步明确留作未承诺边界。
- [Timer.ixx](../../ACFT/src/Util/Timer.ixx) 新增可测试的 `FixedStepAccumulator`（`std::chrono::nanoseconds` 整数运算）；[ACFT.cpp](../../ACFT/src/ACFT.cpp) 只在默认 Render-only 分支改用它，event-thread / 无线程的冻结分支保持原实现。
- **验证**：临时 selftest 新增 11 条 `run06-frame-pacing` checks，总数 4,166 → **4,177**；Release / Debug / ASan Release 均 0 failure。实窗探针 234 次 `OnUpdate`、3882.371 ms、平均间隔 **16.663 ms**、`step_min == step_max == 16.666666`。最终 clean Rebuild 0 error / 0 warning，默认 Sandbox 截图、Escape、16 字节存档正常。

<a id="accumulator"></a>
## FixedStepAccumulator

- 接口：`FixedStepAccumulator(std::chrono::nanoseconds step, std::chrono::nanoseconds max_elapsed)`、`int Advance(std::chrono::nanoseconds elapsed)`、`GetStep()`、`GetAccumulated()`、`GetTimeUntilNextStep()`。`step` 与 `max_elapsed` 必须为正（构造注释写明前置条件；本轮调用常量均合法）。
- `Advance` 对非正 elapsed 直接返回 0；否则先加 `min(elapsed, max_elapsed)`，再在 `m_Accumulated >= m_Step` 时反复减一个 step 并计数。调用后余量始终 `< step`；`GetTimeUntilNextStep() == step - accumulated`。全程整数纳秒，避免浮点边界少补一步。
- 新增断言（11 条）：初始值；9 ms 不足一步时保留余量；再 1 ms 恰好 1 步；25 ms 被夹到 25 ms 上限 → 2 步且余 5 ms；负 elapsed 不改变余量；`GetTimeUntilNextStep` 的 5 ms 再走一步归零。60 Hz 的 `16,666,666 ns` 步长连续 60 次 → 60 步且余 0；`Advance(1000 ms)` 被夹到 100 ms → 6 步并余 4 ns、下一次等待 16,666,662 ns；1000 个 1 ms 切片 → 60 步并余 40 ns。

<a id="loop"></a>
## 默认主循环

- 常量在 `ACFT.cpp` 的匿名命名空间：`defaultFixedUpdateHz = 60`；`defaultFixedUpdateStep = 1'000'000'000 / 60 ns = 16,666,666 ns`（整数除法的截断值）；`maxUpdateCatchUp = 100 ms`。传给 `OnUpdate` 的 `float` 为 `16.666666 ms`。
- 主线程默认分支：`previous = steady_clock::now()` → 每次 `Advance(now - previous)` 得到 `steps` → 对每个 step 调 `app->OnUpdate(fixed_time_step)`（若 `window->ShouldClose()` 变真立刻 `break`）→ 检查 ShouldClose → `sleep_for(update_steps.GetTimeUntilNextStep())`。第一轮 elapsed≈0，睡到第一步；长停顿被 100 ms 夹住，不会补几百步。
- 线程结构不变：`if constexpr (IsEventThreadUsed())` 分支保留旧的 `NormalTimer` 循环；`else if constexpr (IsRenderThreadUsed())` 是新的 60 Hz 默认分支；无线程 `else` 分支仍按旧方式 `OnUpdate → OnRender`。只有默认 Windows/MSVC/Render-only 配置被验证。
- 退出路径：ShouldClose 由主循环读取；`sleep_for` 最长一个 step（16.67 ms）后在下一轮立即看到 ShouldClose。Escape → 渐隐协程约 25 次 16.67 ms 更新（≈417 ms）→ `MarkShouldClose` → 主循环退出 → join 渲染线程，实测正常。

<a id="verification"></a>
## 临时 selftest 与构建

- 复用上一轮保存的 `VerifySelftest.cpp.ren06-saved`，加入 `TestFramePacing`（11 个 `Check`）和 `run06-frame-pacing` 区，临时放回 `Sandbox/src` 并在 `main` 最前调用 `RunACFTVerifySelftest(argc, argv)`；测后删除临时源、`git checkout -- Sandbox/src/Sandbox.cpp` 并重新 premake。最终工程无 `VerifySelftest` 残留。

| 运行 | scale | checks | failures | 耗时 |
|---|---:|---:|---:|---:|
| Release，普通 | 1 | 4,177 | 0 | 116 ms |
| Debug，普通 | 1 | 4,177 | 0 | 269 ms |
| Release，MSVC ASan（同前轮临时 `EnableASAN` + CL 关闭容器注解） | 1 | 4,177 | 0 | 834 ms |

- 三次运行 exit 0、stderr 空；ASan 输出 `sanitizer=asan`、无报告。五次构建日志（临时 Release/Debug/ASan 与最终 Release/Debug clean Rebuild）均 0 条 warning/error 诊断。本轮没有重跑 ASan Debug、`--scale=10` 或 `--scale=200`。
- 复原后最终 Release / Debug clean Rebuild 均 exit 0（`Sandbox.exe` 15:46:41 / 15:47:29）。最终未插桩 Release Sandbox stdout 只有 `[15:47:33] [OpenGL] OpenGL Version: 4.6.0 NVIDIA 581.94`、stderr 空；CUA 截图可见默认蓝底精灵，窗口定向 Escape 后进程退出，`data/pos_data.ado` 16 字节且 SHA-256 仍为 `0B2A64AD…24EA92E9`。

<a id="probe"></a>
## 真实窗口计时探针

- 临时在 `Sandbox/src/Sandbox.cpp` 的 `MyApp::OnUpdate` 末尾加计时统计（`std::chrono::steady_clock`，只加字段和一次打印，不改行为）；启动 Release Sandbox，等约 3.5 s，CUA 截图后窗口定向 Escape。stdout：

  `RUN06_PROBE updates=234 span_ms=3882.371 avg_interval_ms=16.663 min_interval_ms=14.776 max_interval_ms=31.498 step_min=16.666666 step_max=16.666666`

- 233 个间隔的总跨度 3882.371 ms / 233 = **16.663 ms**，与 `1000/60 = 16.6667 ms` 相差 0.004 ms（约 0.02%）；`time_step` 最小值与最大值完全相同（16.666666 ms），证明传入的是固定步长。`min=14.776 ms`、`max=31.498 ms` 是 OS 调度抖动，平均仍为 60 Hz；不是每个间隔严格 16.67 ms 的实时保证。
- 探针期间截图 `D:\ACFT-verify-logs\run06-probe-screenshot.webp` 的 sha256 为 `a508f2d4…59065a`，与 REN-08 末轮记录的默认 Sandbox 截图一致；`data/pos_data.ado` 的 hash 未变（`0B2A64AD…24EA92E9`），Escape 后进程正常退出。测后 `git checkout -- Sandbox/src/Sandbox.cpp` 删除探针，重新 premake 并 clean Rebuild。
- 复原后的默认截图（`run06-final-sandbox.webp`）仍是蓝底精灵；该次截图取自不同动画帧，sha256 `9edf7373…ee4314`，不以全图 hash 与基线比较。

<a id="boundary"></a>
## 未做 / 仍未验证

- **没有硬帧同步**：主线程不与渲染线程交换帧信号，`OnUpdate` 的 60 Hz 节拍与显示刷新可能轻微漂移；未测显示器刷新率、VSync 开关或高负载下两者的相位关系，也没有长时间 soak 或 CPU 占用率精确测量。
- 未新增可配置更新率 API；固定 60 Hz 是默认 Render-only 路径的常量。其它编译期线程配置仍按 RUN-04/05 冻结，不构成支持承诺。
- 实窗探针只有一次约 3.9 s 的样本（234 次 update）；max 间隔 31.5 ms 说明仍依赖 OS 调度。未重跑 ASan Debug、`--scale=10`、`--scale=200`，无 TSAN/泄漏统计。
- 其余 open/partial/known debt 未动：RUN-04/05、EVT-03、MEM-07/08、REN-11、GEN-04、RED-01/02 等仍见 [issues.md](../issues.md)。

<a id="commits"></a>
## 提交

- 代码提交：`47740bb` — `fix: pace the default main-thread updates at a fixed 60 Hz (RUN-06)`（[ACFT.cpp](../../ACFT/src/ACFT.cpp)、[Timer.ixx](../../ACFT/src/Util/Timer.ixx)，78 insertions / 14 deletions）。
- 文档提交：本记录、[本批计划](../plans/2026-12-20-run-06-frame-pacing.md)与 issues/architecture/README/plan.md 的同步更新；仅本地，未推送。
