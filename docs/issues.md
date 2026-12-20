# ACFT 问题与状态

> 类型：常驻 · 状态 ｜ 最近核对：`render_dev` @ `8852c22`，2026-12-20（Asia/Shanghai）
> 用法：ID 是稳定引用，不换号。状态取值：`resolved`（已验证或已不在验收构建）、`partial`（主要部分已做，边界仍在）、`open`（未修）、`known debt`（已接受暂不修）、`frozen`（明确冻结/未接线）。
> 原始证据统一见[审阅快照的完整问题清单](reviews/2026-12-19.md#findings)，首轮执行见[执行记录](reviews/2026-12-19-execution.md)，2026-12-19 后续见[后续执行快照](reviews/2026-12-19-followup.md#summary)与[鼠标复验补记](reviews/2026-12-19-mouse.md#summary)，2026-12-20 见[渲染健壮性执行快照](reviews/2026-12-20-render-robustness.md#summary)、[事件信息与输入语义执行快照](reviews/2026-12-20-event-api.md#summary)、[序列化与缓冲区安全执行快照](reviews/2026-12-20-serialization.md#summary)与[验证收口执行快照](reviews/2026-12-20-verification.md#summary)及[SER-02 修复执行快照](reviews/2026-12-20-ser-02.md#summary)、[工具边界收口执行快照](reviews/2026-12-20-util-boundaries.md#summary)及[EVT-01 执行快照](reviews/2026-12-20-evt-01.md#summary)及[工具契约收尾执行快照](reviews/2026-12-20-utility-contracts.md#summary)、[REN-08 执行快照](reviews/2026-12-20-ren-08-textures.md#summary)、[REN-08 显示补验](reviews/2026-12-20-ren-08-visual.md#summary)、[REN-06 执行快照](reviews/2026-12-20-ren-06-camera.md#summary)、[RUN-06 执行快照](reviews/2026-12-20-run-06-frame-pacing.md#summary)、[RUN-06 验证补口执行快照](reviews/2026-12-20-run-06-verification-closure.md#summary)、[应用内坐标与指针语义执行快照](reviews/2026-12-20-application-coordinates.md#summary)、[GEN-04 执行快照](reviews/2026-12-20-gen-04-contracts.md#summary)、[RED 清理执行快照](reviews/2026-12-20-red-cleanup.md#summary)。问题不重复展开长证据。
> [返回文档入口](README.md) · [文档约定](conventions.md) · [当前架构](architecture.md) · [最近计划](plans/2026-12-20-red-cleanup.md)

<a id="active"></a>
## 仍需关注（open / partial / known debt）

| ID | 级别 | 状态 | 当前摘要与下一步 |
|---|---|---|---|
| RUN-04 | S1 | partial | 默认 Render-only 的退出握手/join 已修；Event-only、Event+Render、无线程组合仍冻结且不可用。解冻前不将其列为支持配置。 |
| RUN-05 | S1 | known debt | GLFW 窗口/事件/GL 上下文在渲染线程，未迁回主线程（决策 3）；本机默认路径已实测，不作跨平台/任意驱动保证。 |
| EVT-03 | S2 | open | **2026-12-20**：5 个内置事件类型已补 `Name(...)`；源码/架构注明支持配置为单一（render 线程）事件域，仍无跨线程锁。下一步：跨线程事件时再做锁/每线程队列。 |
| MEM-07 | S2 | open | **2026-12-20**：已删未用的 `Emplace`、`AtomicScopeNode` 与 `QueueNodeType`，只保留 `Ref<T>` 路径并注明 Push/Pop 必须串行；并发回收/ABA 与 hazard/epoch 未修，仍 open。 |
| MEM-08 | S2 | partial | `Optional` 已删除；`VectorRef` 的问题仍在，随 RenderPipeline 冻结。 |
| REN-11 | S2 | partial | **2026-12-20**：DPI/应用内坐标切片已处理：应用内坐标、`GetCursorPos`、`MousePosInfo` 统一为与显示缩放无关的 framebuffer 像素空间；`Window::SetCursorCaptured` / `IsCursorCaptured` 提供隐藏抓取的虚拟位置相对增量。见[应用内坐标执行快照](reviews/2026-12-20-application-coordinates.md#summary)。仍未启用深度测试/剔除/MSAA；未实际切换 DPI/跨屏，快速 resize 的帧级体验未验证。 |

<a id="resolved"></a>
## 已解决（resolved）

| ID | 级别 | 结果 |
|---|---|---|
| BLD-01 | S0 | 显式特化导出问题随 CoTask 缩减、UI/Maths 冻结移出验收构建。 |
| BLD-02 | S0 | 泛型协程的 requires 括号错误随删除消失，只保留 `TimestepTask<void>`。 |
| BLD-03 | S0 | `MetaGen.ixx` 已删除。 |
| BLD-04 | S0 | 两处 `EnhancingFuncs` 导入/依赖已移除。 |
| BLD-05 | S0 | `OpenGLRenderer.cpp` 已迁到 `TemplateHelper::Variant`。 |
| BLD-06 | S1 | `SpecializationOf` 去 cvref、`_SamePrimary` 比较右侧已修。 |
| BLD-07 | S1 | `ACFT.ixx` 已补 `export import Event;`。 |
| RUN-01 | S1 | Application 订阅回调改捕获裸指针，退出析构生效（`AppExisted` 已随 RED-02 清理删除，不影响本修复）；Camera 自动订阅已删。 |
| RUN-02 | S1 | 默认路径：`running`/`m_Running`/窗口宽高原子化，`m_Sprite` 加锁，事件 `GetInfo` 判空后使用。 |
| RUN-03 | S1 | `Thread` 构造时序、detach 标记、锁外 join 等已重写。 |
| RUN-07 | S2 | **2026-12-20**：Sandbox `MyLayer` 改持自己的 `Ref<Renderer>` 值，不再是指向单例内部的引用；App/Layer 释放后再清理 Renderer，默认退出与保存正常（见[本轮快照](reviews/2026-12-20-render-robustness.md#run-07)）。 |
| COR-01 | S1 | `TimestepTask<void>` 改 move-only、空/已完成不 resume、总销毁 frame；Sandbox 使用已修。 |
| COR-02 | S2 | 未接入的 `Task<T>`、`TimestepTask<T>`、`CoGenerator` 已删除。 |
| EVT-02 | S1 | **2026-12-19**：`Subscribe`/`Unsubscribe` 加锁；`DistributeEvent` 锁内清理过期 key 并复制快照，锁外 lock+调用，回调可重入。Debug/Release 自测 5 项通过（见[后续执行快照](reviews/2026-12-19-followup.md#evt-02)）。 |
| EVT-04 | S2 | **2026-12-20**：两种 `AttachInfo` 都用 `remove_cvref_t` 处理类型，左值/显式模板不再静默丢弃；`GetInfo<T>()` 返回 `const T*`、`Const()` 仍阻止 AttachInfo；自测 5 项通过（见[本轮快照](reviews/2026-12-20-event-api.md#evt-04)）。 |
| EVT-05 | S2 | **2026-12-20**：新增 `InputAction`（release/press/repeat），`KeyInfo`/`MouseButtonInfo` 追加 `action` 并注明 `keycode` 是 GLFW 原始码；回调映射 action，Sandbox ESC/左键释放改用 `action==release`，系统输入点击与 ESC 回归通过（见[本轮快照](reviews/2026-12-20-event-api.md#evt-05)）。 |
| EVT-01 | S2 | **2026-12-20**：按所有者选型保持默认同步回调；补全 EventManager 可选队列（空事件/空类型保护、`PollEventAndDistribute` 返回是否分发、`PollAllEventsAndDistribute` 排空、`GetQueuedEventCount`）；恢复并注册 GLFW `ScrollCallback` 同步分发 `SCROLL`；`EndScene` 排空 resize 队列并只应用最新有效尺寸（容量 30，仍丢最旧）。4,115 checks 与实窗探针通过，见[EVT-01 执行快照](reviews/2026-12-20-evt-01.md#summary)。 |
| MEM-01 | S1 | `Ref` 赋值/reset/空指针/自赋值等已修并由 153 checks 覆盖。 |
| MEM-02 | S2 | `Scope` 移动赋值/置空泄漏已修。 |
| MEM-03 | S1 | `View` 弱计数、拷贝/移动/赋值、原子 `lock()`、比较返回类型与 hash 已修。 |
| MEM-04 | S1 | `EnableRefFromThis` 安装时序已修；Camera 的无用自动订阅已删。 |
| REN-01 | S0 | Sandbox 显式 `SetShader/SetCamera`，`DrawTesselator` 对空 shader/camera 记日志返回。 |
| REN-02 | S1 | **2026-12-19**：删除 EndScene 按无序 map 的延迟 flush，改为 `DrawTesselator` 按调用顺序即时绘制；多纹理与覆盖顺序自测通过（见[后续执行快照](reviews/2026-12-19-followup.md#ren-02-03)）。 |
| REN-03 | S1 | **2026-12-19**：VBO 按字节/布局 stride 与每批 1000 图元计算，EBO 同容量生成；补 line 初始化、各图元 draw mode 与正确索引数；容量边界六图元自测无 GL 错误（见[后续执行快照](reviews/2026-12-19-followup.md#ren-02-03)）。 |
| REN-05 | S2 | **2026-12-20**：显式请求 GL 4.5 兼容上下文；compile/link 状态检查、失败日志与清理；失败程序不缓存；sampler `u_Texture` 显式设 0；uniform 名 NUL 安全；`ShaderLib::Cleanup` 接入退出清理并容忍缺失/空目录；无效 shader 注入自测不崩溃（见[本轮快照](reviews/2026-12-20-render-robustness.md#ren-05)）。 |
| REN-07 | S2 | **2026-12-20**：Vertex 固定为 Pos+UV 规范布局，删除未用且会错位的 Color/Texture 属性路径；大小按现存组件计算、拷贝/PushVertex 正确；`VertexBuffer::Init` 补 Bind；Debug/Release 自测各 5 项通过（见[本轮快照](reviews/2026-12-20-render-robustness.md#ren-07)）。 |
| REN-09 | S2 | Sprite 零间隔死循环、Scope 重载 UAF、旧帧残留、空帧异常已修。 |
| REN-10 | S1 | GL 资源移动/析构/销毁顺序已修（`GLShader` 析构、`VAO` 先于 VBO 等）。 |
| REN-12 | S2 | 标准光标按窗口/类型缓存并析构释放；无边框拖窗仍未启用。 |
| SER-01 | S2 | **2026-12-20**：`.ado` 格式不变；`ObjDataFile::Open` 失败返回 null，`ReadObj` 校验头/剩余长度/短读/超大长度；`Buffer` 改偏移+memcpy、禁 copy/move、越界 sticky `HasReadError`；`Deserialize` 对 null/坏记录回退空 `DataProvider`；自测 Release 15 项、Debug 全通过，重启读回实机验证（见[本轮快照](reviews/2026-12-20-serialization.md#summary)）。 |
| SER-02 | S2 | **2026-12-20**：`ObjDataFile::IsReadable()` 在 `peek()` 前保存 `rdstate()`，命中 EOF 后 `clear(state)` 恢复查询前状态，不再留下 `eofbit` 阻塞同对象随后 `Serialize`；保留原有 `failbit`/`badbit`。临时新增 16 条断言（全套 4,092 checks）Release/Debug 通过，旧代码上 5 FAIL；见[SER-02 修复执行快照](reviews/2026-12-20-ser-02.md#summary)。 |
| MEM-06 | S2 | **2026-12-20**：`IsInPool` 改 `uintptr_t` 地址区间 + 槽步长，排除 one-past-end；池满回退用对齐全局分配并记录在锁保护集合中；空/外部指针与 double free 只 warn 忽略；删除未用的 Ext/PoolCapacity 与 `vector<bool>` 分支。新增边界回归与原有压力通过，见[工具边界收口执行快照](reviews/2026-12-20-util-boundaries.md#summary)。 |
| MEM-05 | S3 | **2026-12-20**：`Is_View`/`Is_Ref_Or_Scope` 改查 `value_type`，`PtrWrapperTraits::ele_type` 修正；`GetRawPtr` 支持 Ref/Scope/View（View 短暂 lock，返回借用）；`ViewEqual` 委托 `View::operator==`；`RefCast`/`ScopeCast` 约束为静态可转换上转，并补 `Scope<U>` friend 让 ScopeCast 可实例化。新增 9 checks 与 static_assert，见[工具契约收尾执行快照](reviews/2026-12-20-utility-contracts.md#summary)。 |
| GEN-01 | S2 | **2026-12-20**：`Duration_Convertible` 去掉 `std::_Is_ratio_v`，改用公开 `RatioPeriod`（`type/num/den`）；`ScopedTimer` 空回调安全、`steady_clock`、移动回调；`MathHelper` 补 `<limits>`。新增 5 checks 与编译断言，见[快照](reviews/2026-12-20-utility-contracts.md#summary)。 |
| GEN-02 | S2 | **2026-12-20**：UUID 在互斥锁内生成两次 64 位随机值（零值重试），不再用时间哈希；`operator bool` 检查两个字段，移动清零、自移动安全。4 线程唯一性回归、共 6 checks，见[快照](reviews/2026-12-20-utility-contracts.md#summary)。仍非 RFC 4122。 |
| GEN-04 | S3 | **2026-12-20**：`ACFT_LOG_FATAL` 为不可返回（有日志 critical+flush，所有构建 exit 1；四处调用点不再各自 exit），`Logger::Init` 幂等、非致命日志空 logger 安全，GL 日志分 info/warn/error；7 个 Config setter 返回 bool，锁后 false/原值/warn，删无消费者 texture path API；FPS 保持默认关闭的显式诊断，Dist 仍有意无日志。4,201 checks（18 新增）、ASan Release、scale10/200、最终 Release/Debug/Dist clean Rebuild 与默认窗口/Dist 窗口回归通过；见[GEN-04 执行快照](reviews/2026-12-20-gen-04-contracts.md#summary)。 |
| RED-01 | S3 | **2026-12-20**：删除旧入口副本 `ACFT/include/ACFTEngine.h`、空 `Application.cpp`、无消费者 `Base_glm.ixx`；`ACFT/src/ACFTEngine.h` 仍被 Sandbox include，`Reflection.h` 仅由冻结 Maths include 而保留（GEN-05）。删除后全仓无残留引用；4,201 checks、Release/Debug/ASan Release、scale10/200 与三配置 clean Rebuild 通过；见[RED 清理执行快照](reviews/2026-12-20-red-cleanup.md#summary)。 |
| RED-02 | S3 | **2026-12-20**：删除无调用者的 `Application::AppExisted`/`s_AppCreated`、`Renderer::SetPrimitive` 纯虚接口与 `OpenGLRenderer::m_CurrentPrimitive`、`Atlas::AddTexture(Image&&)` 转发重载及无用 `<utility>` import；其余候选保留（滚动回调/清理调用已用、Image 已修、指针辅助已修、冻结 UI 项）。4,201 checks 与 clean Rebuild 等通过；见[RED 清理执行快照](reviews/2026-12-20-red-cleanup.md#summary)。 |
| REN-08 | S2 | **2026-12-20**：多行 Atlas UV 改为按写入行顺序的 V 带（`row/rows .. (row+1)/rows`）；Image 加载统一请求 RGBA、非 RGBA 源记 warn 后转换；保留失败/空数据与下游 RGBA 检查。新增 8 checks（2×2 Atlas UV/中点采样、PGM/PPM 转 RGBA），见[REN-08 执行快照](reviews/2026-12-20-ren-08-textures.md#summary)；真实窗口 2×2 三通道 PPM 显示见[显示补验](reviews/2026-12-20-ren-08-visual.md#summary)。 |
| REN-06 | S2 | **2026-12-20**：正交相机 VP 改为围绕视图中心的世界空间 `R(angle) * S(scale)` 后再正交投影（`scale=1`、`angle=0` 与旧矩阵一致）；`AppPosToWorldPos`（REN-06 时名 `WindowPosToWorldPos`）成为同 VP 的逆（含旋转与缩放中心，user area 用整数像素矩形）；`PerspectiveCamera` 补 `OnEvent` 并用 Pos/yaw/pitch/FOV/传入 aspect 构造、极点 pitch 夹紧；`OpenGLRenderer` 用 `SetWindowDrawArea` 实际设置的视口宽高传给相机并同步 resize 排水。新增 23 checks（总数 4,166）；实窗 +90° 旋转截图（bbox 98×138，默认 137×98）与系统鼠标中心点击 (828,499) 通过，见[REN-06 执行快照](reviews/2026-12-20-ren-06-camera.md#summary)。 |
| RUN-06 | S2 | **2026-12-20**：默认 Render-only 主循环改为 60 Hz 固定步长：`FixedStepAccumulator`（整数纳秒累加，一次 elapsed 夹到 100 ms、60 Hz 下最多 6 步），`OnUpdate` 的 `time_step` 恒为 16.666666 ms，`sleep_for(GetTimeUntilNextStep())` 到下一步；每步后检查 `ShouldClose`。**未做**主线程/渲染线程硬帧同步，其它线程配置仍冻结。新增 11 checks（总数 4,177），实窗探针 234 次 update 平均 16.663 ms、`step_min==step_max==16.666666`，见[RUN-06 执行快照](reviews/2026-12-20-run-06-frame-pacing.md#summary)。 |

<a id="frozen"></a>
## 冻结（frozen）

| ID | 级别 | 当前边界 |
|---|---|---|
| UI-01 | S0 | UI/Maths 整体从构建排除，源码保留；不承诺可编译，不修语义。 |
| UI-02 | S1 | ScreenQuadTree 的递归/命中问题未修，随 UI 冻结。 |
| UI-03 | S2 | UIElement/Manager 生命周期/所有权不闭环未修，随 UI 冻结。 |
| UI-04 | S2 | UI 未接渲染，控件空实现，随 UI 冻结。 |
| REN-04 | S2 | RenderPipeline/FBO 未完成且未接线，继续冻结。 |
| GEN-03 | S3 | PhysicsComponents 只是字段占位，无物理系统；保留字段，不补系统。 |
| GEN-05 | S3 | Reflection.hpp 已删除；Reflection.h 只被冻结的 Maths 使用，随 Maths 冻结。 |

<a id="unverified"></a>
## 未验证 / 待复验

- **已补验**：阶段 3 后的真实系统鼠标左键点击（日志 `Sprite moved to pos [x = 811, y = 550]!`、截图位置一致、退出后存档与重启恢复一致）和顶部 80px 手形光标均已通过，见[鼠标复验补记](reviews/2026-12-19-mouse.md#summary)；不再待复验。
- **Debug GUI**：本轮已确认 Debug Sandbox 进程存活、`MainWindowTitle=Sandbox`、`Responding=True`，并输出 `OpenGL Version: 4.6.0 NVIDIA 581.94`；由于 CUA 对新 exe 路径的访问批准未获响应，未取得 Debug 窗口截图，也未在 Debug 窗口内做交互。Debug 构建的 EVT/REN 自测在无此限制下已运行并通过。
- **2026-12-20 验证收口**：见[验证收口执行快照](reviews/2026-12-20-verification.md#verification)。临时 MSVC ASan Release / Debug 自测各 4,076 checks 通过；普通 Release `--scale=200` 19.35 秒 / 800,076 checks 通过；受控越界探针确认 ASan 生效。范围限 Buffer/序列化、事件重入、ObjectPool（含 multi_threaded）与 LockfreeQueue 单线程。没有 TSAN、泄漏统计、长时间 GUI soak 或其它线程配置验证。验证轮时仍开放的 `MEM-06` 与验证轮新发现的 `SER-02` 已在后续批次修复（见[SER-02 修复执行快照](reviews/2026-12-20-ser-02.md#summary)、[工具边界收口执行快照](reviews/2026-12-20-util-boundaries.md#summary)）；`MEM-07` / `EVT-03` 后来只做了无选型清理，边界仍 open。这些未验证边界不能当成已通过。
- **2026-12-20 工具边界收口**：见[工具边界收口执行快照](reviews/2026-12-20-util-boundaries.md#verification)。临时 selftest 4,097 checks 在 Release / Debug 与 ASan Release 通过；最终 clean Rebuild 0 error / 0 warning。`MEM-06` 转 resolved；`MEM-07` / `EVT-03` 只做无选型清理，边界仍 open；`EVT-01` 当时待所有者选型、未做（随后已按选型补全，见下条）。
- **2026-12-20 EVT-01**：见[EVT-01 执行快照](reviews/2026-12-20-evt-01.md#verification)。默认同步回调未改，补全可选队列（新增 18 条断言，总共 4,115 checks）、恢复并注册 `ScrollCallback`、resize 每帧排空取最新（40 条探针→drained=30/latest=679×519）。Release/Debug 普通、ASan Release 与最终 clean Rebuild 通过；最终 Sandbox 截图、Escape、16 字节存档通过。未测真实快速拖动窗口的帧级延迟/DPI；`MEM-07` / `EVT-03` 的并发边界仍 open。
- **2026-12-20 工具契约收尾**：见[快照](reviews/2026-12-20-utility-contracts.md#verification)。新增 20 checks（MEM-05 9 / Timer 5 / UUID 6），全套 4,135；Release/Debug 与 ASan Release 通过，Release `--scale=10` 为 40,135；clean Rebuild 与最终 Sandbox 通过。并发 UUID 只验唯一性（没有 TSAN），`GetRawPtr(View)` 是借用；当时未重跑 ASan Debug 或 `--scale=200`。
- **2026-12-20 REN-08**：见[REN-08 执行快照](reviews/2026-12-20-ren-08-textures.md#verification)。新增 8 checks（总数 4,143）；2×2 Atlas UV/中点采样与 PGM/PPM 转 RGBA、2 条转换 warn、4 通道 PNG 通过；Release/Debug/ASan Release 与最终 clean Rebuild 通过。**已补做**真实窗口 2×2 三通道 PPM 图集显示（CUA 截图 + Pillow 像素核对，四色与象限正确），见[REN-08 显示补验](reviews/2026-12-20-ren-08-visual.md#summary)；当时未重跑 ASan Debug 或 `--scale=200`。
- **2026-12-20 REN-06**：见[REN-06 执行快照](reviews/2026-12-20-ren-06-camera.md#verification)。新增 23 条正交/透视/视口数学 checks（总数 4,166）；Release / Debug / ASan Release 0 failure；实窗 +90° 旋转截图 bbox 98×138（默认 137×98），系统鼠标点击中心日志 (828,499) 接近理论 (830,500)；复原后 clean Rebuild 与默认 Sandbox / Escape / 存档通过。透视相机只在 CPU 上验证；未对 whole/user 视口切换或自定义 user area 做真窗量测，当时未重跑 ASan Debug、`--scale=10` 或 `--scale=200`；`scale` 仍须非零。
- **2026-12-20 RUN-06**：见[RUN-06 执行快照](reviews/2026-12-20-run-06-frame-pacing.md#verification)。默认主线程 60 Hz 固定步长（16,666,666 ns，time_step 16.666666 ms），100 ms 单次补步上限，11 条新 checks（4,177 总数），Release / Debug / ASan Release 0 failure；实窗探针 234 次 update / 3882.371 ms，平均间隔 16.663 ms（min 14.776，max 31.498，OS 调度抖动），step_min==step_max==16.666666；clean Rebuild、默认 Sandbox、Escape、存档通过。**未做**主/渲染线程硬帧同步；当时未重跑 ASan Debug、`--scale=10`、`--scale=200`（随后由验证补口补齐，见下）。
- **2026-12-20 RUN-06 验证补口**：见[验证补口执行快照](reviews/2026-12-20-run-06-verification-closure.md#verification)。临时复用 4,177-check selftest：ASan Debug 4,177 checks / 0 failure / exit 0 / stderr 空（`sanitizer=asan`）；普通 Release `--scale=10` 40,177 checks / 957 ms、`--scale=200` 800,177 checks / 19,039 ms，均 0 failure / exit 0 / stderr 空；另跑 `--scale=1` 4,177 checks 作核对。临时 ASan Debug 构建有 1 条预期的 `LNK4300`（忽略 `/INCREMENTAL`，同首轮 ASan Debug），最终 Release / Debug clean Rebuild 0 diagnostics；CUA 默认 Sandbox 截图正常、Escape 退出、16 字节存档 hash 未变。无生产代码改动；ASan Debug 下的 Engine/GUI 启动、TSAN、长时间 soak 仍未验证。
- **2026-12-20 应用内坐标与指针语义**：见[执行快照](reviews/2026-12-20-application-coordinates.md#verification)。新增 `ApplicationPosition` / `WindowPosToApplicationPos`，`GetCursorPos` 与 `MousePosInfo` 统一为左上原点、framebuffer 像素、与显示缩放无关的应用内坐标；`SetCursorCaptured` / `IsCursorCaptured` 提供 GLFW_CURSOR_DISABLED 虚拟位置。新增 6 checks（4,183 总数），Release / Debug / ASan Release 均 0 failure；最终 Release `--scale=10` / `200` 为 40,183 / 800,183。200% 实窗未捕获事件/查询 (831,502) 一致，捕获虚拟位置跨负值、重复动作 delta=(-172,-50)；最终 Release / Debug clean Rebuild 0 diagnostics，默认 Sandbox、Escape、16 字节存档 hash 正常。未实际切换显示缩放、跨显示器、失焦或运行中关闭捕获；未测鼠标硬件 DPI/指针加速；未跑 ASan Debug、TSAN、长时间 soak。
- **2026-12-20 GEN-04**：见[执行快照](reviews/2026-12-20-gen-04-contracts.md#verification)。新增 18 checks（总数 4,201）：日志重复初始化/空 logger、GL 等级、配置锁前后返回值与 warn；Release / Debug / ASan Release 和 Release `--scale=10/200`（40,201 / 800,201 checks）均 0 failure。FATAL 的有日志、无 logger 与 Dist 无日志编译三条子进程探针退出 1；最终 Release / Debug / Dist clean Rebuild 0 diagnostics，默认 Release 与 Dist Sandbox 均 Escape 退出且存档 hash 稳定。未人为强迫真实 GLFW/GLEW 初始化失败；未跑 ASan Debug、TSAN 或 soak；未做启用 FPS 后的实窗输出探针。
- **2026-12-20 RED 清理**：见[RED 清理执行快照](reviews/2026-12-20-red-cleanup.md#verification)。本轮是死文件/API 清理，不加 checks，沿用 4,201：Release 4,201 / 127 ms、Debug 4,201 / 266 ms、ASan Release 4,201 / 808 ms、Release scale10 40,201 / 973 ms、scale200 800,201 / 19,209 ms，均 0 failure、stderr 空；最终 Release / Debug / Dist clean Rebuild 0 diagnostics，默认 Release 实窗截图、Escape 与存档 hash 稳定。删除导出 API（`AppExisted` / `SetPrimitive` / rvalue `AddTexture` / `Base.glm`）没有仓库外兼容 shim；未跑 ASan Debug、TSAN 或 soak，未重验冻结 UI/Maths 可编译。
- 其余未验证边界保持[执行记录](reviews/2026-12-19-execution.md#verification)所列：其它线程配置未构建；FBO/非 Sandbox 路径未实际执行；未做精确毫秒帧间隔测量。验证轮之外仍没有 TSAN / 未初始化读检查 / 泄漏统计 / 长时间 GUI soak。
- 可重现性提醒：`data/` 不在 postbuild 中；Debug 输出目录需要自行准备 `data/pos_data.ado` 才能走 SavePos/LoadPos 的自定义路径（缺失时读取失败会走默认位置，不应作为已验证）。
