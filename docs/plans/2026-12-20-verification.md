# ACFT 下一批计划：验证收口 — 2026-12-20

> 类型：常驻 · 计划（已完成） ｜ 最近核对：`render_dev` @ `16f905f`（代码基线），2026-12-20（Asia/Shanghai）
> 来源：所有者于 2026-12-20 接受[进度建议](../README.md)中的第一步——在现有绿基线上做一次 sanitizer 与高频/长时回归，暂不改生产语义。上一批见[序列化计划](2026-12-20-serialization.md)。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [架构事实](../architecture.md) · [问题与状态](../issues.md)

<a id="scope"></a>
## 范围与顺序

1. **基线核对与构建**：核对 `render_dev` 工作树干净；用 MSBuild 的临时 `EnableASAN` 属性分别构建 Release / Debug，不改提交的工程文件。ASan 的 STL 容器注解与未带 ASan 的预编译 fmt/spdlog 静态库不匹配，仅验证构建设置 `_DISABLE_VECTOR_ANNOTATION` / `_DISABLE_STRING_ANNOTATION`。先确认 ASan 运行时已加载，并用一次受控越界探针确认报错确实由 ASan 产生。
2. **临时验证入口**：临时在 `Sandbox.cpp` 的 `main` 最前调用 `RunACFTVerifySelftest(argc, argv)`，并新增 `Sandbox/src/VerifySelftest.cpp`（运行后恢复/删除）；在 `Logger::Init()` 后执行并输出 `PASS` / `FAIL` / 计数 / 耗时。覆盖：
   - **Buffer**：满/空/零长、写入失败、越界 `ReadRaw` 的 sticky 标志、游标不动、返回零值、`GetRemainingSize`；随机往返；
   - **序列化**：合法 `Pos` 往返、`Clear`、多条记录、EOF、目录/null、空文件、残缺头、声明超长、短记录、超大长度；坏输入 `Deserialize(...).Or(default)` 回退；
   - **事件**：订阅/退订/嵌套 `DistributeEvent` 的重入与快照语义、弱订阅过期、回调内存活、事件池复用压力；
   - **ObjectPool**：容量内分配/回收、容量耗尽回退、重复循环、多线程模式；
   - **LockfreeQueue**：空表、FIFO、大小计数、最大长度策略与连续的 push/pop 压力。
3. **高频 / 长时回归**：Release 正常构建跑预定的大量循环（时间允许时以秒级 soak 追加），ASan Release / Debug 各跑同一验证入口；记录总迭代数、耗时、失败数与 sanitizer 报告。
4. **复原与记录**：恢复全部生产源，正常 Release / Debug clean Rebuild 要求 0 error / 0 warning；Release 默认 Sandbox 至少启动并按 Escape 正常退出一次；写验证快照，更新 `issues.md` 的未验证清单、`architecture.md` 验证入口、`README.md` 与 `plan.md` 链接，并本地提交（仅文档，不推送）。

<a id="acceptance"></a>
## 验收标准

- [x] ASan Release 与 Debug 均构建并运行验证入口；至少一个受控越界探针产生 AddressSanitizer 报告（证明插桩生效），正常用例没有 ASan 报告。
- [x] 上述五类验证全部执行并有可核对的结果：每类计数、失败数、耗时写入快照；失败或新发现必须带复现与状态记录（新增问题编号或挂到现有 ID），不能把未通过写成通过。
- [x] 高频/长时循环达到计划量级（合计 ≥ 100,000 次事件/队列/池/缓冲循环），无崩溃、预期结果一致。
- [x] 复原生产源后 Release / Debug clean Rebuild 0 error / 0 warning；Release 默认 Sandbox 启动与正常退出复验通过。
- [x] 快照、issues、architecture、README 与 plan.md 一致；旧快照不改写；仅本地文档提交。

完成记录见[验证收口执行快照](../reviews/2026-12-20-verification.md#summary)：ASan Release / Debug 与 Release `--scale=200` 回归通过；新发现 `SER-02`（S2 open），未在本批修。

<a id="non-goals"></a>
## 明确不做

- 不在本批修代码、改事件语义或改线程模型；发现的问题记录为后续候选，不顺手扩展。
- 本轮不做 TSAN 竞态检查；不覆盖其它线程配置、FBO/非 Sandbox 路径、精确帧节奏、长期 GUI soak 或真实驱动矩阵；这些边界如实留在 `issues.md`。
- 不引入常驻测试框架/CI，不改变 `.ado` 格式或依赖的构建配置；临时验证入口与 ASan 构建设置不进入提交。
