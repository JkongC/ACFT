# ACFT 工具契约收尾执行 — 2026-12-20

> 类型：快照 · 本轮后续执行 ｜ 依据：`render_dev` @ `e6f7e3d`（代码）及随后的文档提交 ｜ 日期：2026-12-20（Asia/Shanghai）
> 范围：按[本批计划](../plans/2026-12-20-utility-contracts.md)收尾 `MEM-05`（指针辅助契约）、`GEN-01`（Timer 公共约束与 ScopedTimer）、`GEN-02`（UUID）。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [当前架构](../architecture.md) · [问题与状态](../issues.md) · [上一批快照](2026-12-20-evt-01.md#summary)

<a id="summary"></a>
## 结论摘要

- **MEM-05 已修（resolved）**：[Types.ixx](../../ACFT/src/Types.ixx) 的 `Is_View` / `Is_Ref_Or_Scope` 改查 `value_type`，`PtrWrapperTraits::ele_type` 不再是“指针的指针”；`GetRawPtr` 对 Ref/Scope 直接返回 `get()`，对 View 短暂 lock 后判空返回借用指针；`ViewEqual` 与 `View::operator==` 一致；`RefCast` / `ScopeCast` 加可转换约束。测试还暴露了 `Scope` 转换移动构造缺少友元、无法读 peer 的 `m_Obj`，已补 `friend class Scope<U>`。
- **GEN-01 已修（resolved）**：[Timer.ixx](../../ACFT/src/Util/Timer.ixx) 不再引用 MSVC 内部 `std::_Is_ratio_v`，改用公开的 `period::type` / `num` / `den` 约束；`ScopedTimer` 对空回调安全返回，改用 `steady_clock` 并把回调 `std::move` 入成员。[MathHelper.ixx](../../ACFT/src/Util/MathHelper.ixx) 补上 `<limits>`。
- **GEN-02 已修（resolved）**：[UUID.cpp](../../ACFT/src/UUID.cpp) 在互斥锁保护下从 `mt19937_64` 取两个随机 64 位（不再用秒级时间哈希做 high），零值重试；`operator bool` 检查两个字段，移动构造/移动赋值把 low/high 都清零且自移动无副作用。仍不是 RFC 4122 / 密码学随机。
- **验证**：临时 selftest 新增 **20 checks**（MEM-05 9、Timer 5、UUID 6），总数 **4,097 → 4,135**；Release / Debug / ASan Release 均 0 failure，Release `--scale=10` 为 40,135 checks。最终 Release / Debug clean Rebuild 0 error / 0 warning，Sandbox 截图、Escape、16 字节存档正常。

<a id="mem-05"></a>
## MEM-05：指针辅助契约

- 原 `Is_Ref_Or_Scope` 要求 `T::element_type`，`Is_View` 也查 `decltype(lock())::element_type`，但 `Ref` / `Scope` / `View` 实际只提供 `value_type`；同时 View 分支返回 `lock().get()` 的指针类型，`PtrWrapperTraits::ele_type*` 得到 `T**`。这些模板从未实例化，所以缺陷未在构建中暴露。
- 修复后的 concept：`Is_View<T>` 用 `decltype(t.lock())::value_type`；`Is_Ref_Or_Scope<T>` 先要求 `!Is_View<T>` 再检查 `T::value_type` 和 `get()`；`PtrWrapperTraits<Wrapper>::ele_type` 就是 `Wrapper::value_type`。`PtrWrapper<Ref<T>>`、`Scope<T>`、`View<T>` 的静态断言全部通过，且 `View<T>` 不再同时被算作 Ref/Scope。
- `GetRawPtr` 对 Ref/Scope 就是 `wrapper.get()`；对 View 在函数内取临时强引用、若有效返回其 `get()`，否则 nullptr，并注明返回指针是借用，强引用在函数返回时结束。`ViewEqual` 直接委托 `View::operator==`，双方均过期时也保持一致（不再额外 lock 两次）。
- `RefCast<T1>` / `ScopeCast<T1>` 增加 `requires std::convertible_to<T2*, T1*>`：只接受静态可转换的上转；非法的 Derived←Base 方向由 concept 拒绝，不提供运行时下行检查。
- **新发现并修复**：第一次用 `ScopeCast<VerifyBase>(Scope<VerifyDerived>&&)` 编译时报 C2248（`Scope<T>` 的转换移动构造读取 `other.m_Obj`，但只 friend 了 `Ref`）。在 [Memory.ixx](../../ACFT/src/Util/Memory.ixx) 增加 `template<typename U> friend class Scope;` 后编译通过，`ScopeCast` 真正可用。
- 新增 9 条运行时检查：`GetRawPtr(Ref)`、活的 `GetRawPtr(View)`、过期 View 返回空、`GetRawPtr(Scope)`、RefCast 上转及源清空、ScopeCast 上转及源清空、非法下转被 concept 拒绝、ViewEqual 活相等/不等、过期副本仍相等。另有多条 `static_assert` 覆盖 traits 与 `PtrWrapper`。

<a id="gen-01"></a>
## GEN-01：Timer 与 ScopedTimer

- [Timer.ixx](../../ACFT/src/Util/Timer.ixx) 原 `Duration_Convertible` 依赖内部 `std::_Is_ratio_v`。现定义公开形态检查 `RatioPeriod<Period>`（要求 `period::type`、`num`、`den`），`Duration_Convertible<type,period> = is_arithmetic_v<type> && RatioPeriod<period>`；`NormalTimer<float, millisecond>` 的现有 `FPSProfiler` 使用和测试继续编译。
- `ScopedTimer` 构造时把 `std::function` 以 `std::move` 存入成员；析构先判 `if (m_Callback)`，空回调不再在析构时调用空函数而 terminate。计时从 `high_resolution_clock` 换成 `steady_clock`（`NormalTimer` 原就使用它），两类 time_point 类型同步更改。
- 新增 5 条检查：`NormalTimer` 的 `GetElapsedAndFlush()` / `GetElapsed()` 非负；`ScopedTimer` 非空回调析构时恰好调用一次且耗时非负；空 `std::function` 析构安全；可移动回调的路径仍会调用。另有 `Duration_Convertible` 正反 `static_assert`（合法 ratio、非算术 Rep、非 ratio Period 被拒）。
- [MathHelper.ixx](../../ACFT/src/Util/MathHelper.ixx) 的 `std::numeric_limits` 使用补上显式 `<limits>` include；`Direction` 的六个常量命名空间保持原样（有意常量，不是待修缺陷）。

<a id="gen-02"></a>
## GEN-02：UUID

- [UUID.cpp](../../ACFT/src/UUID.cpp) 原来在无锁状态下共享 `mt19937_64` 与 `uniform_int_distribution`，且 high 字段来自 `system_clock` 秒数的哈希，同一秒内高 64 位相同。现在构造函数在 `std::mutex` 内连续取 low/high 两个 `uint64_t` 随机值；两者同时为 0 时重试；不再依赖 clock。
- `operator bool` 从只查 `pack.high != 0` 改为 `(pack.low | pack.high) != 0`：任何构造值都为 true，移动后为空。移动构造与移动赋值同时清 low/high；移动赋值检查自赋值，自移动保持值不变。constructor / copy / equality / hash 的既有接口不变。
- 新增 6 条检查：构造值非空且不同、拷贝相等与 hash 相同、移动构造清源、移动赋值清源、自移动保持值；最后以 4 个线程各生成 `1000 × scale` 个 UUID 并查重（scale=10 时 40,000 个），全部唯一。**这不是 TSAN 数据竞争证明**，只验证互斥实现下的功能结果。
- 边界：仍只是随机 128 位标识，不是 RFC 4122 标准格式，也不用于安全目的；未增加 nil UUID 构造或字符串化接口。

<a id="verification"></a>
## 构建与最终验证

- 在上一轮保存的 `VerifySelftest.cpp` 上新增 `TestUtilityContracts()` 与新的静态断言，临时接入 Sandbox main 并重新生成工程。测完删除临时源、恢复 `Sandbox.cpp` 并重新 premake；最终工程没有 `VerifySelftest` 残留，未引入常驻测试框架。

| 运行 | scale | checks | failures | 耗时 |
|---|---:|---:|---:|---:|
| Release，普通 | 1 | 4,135 | 0 | 126 ms |
| Release，普通 | 10 | 40,135 | 0 | 955 ms |
| Debug，普通 | 1 | 4,135 | 0 | 268 ms |
| Release，MSVC ASan（同前轮临时 `EnableASAN` + 关闭容器注解环境） | 1 | 4,135 | 0 | 792 ms |

- 四次运行 exit 0、stderr 空；ASan 输出 `sanitizer=asan`，没有报告。本轮没有重跑 ASan Debug 或 `--scale=200` 长时，也没有 TSAN/泄漏统计。
- 首次带新断言的编译复现了 MEM-05 内的 `Scope` 友元问题（C2248）；补 friend 后临时 Release / Debug / ASan Release 构建均通过且无 warning/error。最终干净重建：Release / Debug 均 exit 0、**0 error / 0 warning**（`Sandbox.exe` 14:32:02 / 14:32:47）。
- 最终 Release Sandbox：stdout `[14:32:51] [OpenGL] OpenGL Version: 4.6.0 NVIDIA 581.94`，CUA 截图可见蓝底精灵；窗口定向 Escape 后进程退出，`data/pos_data.ado` 14:32:59 写入 16 字节，SHA-256 仍与启动前一致（`0B2A64AD…24EA92E9`，解码 `x=608, y=753`）。

<a id="boundary"></a>
## 未做 / 仍未验证

- `GetRawPtr(View)` 是借用，不延长对象寿命；`RefCast` / `ScopeCast` 仍是显式模板目标、只支持静态可转换的上转，没有泛化到跨类型 `View` 或运行时 downcast。
- UUID 仍是自定义随机 id，不是 RFC 4122；`std::hash<UUID>` 未改。并发 UUID 检查只验证唯一性/不崩溃；编译器/ASan 没有 TSAN 的竞争检测。
- 未用已删除的 `Optional` 等历史工具没有恢复；未处理 `GEN-04`、`RED-01/02` 或其它 open/partial 项。`EVT-03`、`MEM-07` 的跨线程/并发回收边界仍未修。
- 其它未验证边界仍见 [issues.md](../issues.md#unverified)；旧快照不改写。

<a id="commits"></a>
## 提交

- 代码提交：`e6f7e3d` — `fix: repair pointer helper contracts, Timer, and UUID generation`（6 文件：[Types.ixx](../../ACFT/src/Types.ixx)、[Timer.ixx](../../ACFT/src/Util/Timer.ixx)、[MathHelper.ixx](../../ACFT/src/Util/MathHelper.ixx)、[UUID.ixx](../../ACFT/src/UUID.ixx)、[UUID.cpp](../../ACFT/src/UUID.cpp)、[Memory.ixx](../../ACFT/src/Util/Memory.ixx)）。
- 文档提交：本记录、[本批计划](../plans/2026-12-20-utility-contracts.md)与 issues/architecture/README 的同步更新；仅本地，未推送。
