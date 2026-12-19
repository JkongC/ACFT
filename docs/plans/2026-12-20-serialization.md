# ACFT 下一批计划：序列化与缓冲区安全 — 2026-12-20

> 类型：常驻 · 计划（已完成） ｜ 最近核对：`render_dev` @ `16f905f`（代码基线），2026-12-20（Asia/Shanghai）
> 来源：所有者于 2026-12-20 授权继续自主推进；按[issues.md](../issues.md)选取剩余 S2 项 SER-01（`.ado` 与 `Buffer`）。上一批见[事件信息与输入语义计划](2026-12-20-event-api.md)。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [架构事实](../architecture.md) · [问题与状态](../issues.md)

<a id="scope"></a>
## 范围与顺序

1. **SER-01（文件记录读取）**：保持 `.ado` 的 `[size_t len][bytes]` 格式不变。`ObjDataFile::Open` 打开失败返回 `nullptr`；`ReadObj` 检查不完整头、剩余字节、超大长度和短读并记日志返回 `nullptr`；`WriteObj`/`IsReadable`/`Clear` 检查流状态，`Clear` 先关闭旧流再重新截断打开；删除未使用的 `m_Writing`。
2. **SER-01（Buffer 与 Deserialize）**：`Buffer` 改为偏移量 + `std::memcpy`（消除对齐/别名风险），禁止复制/移动，越界 `ReadRaw` 设置 sticky `HasReadError` 且不移动游标，新增 `GetRemainingSize`；`Deserialize` 对 null 文件、`ReadObj` 失败、记录大小不足以解码都返回空 `DataProvider`（`.Or(default)` 生效）；`Serialize` 对 null 文件/空编码返回日志。
3. **验证与记录**：临时 `ACFT_SER_SELFTEST` 覆盖 Buffer、有效往返、`Clear`、空/坏头/截断/尺寸不足/超大长度/目录/空指针；Release/Debug clean Rebuild；Release 实际 SavePos→重启 LoadPos 回归；写快照、更新 issues 并提交。

<a id="acceptance"></a>
## 验收标准

- [x] 合法 16 字节 `Pos` `.ado` 仍可读、写回并重启恢复；格式未变。
- [x] 空文件、4 字节残缺头、声明 16 字节但只有 8 字节的数据、4 字节短记录、超大长度头都不崩溃、不分配巨量内存、`Deserialize` 回退 default；`Open("data")` 返回 null 且 `Deserialize/Serialize` 对 null 文件安全。
- [x] `Buffer::ReadRaw` 越界设错误标志、返回零值且不改游标；合法 roundtrip 与 `Clear` 重开通过。
- [x] Release / Debug clean Rebuild 0 error / 0 warning；Release 正常启动并完成一次真实系统鼠标点击、ESC 保存、重启读回。
- [x] `issues.md` 的 SER-01 转为 resolved，README/architecture/快照一致。

<a id="non-goals"></a>
## 明确不做

- 不加魔数、版本、校验和、记录数，不改变现有格式或 ABI 约束（`PLAIN_CODEC<T>` 仍只适用于同 ABI 的 trivially-copyable POD）。
- 不扩展到完整序列化框架/测试框架/CI；不修其它 open 项；不触碰 UI/Maths 或线程模型。
