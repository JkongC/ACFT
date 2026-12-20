# ACFT RUN-06 验证补口执行 — 2026-12-20

> 类型：快照 · 本轮后续执行 ｜ 依据：`render_dev` @ `47740bb`（代码基线；文档起点 `ec7ffed`） ｜ 日期：2026-12-20（Asia/Shanghai）
> 范围：按[本批计划](../plans/2026-12-20-run-06-verification-closure.md)补齐 [RUN-06 执行快照](2026-12-20-run-06-frame-pacing.md#verification)留下的 ASan Debug、`--scale=10`、`--scale=200` 三项回归；只改临时验证入口，不改生产代码。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [当前架构](../architecture.md) · [问题与状态](../issues.md) · [上一批快照](2026-12-20-run-06-frame-pacing.md#summary)

<a id="summary"></a>
## 结论摘要

- **RUN-06 的验证缺口已补齐**：ASan Debug 运行 4,177 checks、0 failure、exit 0、stderr 空，输出 `sanitizer=asan`；普通 Release `--scale=10` 为 40,177 checks / 957 ms，`--scale=200` 为 800,177 checks / 19,039 ms，均 0 failure、exit 0、stderr 空。另补跑 Release `--scale=1`（4,177 checks / 119 ms）作合计核对。
- **无生产代码改动**：临时 selftest 复用 `D:\ACFT-verify-logs\VerifySelftest.cpp.run06-saved`（与 RUN-06 的 4,177 checks 相同），未新增断言；复原后删除临时源并 `git checkout -- Sandbox/src/Sandbox.cpp`。
- 复原后普通 Release / Debug clean Rebuild 都是 0 error / 0 warning；默认 Release Sandbox 的 CUA 截图正常，窗口定向 Escape 后进程退出，16 字节存档 hash 未变。
- **等待策略决定**：保留 `sleep_for(GetTimeUntilNextStep())`，不为上一轮讨论改计时循环。理由与备选见[等待策略的决定](#sleep-decision)。
- 本批不改变任何 issue 的 open / resolved 状态；剩余项仍见 [issues.md](../issues.md#active)。

<a id="verification"></a>
## 验证结果

临时入口直接 `return RunACFTVerifySelftest(argc, argv)`；构建使用 MSBuild，ASan 只通过命令行临时属性打开，不改提交的工程文件。四次最终运行均输出 `ACFT_VERIFY_SELFTEST: PASS`。

| 运行 | 配置 / 参数 | sanitizer | checks | failures | elapsed_ms |
|---|---|---|---:|---:|---:|
| ASan Debug | `--scale=1` | `asan` | 4,177 | 0 | 1,092 |
| Release，高频 | `--scale=10` | `none` | 40,177 | 0 | 957 |
| Release，高频 | `--scale=200` | `none` | 800,177 | 0 | 19,039 |
| Release，合计核对 | `--scale=1` | `none` | 4,177 | 0 | 119 |

- `--scale` 只放大 buffer 的循环（4,010 → 40,010 → 800,010）；其余 8 个 section 合计固定 167 checks，因此总数分别为 4,177 / 40,177 / 800,177。九类 section 全部 0 failure。
- ASan Debug 的临时构建 exit 0；链接器有一条 `LNK4300`（忽略 `/INCREMENTAL`，因为输入含 ASan 元数据），与此前首轮 ASan Debug 的日志相同。临时 Release 构建及最终普通 Release / Debug clean Rebuild 均无 warning / error 诊断。
- 日志保存在本地 `D:\ACFT-verify-logs\run06closure-*`，不入库。`run06closure-asan-debug.out`、`run06closure-release-scale10.out`、`run06closure-release-scale200.out` 分别是上表三项的完整 stdout；对应 `.err` 均为 0 字节。

<a id="harness"></a>
## 临时入口与一次排障

- 第一次临时接入把 `main` 写成只在 selftest 返回非零时提前返回，导致 `PASS` 后继续进入 Engine 启动路径，ASan Debug 进程以 `0xC0000409` 结束；那次没有断言失败。改成无条件 `return RunACFTVerifySelftest(argc, argv)` 并重建后，4,177 checks、0 failure、exit 0。为看逐行进度一度给临时 harness 加 `std::ios::unitbuf`；它随临时文件一起删除。
- 该次退出没有进一步归因；本批验证的是 selftest，不代表 Engine/GUI 启动已在 ASan Debug 下验证通过，见[边界](#boundary)。
- 复原检查：`Sandbox/src/VerifySelftest.cpp` 不存在、重新生成后的 Sandbox 工程没有 VerifySelftest 条目、`Sandbox/src/Sandbox.cpp` 与其基线无 diff。

<a id="restore"></a>
## 复原、clean Rebuild 与默认 Sandbox

- 删除临时 selftest、恢复 `Sandbox.cpp` 后重新运行 premake；最终 Release / Debug clean Rebuild 均 exit 0，warning / error 诊断均为 0。产物时间为 2026-12-20 16:42:33 / 16:43:19。
- 用 CUA 启动最终 Release Sandbox（未插桩）：窗口标题 `Sandbox`，CUA 截图 1638×1043，蓝色背景与精灵可见；截图保存为 `D:\ACFT-verify-logs\run06closure-final-sandbox.webp`，SHA-256 `a508f2d4…59065a`，与 RUN-06 探针截图一致。
- 对窗口定向发送 Escape 后 1.2 s 内 `Get-Process Sandbox` 已无该进程，CUA 窗口列表为空。`bin/Release-windows-x86_64/Sandbox/data/pos_data.ado` 仍为 16 字节，SHA-256 `0B2A64AD…24EA92E9`，未变。

<a id="sleep-decision"></a>
## 等待策略的决定

- 不改 `ACFT.cpp` 的 `sleep_for`，不改 `Timer.ixx`；固定步长正确性来自 `steady_clock` + `FixedStepAccumulator`，`sleep_for` 只负责把空闲时间交还 OS。sleep 不是实时保证，唤醒后仍要等调度。
- 备选评估：`sleep_until` 不减少同源定时器/调度抖动；`condition_variable`/事件等待可提前唤醒（如退出），但要新增锁与通知契约；忙等/混合自旋会多占 CPU；等待渲染帧或引入硬帧同步会耦合两条线程，是架构选型。当前没有明确的帧延迟指标，不立项这些改动。

<a id="boundary"></a>
## 仍未验证 / 边界

- 本批只重跑现有 4,177 checks，不新增覆盖：TSAN、未初始化读、泄漏统计、长时间 soak 和其它线程配置都没有补做。
- 未重做真实窗口的 `OnUpdate` 计时探针；3.9 s 的 16.663 ms 平均间隔仍只是 RUN-06 的那次样本。
- ASan Debug 只跑 selftest；未把 ASan Debug 下的 Engine/GL/GUI 启动当作通过项。

<a id="commits"></a>
## 提交

- 无代码提交，代码基线仍为 `47740bb`。
- 本轮文档：本快照、[本批计划](../plans/2026-12-20-run-06-verification-closure.md)以及 README、issues、architecture、plan.md 的链接/状态同步；仅本地提交，不推送。
