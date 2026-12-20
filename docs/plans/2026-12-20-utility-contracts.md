# ACFT 下一批计划：工具契约收尾（GEN-01 / GEN-02 / MEM-05）— 2026-12-20

> 类型：常驻 · 计划（已完成） ｜ 最近核对：`render_dev` @ `e6f7e3d`（代码基线），2026-12-20（Asia/Shanghai）
> 来源：所有者于 2026-12-20 授权“有需要我决策的可以询问我，没有的话直接开始往下做”。EVT-01 已按选型完成；本批从剩余 open 项里取三个无需选型的小型工具契约问题。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [架构事实](../architecture.md) · [问题与状态](../issues.md)

<a id="scope"></a>
## 范围与顺序

1. **MEM-05（指针辅助契约）**：`Is_Ref_Or_Scope` / `Is_View` 使用 `Ref`、`Scope`、`View` 真正提供的 `value_type`；`PtrWrapperTraits` 不再返回指针类型；`GetRawPtr` 对 Ref/Scope 直接 `get()`、对 View 短暂 lock 后判空并返回原始指针；`ViewEqual` 与 `View::operator==` 一致；`RefCast` / `ScopeCast` 加 `std::convertible_to` 约束并保持只做上转。
2. **GEN-01（Timer 公共契约）**：移除 `std::_Is_ratio_v` 内部 trait，改为只依赖公开的 `num`/`den` 等接口的约束；`ScopedTimer` 允许空回调而不在析构时 terminate，使用 `steady_clock` 计时并把回调 `std::move` 入成员。
3. **GEN-02（UUID）**：构造时在锁内从 `mt19937_64` 取得 128 位随机值（不再只给 low），不再以秒级时间哈希作为 high；`operator bool` 对零值/移动后对象给出确定 false，移动把两个字段都清零。不宣称 RFC 4122 或密码学安全。
4. **验证与记录**：临时 selftest 增加包装 traits/GetRawPtr/RefCast/ScopeCast/ViewEqual、Timer 约束与 ScopedTimer 空回调、UUID 唯一性/相等/移动/并发生成；临时工程复原后 Release / Debug / ASan Release 与最终 clean Rebuild，写快照并更新 issues/architecture/README。

<a id="acceptance"></a>
## 验收标准

- [x] `Ref` / `Scope` / `View` 的 traits 断言、`GetRawPtr`、`RefCast` / `ScopeCast` 上转与 `ViewEqual` 回归通过。
- [x] `Duration_Convertible` 不再引用 `std::_Is_ratio_v`；`NormalTimer` 现有使用编译通过；`ScopedTimer` 空回调不崩溃且非空回调析构时调用一次。
- [x] 并发创建 UUID 无重复/数据竞争路径（互斥保护随机引擎），相等与移动语义回归通过。
- [x] 复原生产源后 Release / Debug clean Rebuild 0 error / 0 warning，普通 Release/Debug/ASan Release selftest 0 failure，Release Sandbox 启动/Escape/存档正常。
- [x] issues / architecture / README / 快照一致；旧快照不改写；仅本地提交。

完成记录见[工具契约收尾执行快照](../reviews/2026-12-20-utility-contracts.md#summary)。

<a id="non-goals"></a>
## 明确不做

- 不把 `RefCast` / `ScopeCast` 扩展成支持任意下转/运行时检查；不新增 `View<Base>`→`View<Derived>` 之类接口。
- 不把 UUID 改成 RFC 4122 格式、不引入加密随机源、不改 `std::hash<UUID>` 的接口。
- 不改事件线程、`LockfreeQueue` 并发或其它 open 项；不引入常驻测试框架或 CI，不推送远端。
