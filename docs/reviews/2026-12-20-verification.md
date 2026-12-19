# ACFT 验证收口执行 — 2026-12-20

> 类型：快照 · 本轮后续执行 ｜ 依据：`render_dev` @ `16f905f`（代码基线；本批未改生产代码，文档起点 `0e0fd1b`） ｜ 日期：2026-12-20（Asia/Shanghai）
> 范围：按[本批计划](../plans/2026-12-20-verification.md)在现有绿基线上做临时 MSVC ASan 构建、高频/长时回归与最终复原验证；不改写旧快照。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [当前架构](../architecture.md) · [问题与状态](../issues.md) · [上一批快照](2026-12-20-serialization.md#summary)

<a id="summary"></a>
## 结论摘要

- **验证轮完成，无生产代码改动。** 临时验证入口、`VerifySelftest.cpp` 与临时工程生成物在运行后已恢复/移除；本轮只有文档变更。
- **ASan**：临时 `EnableASAN` Release / Debug 构建均成功，同一验证入口各 **4,076 checks / 0 failure**：Release 750 ms、Debug 1,015 ms。受控越界探针确认插桩生效：`--asan-probe` 故意写 `new int[4]` 的 `[4]`，exit 1，stderr 报 `ERROR: AddressSanitizer: heap-buffer-overflow ... WRITE of size 4 ... 0 bytes after 16-byte region`。
- **高频 / 长时**：恢复生产源前，普通 Release `--scale=10` 为 40,076 checks / 0 failure / 981 ms；`--scale=200` 单进程 **19.35 s、800,076 checks / 0 failure**、exit 0、stderr 空。规模含 80 万 Buffer 随机轮、40 万条多记录、1,000 万次事件分发、2,000 万次队列 push/pop、约 640 万次 ObjectPool 分配/回收。
- **新发现 `SER-02`（S2，open）**：`ObjDataFile::IsReadable()` 在空/EOF 文件上调用 `peek()` 会留下 `eofbit`；同一对象随后 `Serialize` 写 0 字节（文件仍空，只记日志），`Clear()` 后才可写。本轮未修，见[下文](#ser-02)。
- **边界没有全清**：`MEM-06`、`MEM-07`、`EVT-03` 和 TSAN / 泄漏 / 长期 GUI soak 仍未验证或未修，见[未验证](#boundary)。复原后的 Release / Debug clean Rebuild 均 exit 0、0 error / 0 warning；Release 默认 Sandbox 启动、Escape 退出与存档写入正常。

<a id="build"></a>
## 构建与 sanitizer 生效证据

- 起点 HEAD 是文档提交 `0e0fd1b`，代码 `16f905f`；开始前工作树干净。ASan 只通过命令/环境临时启用，不写进工程：设置 `CL=/D_DISABLE_VECTOR_ANNOTATION /D_DISABLE_STRING_ANNOTATION` 后运行 `MSBuild ACFT.sln /t:Rebuild /p:Configuration=Release|Debug /p:Platform=x64 /p:EnableASAN=true /m`。
- 为什么禁用两个 STL 容器注解宏：首次 `EnableASAN` 构建在链接 `ACFT.lib` 与 `Sandbox` 时出现 `LNK2038 annotate_string / annotate_vector` 不匹配（未带 ASan 的预编译 `lib/fmt.lib`、`lib/spdlog.lib` 的对象为 0，本工程对象为 1）。这次验证构建关闭容器注解后链接成功；ASan 插桩保持开启，探针也证明它生效。临时 ASan Debug 链接有 1 个 `LNK4300`（忽略 `/INCREMENTAL`，因为输入模块含 ASAN 元数据）；ASan Release 0 warning / 0 error。
- 运行时把 MSVC 的 `VC/Tools/MSVC/14.52.37025/bin/Hostx64/x64` 放进 `PATH`（`clang_rt.asan_dynamic-x86_64.dll` 所在）；验证入口自动打印 `sanitizer=asan`（`__SANITIZE_ADDRESS__`）或 `sanitizer=none`。
- 探针输出（Release ASan 构建，截取）：`==30472==ERROR: AddressSanitizer: heap-buffer-overflow ... WRITE of size 4 ... 0 bytes after 16-byte region`，栈帧指向临时 `RunACFTVerifySelftest` 的 `--asan-probe` 分支；正常 selftest 的 stderr 为空。

<a id="harness"></a>
## 临时验证入口与覆盖

- 临时在 [Sandbox.cpp](../../Sandbox/src/Sandbox.cpp) 的 `main` 最前调用 `RunACFTVerifySelftest(argc, argv)`，并新增 `Sandbox/src/VerifySelftest.cpp`（经 premake 重新生成工程）；参数 `--scale=N`（默认 1）放大循环，`--asan-probe` 只做受控越界。运行后已用 `git checkout` 恢复 `Sandbox.cpp`、删除临时源并重新生成工程，`.vcxproj` 不再包含它。
- 验证前初始化 `Logger` 后将日志等级关到 off，避免坏输入用例刷屏；`checks` 是 `Check()` 调用次数（Buffer 每随机轮一次，其余多为分组断言），循环次数另计。

| 组 | 覆盖 | scale=1 checks |
|---|---|---|
| Buffer | 初值、U32 往返、越界读返回 0 且 sticky `HasReadError` / 游标不动、空/零长缓冲、写拒绝保持大小、随机容量的 u32/u8 填充与读回、满后一次越界 | 4,010 |
| 序列化 | 合法 `VerifyPos` 往返与文件大小、2,000 条追加顺序读、Clear 后写回、空/残缺头/短读/超大声明/短记录、全零合法数据、尾部垃圾、嵌套目录、目录与 null 句柄；每条坏输入重复打开再读 | 35 |
| 事件 | 基本分发与 `GetInfo`、回调内订阅/退订/嵌套分发、在途快照仍调用已退订的同伴、自退订、过期弱订阅、64 层递归、`QueueEvent/PollEventAndDistribute`、5 万次分发（含每 4 次插入一个临时弱订阅） | 13 |
| ObjectPool | 容量内 4 槽互异、容量耗尽回退、`allocate(0)`、`n>1` 抛 `bad_alloc`、释放后槽复用、1,000 轮随机容量/回退/回收、4 线程 multi_threaded 模式压力（每线程 3,000 次） | 8 |
| LockfreeQueue | 空表、32 元素 FIFO 与 `GetSize`、`dispose_all`、`dispose_head`、10 万次交替 push/pop 后读空；仅单线程路径 | 10 |

合计 4,076 checks。ObjectPool 的容量耗尽回退在 scale=1 执行 3,992 次、scale=200 执行 798,171 次；`ObjectPool` 多线程压力在 scale=200 为 4×600,000 次。

| 运行（临时 harness 未移除） | scale | checks | failures | harness 记录耗时 |
|---|---:|---:|---:|---:|
| Release，MSVC ASan | 1 | 4,076 | 0 | 750 ms |
| Debug，MSVC ASan | 1 | 4,076 | 0 | 1,015 ms |
| Release，普通 | 10 | 40,076 | 0 | 981 ms |
| Release，普通长时 | 200 | 800,076 | 0 | 19,350 ms |

首轮临时 selftest 有 2 个 FAIL：一个是验证代码把 8 字节的 `VerifyPos` 载荷（与 `sizeof(VerifyPos)` 相等）误列成"短记录"（用例错，改为 7 字节）；另一个是下面 `SER-02` 的 `IsReadable` 状态副作用。改正前者的错误预期，并把后者保留为独立观察探针后，计分断言全部通过；`SER-02` 不因 harness 通过而关闭。`--scale=200` 进程 wall time 19,757 ms、exit 0、stderr 空。

<a id="ser-02"></a>
## 新发现：SER-02 — IsReadable 的 EOF 状态副作用

- **级别 / 状态**：S2 / open（见 [issues.md](../issues.md#active)）；本批不修生产代码。
- **证据（实测）**：在[DataFormat.cpp](../../ACFT/src/Serialization/DataFormat.cpp) 的 `ObjDataFile::IsReadable()`（`m_FStream.peek() != eof`）在空文件上返回 `false` 后，同一对象直接 `Serialize<VerifyPos>(...)`；文件大小仍为 0，重开 `Deserialize(...).Or(sentinel)` 得到 default。紧接着 `Clear()` 再 `Serialize` 同一值，重开读回成功（9.0, 9.0）。不清 EOF 的写路径（新建文件直接写）在同一轮合法往返用例中通过，因此触发点就是这次 `IsReadable()`。
- **推导**：`peek()` 在 EOF 时设置 `eofbit`，`WriteObj` 的 `m_FStream.write` 在流非 good 时不写入并走 `!m_FStream` 的日志分支；`Serialize` 没有返回值可报告失败。影响：先检查"有没有记录"再决定写回同一个对象时，写会被静默跳过（只留日志）；`Clear()` 重新打开流会恢复。
- **最小复现**：`Open("empty.ado")` → `IsReadable()` 为 false → `Serialize(...)` → 文件仍 0 字节 → 重开 `Deserialize(...).Or(default)` 为 default → `Clear()` → `Serialize(...)` → 重开读回值。
- **建议方向**：在 `IsReadable` 的 `peek` 命中 EOF 后恢复/清除该次查询造成的流状态（或改成不产生副作用的检查），并加空文件后接写的回归；至少要在文档里写明调用约定。

<a id="verification"></a>
## 复原与最终回归

- 验证后执行 `git checkout -- Sandbox/src/Sandbox.cpp`、删除 `VerifySelftest.cpp` 并重新运行 `premake5 --cc=msc-v145 vs2022`；`git status` 除本轮计划外没有残留的源/工程改动。
- 复原后的普通构建：`MSBuild ACFT.sln /t:Rebuild /p:Configuration=Release|Debug /p:Platform=x64` 均 exit 0，构建日志 **0 error / 0 warning**；输出 `Sandbox.exe` 分别重新生成（Release 01:47:15，Debug 01:48:00）。
- 最终 Release 默认 Sandbox 启动验证：cwd `bin/Release-windows-x86_64/Sandbox`，stdout 有 `[01:48:07] [OpenGL] OpenGL Version: 4.6.0 NVIDIA 581.94`；窗口标题 `Sandbox`，截图可见浅蓝背景与精灵（沿用原保存位置）。窗口定向 `Escape` 后进程退出、窗口消失；`data/pos_data.ado` 于 01:48:17 写入 16 字节，解码 `header_len=8, x=608, y=753`，与上轮保存值一致。
- 本轮没有重做鼠标点击移动与顶部 80px 手形光标复验、没有拍 Debug GUI 截图；它们沿用前批实测边界。

<a id="boundary"></a>
## 未验证 / 仍未做

- **MEM-06 仍是 open**：验证覆盖了容量内分配/复用、容量耗尽回退 798,171 次与 multi_threaded 模式并发压力，但 `IsInPool` 的指针差、池外任意指针、重复释放等已知边界没有修也不因 no-crash 而算通过。
- **MEM-07 仍是 open**：只验证单线程 FIFO、大小计数与 max-size 策略、2,000 万次 push/pop；没有并发生产者/消费者压力，ABA / 回收 UAF 未复现或修复，未使用的 `Emplace` 分支未执行。
- **EVT-03 仍是 open**：事件 registry/type registry 的跨线程保护未测；本轮只在默认单线程事件域运行。
- **未做**：TSAN 竞态检查、未初始化读检查、内存泄漏统计、长时间 GUI/真实驱动 soak；其它线程配置、FBO/非 Sandbox 路径、精确毫秒帧间隔测量仍未验证；Debug GUI 截图/交互仍未取得。
- ASan 验证使用临时 `EnableASAN` 构建和关闭 STL 容器注解的环境变量；这些不是提交的构建配置，不代表新增了常驻 sanitizer 构建或测试框架。

<a id="commits"></a>
## 提交

- 本批没有代码提交（生产源与上一代码基线 `16f905f` 相同）；计划、本快照、issues/architecture/README/plan.md 的文档更新仅本地提交，未推送。
