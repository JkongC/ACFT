# ACFT 下一批计划：RUN-06 验证补口 — 2026-12-20

> 类型：常驻 · 计划（已完成） ｜ 最近核对：`render_dev` @ `47740bb`（代码基线），2026-12-20（Asia/Shanghai）
> 来源：所有者于 2026-12-20 接受下一步建议：先补 RUN-06 留下的 ASan Debug、`--scale=10`、`--scale=200` 验证缺口，再考虑 REN-11；`sleep_for` 保持现状。上一批见 [RUN-06 计划](2026-12-20-run-06-frame-pacing.md)。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [架构事实](../architecture.md) · [问题与状态](../issues.md)

<a id="scope"></a>
## 范围与顺序

1. **只补验证，不改生产代码**：以 `47740bb` 的代码基线为准，工作树应为干净的；临时复用 `D:\ACFT-verify-logs\VerifySelftest.cpp.run06-saved`（4,177 checks），不新增断言。
2. **ASan Debug**：临时在 `Sandbox/src` 放回 selftest，`main` 直接 `return RunACFTVerifySelftest(argc, argv)`；用 MSBuild 临时 `/p:EnableASAN=true` 和 `CL=/D_DISABLE_VECTOR_ANNOTATION /D_DISABLE_STRING_ANNOTATION` 构建 Debug 并跑 `--scale=1`，要求 `sanitizer=asan`、0 failure、无 sanitizer 报告。
3. **高频回归**：正常 Release 临时构建，分别跑 `--scale=10` 与 `--scale=200`，要求 0 failure、stderr 为空；另跑 `--scale=1` 作合计核对。
4. **复原与回归**：删除临时 selftest，恢复 `Sandbox.cpp`，重新 premake；正常 Release / Debug clean Rebuild 均 0 diagnostics，并做默认 Sandbox 截图、Escape 退出与存档 hash 回归。
5. **记录决定**：保留 `sleep_for`；`sleep_until` 不减少同源抖动，条件变量提前唤醒与硬帧同步需另行选型/设计。本批不改计时循环。

<a id="acceptance"></a>
## 验收标准

- [x] ASan Debug 的临时验证入口输出 `sanitizer=asan`，全套 4,177 checks、0 failure、exit 0、stderr 空。
- [x] Release `--scale=10` 与 `--scale=200` 分别 40,177 / 800,177 checks、0 failure、exit 0、stderr 空；`--scale=1` 的 4,177 checks 作合计核对。
- [x] 复原后 Release / Debug clean Rebuild 0 error / 0 warning；默认 Sandbox 截图正常、Escape 退出、`data/pos_data.ado` 16 字节且 hash 不变。
- [x] 无生产代码改动、无临时 selftest 残留；issues / architecture / README / 本计划与快照一致，旧快照不改写，仅本地提交。

完成记录见[RUN-06 验证补口执行快照](../reviews/2026-12-20-run-06-verification-closure.md#summary)。

<a id="non-goals"></a>
## 明确不做

- 不改 `ACFT.cpp`、`Timer.ixx` 或其它生产源；不新增/修改 checks，不引入常驻测试框架或 CI。
- 不做 ASan 下的 GUI/GL smoke、TSAN、泄漏统计、长时间 soak，也不重做真实窗口计时探针。
- 不开始 REN-11，不改睡眠/硬帧同步，不推送远端。
