# ACFT 序列化与缓冲区安全执行 — 2026-12-20

> 类型：快照 · 本轮后续执行 ｜ 依据：`render_dev` @ `16f905f`（代码）及随后的文档提交 ｜ 日期：2026-12-20（Asia/Shanghai）
> 范围：在 2026-12-20 事件批次之后，按[本批计划](../plans/2026-12-20-serialization.md)执行 SER-01（DataFormat / Serialization / Buffer）；不改写旧快照。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [当前架构](../architecture.md) · [问题与状态](../issues.md) · [上一批快照](2026-12-20-event-api.md#summary)

<a id="summary"></a>
## 结论摘要

- **SER-01 已修，格式不变**：`.ado` 仍是 `[size_t len][bytes]`，没有引入魔数/版本/校验；合法的 16 字节 `Pos` 记录可读写并重启恢复。
- [DataFormat.cpp](../../ACFT/src/Serialization/DataFormat.cpp)：`ObjDataFile::Open` 失败返回 `nullptr`；`ReadObj` 对不完整头、声明长度超过剩余字节、超大长度与短读都记日志并返回 `nullptr`；`WriteObj`/`IsReadable` 检查流状态；`Clear` 先关闭旧流再截断重开；删除未用的 `m_Writing`。
- [Buffer.ixx](../../ACFT/src/Util/Buffer.ixx)：改用字节偏移 + `std::memcpy`，禁止复制/移动；越界 `ReadRaw` 不再静默返回零值——置 sticky `HasReadError`、游标不动并返回 `T{}`；新增 `GetRemainingSize`。**读写不再依赖裸地址对齐或类型别名**。
- [Serialization.ixx](../../ACFT/src/Serialization/Serialization.ixx)：`Deserialize` 对 null 文件、读失败或 `Buffer::HasReadError` 返回空 `DataProvider`（Sandbox 的 `.Or(default)` 已生效）；`Serialize` 对 null 文件/空缓冲记日志并返回。
- **验证**：临时 selftest 在 Release **15 项 PASS**、Debug `SER_SELFTEST: PASS (failures=0)`；恢复生产源后 Release/Debug clean Rebuild 均 0 error / 0 warning；Release 启动加载旧存档、真实系统点击 `[600,300]` → `Sprite moved to pos [x = 608, y = 753]!`、ESC 保存 16 字节、重启读回一致。

<a id="details"></a>
## 改动细节

### Buffer

- `Buffer(size_t)` 分配 `char[size]`（0 长度时为 `nullptr`）；删除 copy/move 构造与赋值，避免隐式浅拷贝 double free。
- `WriteRaw<T>` / `ReadRaw<T>` 用 `static_assert(std::is_trivially_copyable_v<T>)` 约束，并用 `std::memcpy`；`GetSize()` 仍是已写字节数（保持原语义），`GetMaxSize()` 是容量，`GetRemainingSize()` 是剩余可读字节数。
- `ReadRaw` 越界时设 `m_ReadFailed=true` 且不移动 `m_ReadOffset`，返回值初始化 `T{}`；`HasReadError()` 供上层判断；`PLAIN_CODEC` 与 `Deserialize` 正是靠它识别“记录存在但大小不够”的 `Pos` 解码失败。

### DataFormat

- 构造时用 `std::error_code` 处理目录创建/创建文件/打开/定位的失败，失败对象 `IsOpen()==false`，`Open()` 返回 `nullptr`（调用方 `Deserialize/Serialize` 均安全处理 null）。
- `ReadObj`：先读 8 字节 `size_t` 头，失败记 `no complete record header`；用 `tellg` + 文件末尾计算 `remaining`，`size > remaining` 或超过 `streamsize` 上限则拒绝（在 `MakeRef<Buffer>` 之前）；`read` 后核对 `gcount()` 与 `size`；任何失败返回 `nullptr` 不返回部分缓冲。
- `WriteObj`：null buffer 或未打开时记日志；写头/写体后检查流状态并记录失败；保持原格式的写入位置行为。
- `IsReadable`：要求流已打开且非 bad，再 `peek()!=EOF`；`Clear`：关闭旧流 → `clear()` → 重新 `open(trunc)` → seekg/seekp 0（修掉对已打开流重复 open 的 failbit 风险）。

### Serialization

- `Serialize`：`!file` 或编码结果为空时记日志返回；否则 `WriteObj`。
- `Deserialize`：`!file || !file->IsReadable()` 返回默认 `DataProvider`；`ReadObj()` 为 null 返回默认；解码后若 `buffer->HasReadError()` 记日志返回默认，不把零值误当成真实数据。

<a id="verification"></a>
## 验证

- **临时 selftest**（在 Sandbox.cpp 加 `ACFT_SER_SELFTEST` 入口，经 PowerShell 用 Python 写出坏文件夹具；运行后已从备份恢复生产源并删除全部 `selftest*.ado`）：
  1. Buffer：合法 `WriteRaw`/`GetSize`/`ReadRaw` roundtrip；4 字节缓冲上读 8 字节置 `HasReadError` 返回 0；
  2. 有效 `.ado`：`Open` 非空、`Serialize`→重新 `Open`→`Deserialize` 往返一致；`Clear` 后写新 `Pos` 再重开读回一致；
  3. 坏文件：空文件、4 字节头、声明 16 字节实际 8 字节、4 字节短记录（`ReadRaw<SerTestPos>` 越界）、`0x7fffffffffffffff` 超大声明头——`Deserialize(...).Or(default)` 都返回 default，未崩溃；
  4. `ObjDataFile::Open("data")`（目录）返回 null；`Deserialize`/`Serialize` 收到 null 安全并有日志。
  结果：Release 输出 15 个 `PASS:`、`SER_SELFTEST: PASS (failures=0)`；Debug 同样 `SER_SELFTEST: PASS (failures=0)`，exit 0。
- **最终 clean Rebuild**（生产源）：Release、Debug 均 exit 0、0 error / 0 warning。
- **Release 生产回归**：启动日志 `OpenGL Version: 4.6.0 NVIDIA 581.94`；启动加载前次 `pos_data.ado` 的 `(455,448)` 并截图显示在对应位置；系统鼠标点击 `[600,300]` 后 stdout 记录 `[00:25:27] ... Sprite moved to pos [x = 608, y = 753]!`，ESC 退出后 `data/pos_data.ado` 为 16 字节 `(608.0, 753.0)`（mtime `00:25:28.443`）；重启截图显示同一位置，说明新读路径能读回新写记录。
- 本轮未改渲染链，六帧动画等沿用前两批的验证；未再拍 Debug GUI 截图或重测 80px 光标（与本批无关）。

<a id="boundary"></a>
## 仍未做

- `.ado` 仍没有魔数、版本、校验和/记录数；`PLAIN_CODEC<T>` 仍仅适用于同 ABI 的 trivially-copyable POD。本轮只堵住读取边界与错误返回，不引入格式升级。
- 其它 open/partial 项（EVT-01/03、MEM-05～08、REN-06/08/11、GEN-02/04、RED-01/02 等）见 [issues.md](../issues.md)。

<a id="commits"></a>
## 提交

- 代码提交：`16f905f` — `fix: harden binary serialization reads and buffer decoding`（4 个文件：Buffer.ixx、DataFormat.cpp、DataFormat.ixx、Serialization.ixx）。
- 文档提交：本记录、[本批计划](../plans/2026-12-20-serialization.md)、[issues.md](../issues.md)、[architecture.md](../architecture.md)、[README.md](../README.md) 与 plan.md 链接更新。
- 仅本地提交，未推送。
