# ACFT 下一批计划：工具边界收口（MEM-06 / MEM-07 / EVT-03）— 2026-12-20

> 类型：常驻 · 计划（已完成） ｜ 最近核对：`render_dev` @ `d30bce3`（代码基线），2026-12-20（Asia/Shanghai）
> 来源：所有者于 2026-12-20 表示“不需要我选择方案的都可以先开始做”。本批只做不需选型的部分：`MEM-06`、`MEM-07` 的死分支/接口限制、`EVT-03` 的事件名与单线程边界。**EVT-01 等待所有者选择“保持同步”或“接入队列/滚动/批量 resize”，本批未改。**
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [架构事实](../architecture.md) · [问题与状态](../issues.md)

<a id="scope"></a>
## 范围与顺序

1. **MEM-06（ObjectPool 边界）**：用 `uintptr_t` 地址区间 + 槽步长识别池内指针，去掉对不相关指针做减法的 UB；区间为半开区间，排除 `end` 指针；容量耗尽回退块以对齐的全局分配记录在池内 `unordered_set`，释放时精确识别并清除；池槽/回退块重复释放和池外指针释放只记日志、忽略，不崩溃。删除未用的 `Ext` 策略模板参数、`m_PoolCapacity` 与 `vector<bool>` 分支（统一 `vector<unsigned char>`）。
2. **MEM-07（可确定部分）**：删除未实例化且坏的 `Emplace`、`AtomicScopeNode` 与 `QueueNodeType`，只保留实际使用的 `Ref<T>` 路径；同时更新 EventManager / Renderer 的队列实例化。在类注释明确 `Push`/`Pop` 必须由调用方串行，当前只在 render 线程事件域使用；没有 hazard/epoch，不把并发回收/ABA 当成已修，状态保留待设计。
3. **EVT-03（可确定部分）**：为 5 个内置事件类型补 `Name(...)`（`MOUSE_POS`、`MOUSE_BUTTON`、`KEY`、`WINDOW_RESIZE`、`SCROLL`），在 `Event.ixx` 注明支持配置为单一事件域（render 线程）、没有跨线程锁。不加锁、不新增事件线程。
4. **验证与记录**：复用上一轮临时 `VerifySelftest.cpp` 并加回归（边界释放、重复释放、end/null/外部指针、事件名）；临时入口运行后恢复生产源并重新生成工程；Release / Debug clean Rebuild（0 error / 0 warning）；Release Sandbox 启动/Escape/存档复验；写快照、更新 issues/architecture/README 并本地提交。

<a id="acceptance"></a>
## 验收标准

- [x] ObjectPool 的边界/重复释放/回退块回归通过，重复循环与 multi_threaded 压力仍通过；无 ASan 报告（若重跑）。
- [x] LockfreeQueue 新模板签名在两处实例化处编译通过，旧队列测试（FIFO、大小、max-size 策略、长循环）通过；无 `QueueNodeType`/`Emplace`/`Scope` 分支残留。
- [x] 5 个内置事件名均非空且等于预期；事件基本分发与重入测试通过。
- [x] 复原生产源后 Release / Debug clean Rebuild 0 error / 0 warning；Release 默认 Sandbox 启动、Escape 退出、存档正常。
- [x] 快照/issues/README/architecture 一致；`MEM-06` 可转 resolved 仅在证据通过后，MEM-07 / EVT-03 仍记录未修边界；旧快照不改写；仅本地提交。

完成记录见[工具边界收口执行快照](../reviews/2026-12-20-util-boundaries.md#summary)。`MEM-06` 转 resolved；`MEM-07` 与 `EVT-03` 的无选型部分已做、边界仍 open；`EVT-01` 未做。

<a id="non-goals"></a>
## 明确不做

- 不做 EVT-01（同步 vs 队列方案需要所有者选择），不新增 Scroll/window queue 行为。
- 不尝试 hazard pointer / epoch / 锁化队列的大改，不加入跨线程事件锁或“事件线程已支持”的声明；不修其它 open 项。
- 不引入常驻测试框架或 CI，不改 `.ado` 格式，不推送远端。
