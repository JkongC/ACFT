# ACFT 工具边界收口执行 — 2026-12-20

> 类型：快照 · 本轮后续执行 ｜ 依据：`render_dev` @ `d30bce3`（代码）及随后的文档提交 ｜ 日期：2026-12-20（Asia/Shanghai）
> 范围：按[本批计划](../plans/2026-12-20-util-boundaries.md)做**不需所有者选型**的部分：`MEM-06`、`MEM-07` 的清理/约束、`EVT-03` 的事件名与单线程边界；`EVT-01` 等所有者选型，本批未做。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [当前架构](../architecture.md) · [问题与状态](../issues.md) · [上一批快照](2026-12-20-ser-02.md#summary)

<a id="summary"></a>
## 结论摘要

- **MEM-06 已修**：[ObjectPool.ixx](../../ACFT/src/Util/ObjectPool.ixx) 不再对不相关指针做减法：用 `uintptr_t` 半开区间 + `sizeof(value_type)` 步长识别池槽；越界 block 用对齐的全局分配并记录在带锁的集合里；`deallocate` 对空指针、池外指针、double free 均记日志并忽略；删除未用的 `Ext` 策略参数与 `m_PoolCapacity`，统一 `vector<unsigned char>` 占用表。
- **MEM-07 仅做无选型的清理**：删除未使用且坏的 `Emplace`、`AtomicScopeNode` 与 `QueueNodeType`，只保留实际使用的 `Ref<T>` 路径；两个实例化点同步更新；类注释明确 Push/Pop 必须串行，默认构建只在 render 线程事件域使用。**没有** hazard/epoch，也没有并发回收修复，`MEM-07` 仍为 open。
- **EVT-03 仅补可确定部分**：5 个内置事件类型注册时设置 `Name`（`MOUSE_POS`、`MOUSE_BUTTON`、`KEY`、`WINDOW_RESIZE`、`SCROLL`），并在 `Event.ixx` 注明支持配置是单一事件域（render 线程）、没有跨线程锁。锁仍未做，`EVT-03` 仍为 open。
- **验证**：临时 selftest 由上一轮的 4,092 增到 **4,097 checks**（ObjectPool +4、事件名 +1）。Release / Debug `--scale=1` 均 **4,097 checks / 0 failure**（114 ms / 259 ms）；普通 Release `--scale=10` 为 40,097 checks / 0 failure / 929 ms；**ASan Release 4,097 checks / 0 failure**（755 ms，stderr 空）。
- 复原生产源后 Release / Debug clean Rebuild 均 exit 0、**0 error / 0 warning**；Release 默认 Sandbox 启动（OpenGL 4.6.0 NVIDIA 581.94）、Escape 退出、16 字节存档 `(608, 753)` 正常。`EVT-01` 没有改。

<a id="mem-06"></a>
## MEM-06：ObjectPool 边界

- 池内识别：`IsInPool` 先检查 `ptr != nullptr` 与 `m_MemoryPool.start != nullptr`，用 `reinterpret_cast<std::uintptr_t>` 后的地址做 `begin ≤ address < begin + capacity * sizeof(value_type)` 判定，再检查 `offset % sizeof(value_type) == 0` 并返回槽号。这样不再对池外指针做指针差/比较，也不会把 one-past-end 当作槽（旧代码会把 `end` 变成 `idx == capacity` 后 `.at(capacity)`）。
- 回退块：槽满时使用 `::operator new(sizeof(value_type), std::align_val_t{alignof(value_type)})`，在 `m_FallbackMutex` 保护下记入 `m_Fallbacks`（`std::unordered_set<value_type*>`）；插入抛异常时释放回退块并重抛。`deallocate` 先走池槽；不是池槽时在集合里查，找到才擦除并用匹配的 aligned delete 释放；找不到则记 warn 忽略（不再对任意指针调用 `::operator delete`）。
- 重复释放：multi_threaded 槽用 `atomic_ref::exchange(0)`，先前已经是 0 则 warn 忽略；single_threaded 槽先查占用位为 0 再清零，同样 warn 忽略。`deallocate(nullptr, n)` 现在直接返回。`allocate(0)→nullptr`、`allocate(n>1)→bad_alloc` 与容量行为保持。
- 清理：删除未用的 `PoolExtendStrategy` / `_Default_Extend_Strategy` / `half_extend` 与 `m_PoolCapacity`，类模板参数只保留 `<T, ObjectPoolMode>`；`RefObjectPool<T, mode>` 别名随之简化；占用表统一为 `vector<unsigned char>`。EventManager 的 `m_EventPool{1000}` 用法不变。
- **新增 ObjectPool 回归**（临时 harness，共 +4 checks）：`pool(2)` 分配两个槽后，依次 `deallocate(nullptr,1)`、传入栈对象指针、传入 `b + 1`（end）、第二次 `deallocate(a,1)` 都只 warn/忽略且不崩溃；随后仍能分配并释放回退块，`a` 释放后再分配仍返回 `a`。原有 4 槽、回退、1,000 轮循环与 4 线程压力继续通过。

<a id="mem-07"></a>
## MEM-07：LockfreeQueue 清理（并发回收仍未修）

- [LockfreeQueue.ixx](../../ACFT/src/Util/LockfreeQueue.ixx) 删去 `AtomicScopeNode<T>`、`QueueNodeType` 与模板形参遮蔽的 `Emplace`。模板现在是 `LockfreeQueue<T, QueueRejectStrategy Str = dispose_all, size_t MaxSize = 0>`，节点固定 `AtomicRefNode<T>`、`PtrType = Ref<T>`；`m_Size` 显式 `{0}` 初始化。
- [Event.ixx](../../ACFT/src/Event/Event.ixx) 的 `LockfreeQueue<Event>` 与 [Renderer.ixx](../../ACFT/src/Rendering/Renderer.ixx) 的 `LockfreeQueue<Event, QueueRejectStrategy::dispose_head, 30>` 已改为新签名；仓库内没有 `QueueNodeType` / `AtomicScopeNode` / `.Emplace(` 残留。
- 类注释明确：**Push/Pop 必须由调用方串行**；`Pop` 立即 retire 旧 head，实现没有 hazard pointer / epoch，不能作为并发生产者/消费者队列。这是文档和死代码清理，**不是**回收/ABA 的修复，`MEM-07` 保持 open 等单独设计。
- 队列回归更新为新签名并全部通过：空表、32 元素 FIFO、`dispose_all`、`dispose_head`、10 万次交替 push/pop；本轮没有新增并发测试，也没有把并发风险算通过。

<a id="evt-03"></a>
## EVT-03：事件名与单线程边界

- `Events::MOUSE_POS` / `MOUSE_BUTTON` / `KEY` / `WINDOW_RESIZE` / `SCROLL` 的 `EventTypeBuilder` 注册链都加 `.Name("…")`，名字与常量名相同；`EventType::GetName()` 不再为空。
- [Event.ixx](../../ACFT/src/Event/Event.ixx) 的 EventManager 前加注释：EventManager、事件 registry 与事件实例属于支持的默认构建中的单一事件域（render 线程），没有跨线程锁；启用事件线程需要另行设计。未加锁，`EVT-03` 仍 open。
- 新增 1 条断言核对 5 个 `GetName()`；原有事件重入、订阅/退订、嵌套分发、过期弱订阅与高频率测试全部通过（events 13 → 14 checks）。

<a id="verification"></a>
## 构建与最终验证

- 临时在上一轮保存的 `VerifySelftest.cpp` 上加断言（累计 4,097 checks），临时放了 Sandbox main 入口并重新生成工程；测完恢复 `Sandbox.cpp` 并删除 `VerifySelftest.cpp`，重新 premake。未新增常驻测试框架。
| 运行 | scale | checks | failures | 耗时 |
|---|---:|---:|---:|---:|
| Release，普通 | 1 | 4,097 | 0 | 114 ms |
| Debug，普通 | 1 | 4,097 | 0 | 259 ms |
| Release，普通 | 10 | 40,097 | 0 | 929 ms |
| Release，MSVC ASan（同前轮临时 `EnableASAN` + 关闭容器注解环境） | 1 | 4,097 | 0 | 755 ms |

- 全部运行 exit 0、stderr 空；ASan 本轮只重跑 Release，未重跑 ASan Debug 与 `--scale=200` 长时；上一轮[验证快照](2026-12-20-verification.md#summary)的边界仍有效。
- 复原后普通 Release / Debug clean Rebuild 都 exit 0、0 error / 0 warning（Release `Sandbox.exe` 02:32:29，Debug 02:33:16）；Release 默认 Sandbox stdout `[02:33:19] [OpenGL] OpenGL Version: 4.6.0 NVIDIA 581.94`，截图见精灵，窗口定向 Escape 后进程退出，`data/pos_data.ado` 在 02:33:30 写入 16 字节、解码 `header_len=8, x=608, y=753`。

<a id="boundary"></a>
## 未做 / 仍未验证

- **EVT-01 未做**：同步 vs 接入队列/滚动/批量 resize 仍待所有者选型；没有删除队列 API，没有接 Scroll，也没有改批量 resize。
- **MEM-07 open**：并发 push/pop 的 ABA / 回收 UAF 未修、未测；`LockfreeQueue` 只被作为串行调用的 `Ref<T>` FIFO 使用。
- **EVT-03 open**：跨线程事件 registry / 事件类型表仍无锁；没有事件线程支持，也没有跨线程测试。
- 其它未验证边界与上一轮一致（无 TSAN、泄漏统计、长期 GUI soak、其它线程配置），见 [issues.md](../issues.md#unverified)。

<a id="commits"></a>
## 提交

- 代码提交：`d30bce3` — `fix: harden ObjectPool boundaries and trim unused queue surface`（4 文件：[ObjectPool.ixx](../../ACFT/src/Util/ObjectPool.ixx)、[LockfreeQueue.ixx](../../ACFT/src/Util/LockfreeQueue.ixx)、[Event.ixx](../../ACFT/src/Event/Event.ixx)、[Renderer.ixx](../../ACFT/src/Rendering/Renderer.ixx)）。
- 文档提交：本记录、[本批计划](../plans/2026-12-20-util-boundaries.md)、issues/README/architecture/plan 链接；仅本地，未推送。
