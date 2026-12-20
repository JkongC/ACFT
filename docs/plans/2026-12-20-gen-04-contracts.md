# ACFT 下一批计划：GEN-04 日志、配置与 FPS 契约收口 — 2026-12-20

> 类型：常驻 · 计划（已完成） ｜ 最近核对：`render_dev` @ `f960749`（代码），2026-12-20（Asia/Shanghai）
> 来源：所有者于 2026-12-20 接受先处理 GEN-04：不再让日志、配置和诊断开关靠调用方约定或静默行为表达。上一批见[应用内坐标与指针语义计划](2026-12-20-application-coordinates.md)。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [架构事实](../architecture.md) · [问题与状态](../issues.md)

<a id="scope"></a>
## 范围与顺序

1. **让 FATAL 真正不可返回**：`ACFT_LOG_FATAL` 在日志启用时记 `critical` 并 flush，随后始终 `std::exit(EXIT_FAILURE)`；删除四处调用点重复的 `exit(-1)`。无日志构建仍终止，只是不能打印消息。
2. **明确日志编译开关与初始化**：Debug/Release 继续有标准输出日志；Dist 有意没有 `ACFT_ENABLE_LOG`、没有控制台，也不新增文件日志。`Logger::Init` 重复调用幂等；未初始化时的非致命日志安全忽略；GL 日志按版本信息 / 缺失 uniform / GL 错误分别使用 info / warn / error。
3. **让配置锁定拒绝可观察**：所有配置 setter 改为返回 `bool`（true=写入成功，false=锁后拒绝且保持原值）；拒绝时额外记 warn。`LockConfig` 保持幂等。删除没有消费者的 `SetTexturePath` / `GetTexturePath`。
4. **收口 FPS / UUID 口径**：FPS 是默认关闭、显式开启的日志诊断，不做 HUD；删除 Sandbox 两处重复的 `UseFPSProfiler(false)`。UUID 只补充非 RFC 4122 的进程内随机标识说明，不改实现。
5. **验证**：用临时 selftest/子进程验证重复初始化、未初始化日志、配置返回值/原值保持/警告与 fatal 的两种日志编译路径；运行 clean Rebuild、全套 checks、ASan Release、Release `--scale=10` / `--scale=200`、Dist 编译和默认 Sandbox 的截图 / Escape / 存档回归。
6. **记录**：新增本计划与执行快照，更新 issues、architecture、README；只改本地提交，不推送。

<a id="acceptance"></a>
## 验收标准

- [x] `ACFT_LOG_FATAL` 不再返回；四处调用点不再各自 `exit(-1)`；有日志与无日志路径都以失败码 1 终止。
- [x] Debug/Release 日志可用，Dist 仍无日志；`Logger::Init` 重复调用不抛异常，未初始化的非致命日志不崩溃；GL 日志等级分清。
- [x] 配置 setter 锁后返回 false、不改值、有 warn；成功返回 true；无消费者的 texture path API 已删除。
- [x] FPS 默认关闭且有明确开启方式和统计口径；Sandbox 不再重复写死 false；UUID 文档口径清楚。
- [x] 临时 selftest 新检查、全套 checks（数量在快照记录）、ASan Release、规模运行、clean Rebuild、Dist 编译全部通过。
- [x] 默认 Sandbox 截图、Escape 与 16 字节存档 hash 正常；文档链接可解析；本地提交。

完成记录见[GEN-04 执行快照](../reviews/2026-12-20-gen-04-contracts.md#summary)。

<a id="non-goals"></a>
## 明确不做

- 不扩大日志系统：不加文件日志、滚动、异步或新日志设施，不改 Dist 的 Windows 子系统/无控制台策略。
- 不改线程模型、事件队列、内存回收、渲染相机/DPI 或冻结的 UI/Maths/RenderPipeline；不把 RED-01/02 全量清理塞入本批，只删除与配置契约直接相关的无消费者 texture path API。
- 不把 FPS 变成默认可见的 HUD；不新增永久测试框架、CI 或构建目标；不推送远端。
