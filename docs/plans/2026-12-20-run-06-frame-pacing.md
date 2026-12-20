# ACFT 下一批计划：RUN-06 主线程固定步长更新节奏 — 2026-12-20

> 类型：常驻 · 计划（已完成） ｜ 最近核对：`render_dev` @ `47740bb`（代码基线），2026-12-20（Asia/Shanghai）
> 来源：2026-12-20 所有者问“接下来呢”。[issues.md](../issues.md) 剩余项里，REN-06 后唯一还能直接推进的运行时主路径是 RUN-06：RUN-04/05 已冻结或接受，EVT-03/MEM-07 是并发设计边界，REN-11 需另行选型，GEN-04/RED 是低级别清理。上一批见 [REN-06 计划](2026-12-20-ren-06-camera.md)。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [架构事实](../architecture.md) · [问题与状态](../issues.md)

<a id="scope"></a>
## 范围与顺序

1. **可测试的固定步长累加器**：在 `Timer.ixx` 导出 `FixedStepAccumulator`（`std::chrono::nanoseconds`）：`Advance(elapsed)` 把 elapsed 夹到 `max_elapsed` 后累加，只消费完整 fixed step 并返回步数，余量留下；提供 `GetStep()`、`GetAccumulated()`、`GetTimeUntilNextStep()`。非法/非正 elapsed 不产生步数。
2. **默认 Render-only 主循环**：`ACFT.cpp` 的主线程分支改为 60 Hz 固定步长：`step = 1'000'000'000 / 60 ns`，每次 `OnUpdate` 收到同一个 `float` 毫秒值；用 `steady_clock` 计 elapsed，一次最多补 100 ms（60 Hz 下 6 步），剩余时间用 `sleep_for(GetTimeUntilNextStep())` 等到下一步。循环每次仍检查 `ShouldClose`，ShouldClose 在补步中变真也立刻停；event-thread/无线程分支保持原样（仍为冻结配置）。
3. **验证**：临时 selftest 增 `FixedStepAccumulator` 断言（余量累积、100 ms 夹紧、60Hz 无漂移、1 ms 切片）；Release / Debug / ASan Release 跑通；临时在 Sandbox 的 `MyApp::OnUpdate` 统计实窗 update 次数/首末时间/间隔 min/max/传入 time_step min/max，确认平均间隔约 16.67 ms 且步长恒为 1000/60 ms；恢复后 clean Rebuild、默认截图、Escape、16 字节存档回归。

<a id="acceptance"></a>
## 验收标准

- [x] `FixedStepAccumulator` 的余量/夹紧/无漂移等新断言通过；旧的全套 checks 仍 0 failure。
- [x] 默认主线程 `OnUpdate` 的 `time_step` 是常量 `1000/60` ms；`Advance` 一次最多消费 6 步（100 ms 夹紧），不补几百步；`ShouldClose` 仍能让主循环退出。
- [x] 实窗探针：OnUpdate 平均间隔约 16.67 ms（不是 1 ms 级），time_step min==max==16.6667 ms；Release/Debug/ASan Release 均 0 failure，最终 clean Rebuild 0 error / 0 warning。
- [x] 复原后默认 Sandbox 画面正常，Escape 退出，`data/pos_data.ado` 16 字节且 hash 不变。
- [x] issues / architecture / README / 快照一致，旧快照不改写，仅本地提交。

完成记录见[RUN-06 执行快照](../reviews/2026-12-20-run-06-frame-pacing.md#summary)。

<a id="non-goals"></a>
## 明确不做

- 不做主线程与渲染线程的硬帧同步/条件变量握手，不改 VSync/渲染线程循环；不新增 Config 可调更新率或 API；不改变 OnUpdate/OnRender 的顺序语义或冻结的 Event/无线程分支。
- 不碰 REN-11 的 DPI/深度/剔除，也不改其它 open 项（EVT-03、MEM-07、GEN-04、RED-01/02）。
- 不引入常驻测试框架或 CI，不推送远端。