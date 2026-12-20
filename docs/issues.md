# ACFT 问题与状态

> 类型：常驻 · 状态 ｜ 最近核对：`render_dev` @ `8852c22`，2026-12-20（Asia/Shanghai）
> [返回文档入口](README.md) · [文档约定](conventions.md) · [当前架构](architecture.md) · [全部记录](README.md#records)

本页只记录**当前**状态。每个问题的证据、复现和当时数字留在对应快照里。

- 状态：`open` 未修 · `partial` 部分已修，边界仍在 · `known debt` 已知架构债，已接受暂不修 · `frozen` 冻结或未接线 · `resolved` 已关闭（含修复通过，以及删除/冻结后移出验收两类）
- 级别：S0 编译/启动阻断 · S1 崩溃、UB、挂起、生命周期错误、数据损坏风险 · S2 明显功能/资源问题或中等风险 · S3 低风险瑕疵与清理项
- 用法：ID 是稳定引用，不换号；前缀表示所属领域，见下表。详细证据在快照里，快照索引见 [README 的全部记录](README.md#records)。

**ID 前缀**（只表示领域，与级别和状态无关）：

| 前缀 | 含义 |
|---|---|
| `BLD` | 构建与模块迁移 |
| `RUN` | 启动、线程与生命周期 |
| `COR` | 协程 |
| `EVT` | 事件与输入 |
| `MEM` | 内存与通用容器 |
| `REN` | 渲染与资源 |
| `UI` | UI 与数学 |
| `SER` | 序列化 |
| `GEN` | 通用工具与其它 |
| `RED` | 冗余与删除候选 |

<a id="active"></a>
## 仍需关注

| ID | 级别 | 状态 | 现在的情况 | 下一步 |
|---|---|---|---|---|
| RUN-04 | S1 | partial | 默认 Render-only 的退出握手/join 已修；Event-only、Event+Render、无线程组合仍冻结、不可用。 | 解冻前不将其列为支持配置。 |
| RUN-05 | S1 | known debt | GLFW 窗口/事件/GL 上下文在渲染线程，未迁回主线程；只保证本机默认路径的实测结果。 | 已接受为架构债，不改线程模型。 |
| EVT-03 | S2 | open | 5 个内置事件已有 `Name`；支持范围是单一（render 线程）事件域，事件 registry 无跨线程锁。 | 跨线程事件时再设计锁/每线程队列。 |
| MEM-07 | S2 | open | `LockfreeQueue` 只保留 `Ref<T>` 串行 Push/Pop；无 hazard/epoch，并发回收/ABA 未修。 | 待另行设计。 |
| MEM-08 | S2 | partial | `Optional` 已删；`VectorRef` 的问题仍在，随 RenderPipeline 冻结。 | 随 RenderPipeline 解冻再修。 |
| REN-11 | S2 | partial | DPI/应用内坐标与指针捕获已完成；深度测试、剔除、MSAA 未启用；未做真实 DPI 切换/跨屏，快速 resize 未验证。 | 余项待另行选型。 |

<a id="unverified"></a>
## 未验证与边界

下表只列**至今仍成立**的未验证边界；各批当时的单项数字与限制仍以对应快照为准。不要把未验证项当作通过。

| 领域 | 仍未验证 / 不保证 |
|---|---|
| 线程与并发 | 只验收 Windows + MSVC v145 + 默认 Render-only；其它线程配置未构建、不可用（RUN-04、RUN-05）。无 TSAN、无泄漏统计、无未初始化读检查、无长时间 GUI soak；事件 registry 与 LockfreeQueue 的跨线程并发仍未验证（EVT-03、MEM-07）。 |
| GUI 与输入 | Debug GUI 未取得截图或交互。200% 显示缩放下测过未捕获与捕获坐标，但未在运行中切换显示缩放、跨显示器、失焦或关闭捕获；未测鼠标硬件 DPI、指针加速或 raw mouse motion；未测真实快速拖动窗口的帧级延迟。 |
| 渲染与相机 | 透视相机只做 CPU 矩阵断言，没在实窗画 3D；未做 whole/user 视口切换或自定义 user area 的真窗量测；未启用深度测试、剔除、MSAA；REN-08 实窗只覆盖 2×2 三通道 PPM，未覆盖混合尺寸、mipmap、sRGB、16 位 PNG。 |
| 验证构建 | ASan 用临时 `EnableASAN` 构建，不是常驻配置；ASan Debug 下的 Engine/GL/GUI 启动未验证。未做完整驱动/跨平台矩阵；启用 FPS 后没做实窗输出探针；未人为强迫 GLFW/GLEW 初始化失败；ObjectPool 并发测试不替代 TSAN。 |
| 其它 | FBO 与非 Sandbox 路径未实际执行；UI/Maths 冻结源码不保证可编译。 |

<a id="frozen"></a>
## 冻结（frozen）

| ID | 级别 | 当前边界 |
|---|---|---|
| UI-01 | S0 | UI/Maths 整体从构建排除，源码保留；不承诺可编译，不修语义。 |
| UI-02 | S1 | ScreenQuadTree 的递归/命中问题未修，随 UI 冻结。 |
| UI-03 | S2 | UIElement/Manager 的生命周期与所有权未闭环，随 UI 冻结。 |
| UI-04 | S2 | UI 未接渲染，控件为空实现，随 UI 冻结。 |
| REN-04 | S2 | RenderPipeline/FBO 未完成且未接线，继续冻结。 |
| GEN-03 | S3 | PhysicsComponents 只有字段占位，没有物理系统；不补系统。 |
| GEN-05 | S3 | Reflection.hpp 已删除；Reflection.h 只被冻结的 Maths 使用，随 Maths 冻结。 |

<a id="resolved"></a>
## 已关闭（resolved）速查

包括已验证修复，以及删除/冻结后不再进入验收构建的条目（看结果措辞）。这里只留一行结果；完整证据在对应批次快照或代码里。

| ID | 级别 | 结果 |
|---|---|---|
| BLD-01 | S0 | 显式特化导出错误随 CoTask 缩减、UI/Maths 冻结移出验收构建。 |
| BLD-02 | S0 | 泛型协程的 `requires` 括号错误随删除消失；只保留 `TimestepTask<void>`。 |
| BLD-03 | S0 | `MetaGen.ixx` 已删除。 |
| BLD-04 | S0 | 两处 `EnhancingFuncs` 导入/依赖已移除。 |
| BLD-05 | S0 | `OpenGLRenderer.cpp` 已迁到 `TemplateHelper::Variant`。 |
| BLD-06 | S1 | `SpecializationOf` 去 cvref、`_SamePrimary` 比较右侧已修。 |
| BLD-07 | S1 | `ACFT.ixx` 已补 `export import Event;`。 |
| RUN-01 | S1 | Application 订阅回调改捕获裸指针，退出析构生效；Camera 自动订阅已删。 |
| RUN-02 | S1 | 默认路径：`running` / `m_Running` / 窗口宽高原子化，`m_Sprite` 加锁，`GetInfo` 判空后使用。 |
| RUN-03 | S1 | `Thread` 构造时序、detach 标记、锁外 join 等已重写。 |
| RUN-07 | S2 | Sandbox `MyLayer` 改持自己的 `Ref<Renderer>` 值；App/Layer 释放后再清理 Renderer，默认退出与保存正常。 |
| COR-01 | S1 | `TimestepTask<void>` 改 move-only；空/已完成不 resume；frame 总被销毁。 |
| COR-02 | S2 | 未接入的 `Task<T>`、`TimestepTask<T>`、`CoGenerator` 已删除。 |
| EVT-02 | S1 | `Subscribe`/`Unsubscribe` 加锁；`DistributeEvent` 锁内复制快照、锁外调用；回调可重入。 |
| EVT-04 | S2 | `AttachInfo` 统一 `remove_cvref`；`GetInfo<T>()` 返回 `const T*`；`Const()` 阻止 `AttachInfo`。 |
| EVT-05 | S2 | 新增 `InputAction`（release/press/repeat）；`keycode` 注明是 GLFW 原始码；Sandbox 按 `action` 判断。 |
| EVT-01 | S2 | 默认同步回调不变；补全可选队列、恢复 `ScrollCallback`、resize 每帧排空取最新。 |
| MEM-01 | S1 | `Ref` 赋值、reset、空指针、自赋值等已修，153 checks 覆盖。 |
| MEM-02 | S2 | `Scope` 移动赋值/置空泄漏已修。 |
| MEM-03 | S1 | `View` 弱计数、拷贝/移动/赋值、原子 `lock()`、比较返回类型与 hash 已修。 |
| MEM-04 | S1 | `EnableRefFromThis` 安装时序已修；Camera 的无用自动订阅已删。 |
| REN-01 | S0 | Sandbox 显式 `SetShader`/`SetCamera`；`DrawTesselator` 对空 shader/camera 记日志并返回。 |
| REN-02 | S1 | 删除 EndScene 按无序 map 的延迟 flush，改为按调用顺序即时绘制。 |
| REN-03 | S1 | VBO 按字节/stride 与每批 1000 图元计算，EBO 同容量；补 line 与各图元 draw mode/索引数。 |
| REN-05 | S2 | 请求 GL 4.5 兼容上下文；compile/link 检查与清理；`u_Texture` 设为 0；`ShaderLib::Cleanup` 接入退出。 |
| REN-07 | S2 | Vertex 固定 Pos+UV 布局；删除错位属性路径；`GetSize`、拷贝与 `PushVertex` 修正。 |
| REN-09 | S2 | Sprite 零间隔死循环、Scope 重载 UAF、旧帧残留、空帧异常已修。 |
| REN-10 | S1 | GL 资源移动/析构/销毁顺序已修（`GLShader` 析构、VAO 先于 VBO 等）。 |
| REN-12 | S2 | 标准光标按窗口/类型缓存并释放；无边框拖窗仍未启用。 |
| SER-01 | S2 | `.ado` 格式不变；`Open`/`ReadObj`/`Buffer`/`Deserialize` 的读边界与错误返回已修。 |
| SER-02 | S2 | `IsReadable()` 保存并恢复流状态后，EOF 查询不再阻塞同一对象随后 `Serialize`。 |
| MEM-06 | S2 | ObjectPool 地址区间/槽步长、回退块、重复释放边界已修。 |
| MEM-05 | S3 | 指针辅助 traits、`GetRawPtr`、`ViewEqual`、`RefCast`/`ScopeCast` 已修并加约束。 |
| GEN-01 | S2 | `Duration_Convertible` 改用公开 `RatioPeriod`；`ScopedTimer` 空回调安全、`steady_clock`、移动回调。 |
| GEN-02 | S2 | UUID 在互斥锁内取两个 64 位随机值并零值重试；移动清零；仍非 RFC 4122。 |
| GEN-04 | S3 | FATAL 不可返回；Logger 幂等/空 logger 安全；GL 日志分级；7 个 Config setter 返回 bool；FPS 默认关闭；删除 texture path API。 |
| RED-01 | S3 | 删除旧 `ACFTEngine.h` 副本、空 `Application.cpp`、`Base_glm.ixx`；保留在用文件和冻结 Maths 的 `Reflection.h`。 |
| RED-02 | S3 | 删除 `AppExisted`/`s_AppCreated`、`SetPrimitive`/`m_CurrentPrimitive`、`Atlas::AddTexture(Image&&)` 等无引用 API。 |
| REN-08 | S2 | 多行 Atlas UV 按写入顺序；Image 统一 RGBA 并 warn；2×2 实窗显示补验通过。 |
| REN-06 | S2 | 正交 VP 的世界空间旋转/缩放与 `AppPosToWorldPos` 逆；`PerspectiveCamera` 补齐；视口取实际 `SetWindowDrawArea` 尺寸。 |
| RUN-06 | S2 | 默认 Render-only 主循环 60 Hz 固定步长（16.666666 ms），100 ms 补步上限；未做硬帧同步。 |
