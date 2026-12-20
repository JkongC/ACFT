# ACFT 架构与运行事实

> 类型：常驻 · 事实 ｜ 最近核对：`render_dev` @ `8852c22`，2026-12-20（Asia/Shanghai）
> 范围：Windows + MSVC v145 + C++23 命名模块，默认 `ACFT_RENDER_THREAD`（Render-only）路径。问题状态见 [issues.md](issues.md)，证据见[审阅快照](reviews/2026-12-19.md)、[2026-12-19 后续执行](reviews/2026-12-19-followup.md)、[鼠标复验补记](reviews/2026-12-19-mouse.md)、[2026-12-20 渲染健壮性执行](reviews/2026-12-20-render-robustness.md)、[事件信息与输入语义执行](reviews/2026-12-20-event-api.md)、[序列化与缓冲区安全执行](reviews/2026-12-20-serialization.md)与[验证收口执行](reviews/2026-12-20-verification.md)、[SER-02 修复执行](reviews/2026-12-20-ser-02.md)、[工具边界收口执行](reviews/2026-12-20-util-boundaries.md)、[EVT-01 执行](reviews/2026-12-20-evt-01.md)、[工具契约收尾执行](reviews/2026-12-20-utility-contracts.md)、[REN-08 执行](reviews/2026-12-20-ren-08-textures.md)、[REN-08 显示补验](reviews/2026-12-20-ren-08-visual.md)、[REN-06 执行](reviews/2026-12-20-ren-06-camera.md)、[RUN-06 执行](reviews/2026-12-20-run-06-frame-pacing.md)、[RUN-06 验证补口](reviews/2026-12-20-run-06-verification-closure.md)、[应用内坐标与指针语义执行](reviews/2026-12-20-application-coordinates.md)、[GEN-04 执行](reviews/2026-12-20-gen-04-contracts.md)、[RED 清理执行](reviews/2026-12-20-red-cleanup.md)。
> [返回文档入口](README.md) · [文档约定](conventions.md) · [问题与状态](issues.md) · [最近计划](plans/2026-12-20-red-cleanup.md)

<a id="position"></a>
## 定位与支持边界

- ACFT 是个人自研的 C++23 游戏引擎原型；当前可演示的业务是 [Sandbox.cpp](../Sandbox/src/Sandbox.cpp) 里的 2D 精灵。默认窗口名与日志名分别由 Sandbox、Logger 设置；项目最初是否为 Minecraft 类游戏没有文档确认。
- **只验收** Windows + MSVC v145 + 默认 `ACFT_RENDER_THREAD`（`ACFT_EVENT_THREAD` 未定义）。其它编译期线程组合仍冻结，不能当作可用配置。
- `ACFT/src/UI/**` 与 `ACFT/src/Maths/**` 源码保留但从 ACFT 工程排除，不承诺可编译。`RenderPipeline`、`FrameBuffer`、`Particle`、`PhysicsComponents` 等未接线/半成品也不属于现有功能。

<a id="build"></a>
## 构建、产物与运行

- [premake5.lua](../premake5.lua) 定义 workspace `ACFT`、配置 `Dist/Release/Debug`、x64、C++23；生成静态库 `ACFT` 与 `Sandbox`。`.sln`、`.vcxproj` 等是 `.gitignore` 中的生成物。
- [build.bat](../build.bat) 只负责生成工程：`call premake5 --cc=msc-v145 vs2022`，随后 `PAUSE`；不负责编译。生成的工程使用 `PlatformToolset v145`。
- 实际构建（本机）：`MSBuild ACFT.sln /t:Rebuild /p:Configuration=Release|Debug /p:Platform=x64 /m`。产物为 `bin/<cfg>-windows-x86_64/ACFT/ACFT.lib` 与 `bin/<cfg>-windows-x86_64/Sandbox/Sandbox.exe`。
- 运行资源按当前工作目录相对查找，通常以 `bin/<cfg>-windows-x86_64/Sandbox` 为 CWD。postbuild 复制 `lib/*.dll`、`resources/imgs`、`resources/shaders`（目录当前为空，basic shader 内嵌在代码中）；**不复制 `data/`**。需要 SavePos/LoadPos 的验证要先准备输出目录的 `data/pos_data.ado`。
- 宏：`ACFT_ENABLE_LOG` 只在 Debug/Release；`ACFT_DEBUG` 只在 Debug。只有 `Config-Thread.ixx` 定义了 `ACFT_RENDER_THREAD`，没有定义 `ACFT_EVENT_THREAD`；因此默认 `IsRenderThreadUsed()==true`、`IsEventThreadUsed()==false`。
- **日志与配置契约（GEN-04）**：Debug/Release 定义 `ACFT_ENABLE_LOG` 并写标准输出；Dist 有意不定义它（Sandbox 是 WindowedApp/无控制台），也没有文件日志。`ACFT_LOG_FATAL` 是 `[[noreturn]]`：有日志时记 `critical` 并 flush（记录器异常也捕获以保证退出），随后始终 `std::exit(EXIT_FAILURE)`；无日志或 logger 为空也退出 1。其它日志函数在 logger 为空时安全忽略，`Logger::Init` 用 `std::call_once` 幂等。GL 通道分为 `ACFT_GL_LOG_INFO` / `ACFT_GL_LOG_WARN` / `ACFT_GL_LOG_ERROR`。Config 的 7 个 setter 返回 bool：锁定前写入返回 true，锁定后返回 false、保持原值并（有日志时）记 warn；`LockConfig` 幂等；无消费者的 `SetTexturePath` / `GetTexturePath` 已删除。
- **FPS 与 UUID（GEN-04）**：`FPSProfiler` 默认关闭，需在 `Engine::Start` 前调用 `Config::UseFPSProfiler(true)`；目前只在默认循环每次 `OnRender` 后调用 `RecordFrame`，有日志构建约每秒记 `Current FPS`（日志诊断，不是 HUD 或固定更新频率），Sandbox 默认不启用。UUID 是进程内非零随机标识，非 RFC 4122、非密码学随机；实现未变。
- **清理后的代码边界（RED-01/02）**：`ACFT/include/ACFTEngine.h` 旧副本、空的 `ACFT/src/Application.cpp`、无消费者的 `Base_glm.ixx` 已删除；[ACFTEngine.h](../ACFT/src/ACFTEngine.h) 仍被 Sandbox include，不能混淆。`Application` 不再提供 `AppExisted` / `s_AppCreated`；`Renderer` 不再有 `SetPrimitive`，`OpenGLRenderer` 没有 `m_CurrentPrimitive`；`Atlas::AddTexture` 只保留 `Image&` 重载。`Reflection.h` 随冻结 Maths（GEN-05）保留；`ScrollCallback`/`SCROLL` 由 EVT-01 使用，`Renderer::CleanRenderer` 仍被清理路径调用；`m_ElementCount` 留在冻结 UI 源码。

<a id="threads"></a>
## 默认线程、启动与关闭

- 主线程：初始化 Logger/Config 后启动 RENDER 线程，等待 `appReady`。默认 Render-only 路径用 `FixedStepAccumulator` 按 **60 Hz 固定步长** 调 `OnUpdate`：步长 16,666,666 ns（`1'000'000'000 / 60` 的整数截断）、`time_step` 恒为 16.666666 ms，`steady_clock` 的 elapsed 进累加器，一次最多补 100 ms（6 步），再 `sleep_for(GetTimeUntilNextStep())` 到下一步；每步后检查 `ShouldClose`。**未做**主线程与渲染线程的硬帧同步/握手，渲染仍由 VSync 节流。窗口的 `ShouldClose` 由主线程读取，`running` 为原子 release/acquire；Event-thread 与无线程分支保持旧实现（冻结）。
- 渲染线程：`InitWindow`（GLFW 窗口、GL 上下文、GLEW、回调；`glfwPollEvents` 在循环中）→ `InitRendererContext`（`Renderer::Init`、`ShaderLib::Init`）→ `InitApp`。`OnRender` 与事件回调都在渲染线程；窗口创建前请求 **OpenGL 4.5 兼容 profile**；`ACFT_ENABLE_LOG` 下本机启动日志报告 `OpenGL Version: 4.6.0 NVIDIA 581.94`。
- 关闭：ESC 由渲染线程事件回调把 `MyApp::m_Running=atomic(false)`；主线程在 `OnUpdate` 推进约 400ms 渐隐协程并 `MarkShouldClose`；主循环退出、置 `running=false`、`JoinThread(RENDER)`，渲染线程 `ReleaseApp` → `ReleaseRenderer` 后主线程再释放 Window，确保 `MyLayer::SavePos` 执行。
- `RUN-05` 是已接受的 S1 架构债：GLFW 窗口/事件/GL 上下文仍在渲染线程，按决策不迁回主线程，只保证本机默认路径的实测结果。
- Syntax 之外不要依赖其它线程配置：Event-only 分支没有 `InitApp`，无线程分支不 `PollEvents`，Event+Render 退出握手也未修（RUN-04 的冻结部分）。

<a id="modules"></a>
## 模块地图

| 区域 | 主要源码 | 当前职责 |
|---|---|---|
| 入口/线程 | [ACFT.cpp](../ACFT/src/ACFT.cpp)、[ACFT.ixx](../ACFT/src/ACFT.ixx)、[Config-Thread.ixx](../ACFT/src/Config/Config-Thread.ixx)、[Thread.ixx](../ACFT/src/Util/Thread.ixx) | `Engine::Start`、阶段信号量、默认启动/清理；线程管理器 |
| 应用与层 | [Application.ixx](../ACFT/src/Application.ixx)、[Layer.ixx](../ACFT/src/Rendering/Layer.ixx)、[Layer.cpp](../ACFT/src/Rendering/Layer.cpp) | App 事件订阅、LayerStack 的更新/渲染/分发；订阅回调捕获裸指针 |
| 配置/日志/计时 | [Config.ixx](../ACFT/src/Config/Config.ixx)、[Log.ixx](../ACFT/src/Log/Log.ixx)、[Timer.ixx](../ACFT/src/Util/Timer.ixx)、[FPSProfiler.ixx](../ACFT/src/Profiler/FPSProfiler.ixx) | 配置 setter 返回值/锁、spdlog 与日志生命周期、计时与显式 opt-in FPS（Sandbox 默认关闭） |
| 事件与输入 | [Event.ixx](../ACFT/src/Event/Event.ixx)、[Event.cpp](../ACFT/src/Event/Event.cpp)、[EventInfo.ixx](../ACFT/src/Event/EventInfo.ixx)、[Input.ixx](../ACFT/src/Controller/Input.ixx) | 事件类型/信息、订阅分发、键鼠枚举与查询 |
| 渲染门面与 GL 后端 | [Renderer.ixx](../ACFT/src/Rendering/Renderer.ixx)、[Renderer.cpp](../ACFT/src/Rendering/Renderer.cpp)、[OpenGLRenderer.ixx](../ACFT/src/Rendering/GLImpls/OpenGLRenderer.ixx)、[OpenGLRenderer.cpp](../ACFT/src/Rendering/GLImpls/OpenGLRenderer.cpp) | 渲染接口、直接绘制、资源缓存；GL 缓冲与着色器包装 |
| 窗口 | [Window.ixx](../ACFT/src/Rendering/Window.ixx)、[Window.cpp](../ACFT/src/Rendering/Window.cpp)、[OpenGLWindow.ixx](../ACFT/src/Rendering/GLImpls/OpenGLWindow.ixx)、[OpenGLWindow.cpp](../ACFT/src/Rendering/GLImpls/OpenGLWindow.cpp) | 窗口抽象、用户区域、GLFW 回调、缓存标准光标、透明度 |
| 资源与几何 | [Image.ixx](../ACFT/src/Rendering/Image.ixx)、[Atlas.ixx](../ACFT/src/Rendering/Atlas.ixx)、[Sprite.ixx](../ACFT/src/Rendering/Sprite.ixx)、[GLTexture.ixx](../ACFT/src/Rendering/GLImpls/GLTexture.ixx)、[Tesselator.ixx](../ACFT/src/Rendering/Tesselator.ixx)、[Vertex.ixx](../ACFT/src/Rendering/Vertex.ixx)、[Camera.ixx](../ACFT/src/Rendering/Camera.ixx)、[Shader.ixx](../ACFT/src/Rendering/Shader.ixx) | 图集/精灵动画、着色器、相机、顶点/图元；当前只有基本路径有验证 |
| 内存/工具 | [Memory.ixx](../ACFT/src/Util/Memory.ixx)、[ObjectPool.ixx](../ACFT/src/Util/ObjectPool.ixx)、[LockfreeQueue.ixx](../ACFT/src/Util/LockfreeQueue.ixx)、[Buffer.ixx](../ACFT/src/Util/Buffer.ixx)、[TemplateHelper](../ACFT/src/Util/TemplateHelper/Type.ixx) | `Ref` 强引用、`Scope` 唯一所有权、`View` 弱引用；事件池/队列等（验证边界见 issues） |
| 序列化/协程 | [Serialization.ixx](../ACFT/src/Serialization/Serialization.ixx)、[DataFormat.cpp](../ACFT/src/Serialization/DataFormat.cpp)、[Codec.ixx](../ACFT/src/Serialization/Codec.ixx)、[Buffer.ixx](../ACFT/src/Util/Buffer.ixx)、[CoTask.ixx](../ACFT/src/Coroutine/CoTask.ixx) | `.ado` 长度前缀裸字节格式及读边界检查；只保留修复后的 `TimestepTask<void>`（Sandbox 渐隐使用） |
| 冻结/草稿 | `ACFT/src/UI/**`、`ACFT/src/Maths/**`、`RenderPipeline.ixx`、`FrameBuffer.ixx`、`Particle.*`、`PhysicsComponents.ixx` | 源码保留；不参与 ACFT 构建或未接线，不作为现有功能 |

`ACFT.ixx` 当前导出（`export import`）：`Base.entt`、`Types`、`Log`、`Input`、`Application`、`Layer`、`Config`、`Event`、`Atlas`、`Renderer`、`Utils`、`Timer`、`FPSProfiler`、`ACFT.Serialization`、`ACFT.CoTask`。

<a id="events"></a>
## 事件与输入

- 内置事件类型 `MOUSE_POS`、`MOUSE_BUTTON`、`KEY`、`WINDOW_RESIZE`、`SCROLL` 在 `Event.ixx` 注册；`Event` 是 `EventManager::m_AllEvents`（静态 `entt::registry`）里的实体，信息作为组件由 `GetInfo<T>()` 取得（返回 `const T*`，可空，调用处须判空）。`AttachInfo` 用 `std::remove_cvref_t` 规范化模板类型，左值与显式模板实参都能保存；`Const()` 后 `AttachInfo` 被拒绝。5 个内置类型都设置了 `Name`（名称与常量同名）；类型注册表与全局事件 registry 都没有额外的跨线程锁，支持配置是单一（render 线程）事件域。
- 实际链路同步：GLFW 的鼠标/键盘/窗口 resize 回调与已注册的 `ScrollCallback` 直接调用 `EventManager::Global().DistributeEvent(...)`；`SCROLL` 同步收到 `ScrollInfo`。可选手动队列已补全（EVT-01）：`QueueEvent` 入队，`PollEvent` 只取队首，`PollEventAndDistribute` 取一条并分发且返回是否分发，`PollAllEventsAndDistribute` 一直分发到空并返回条数，`GetQueuedEventCount` 查询；引擎与 `Application` 不调用它，没有自动泵。空事件/空类型被忽略，带载荷的 `QueueEvent(type, ...)` 先校验类型；排空也会消费回调里新入队的事件。队列只允许在同一事件域线程串行使用（`MEM-07` 的并发回收边界不变），不是跨线程通道。`Renderer::m_EventQueue` 仍用于 resize，`EndScene` 每帧排空队列并只对最新有效 `WindowSizeInfo` 调一次 `glViewport`。`LockfreeQueue` 只在调用方串行访问的前提下使用（`Pop` 立即 retire 节点，无 hazard/epoch），不能作为并发队列。
- 订阅 key 是弱 `View<void>`，回调是 `std::function`；`Subscribe`/`Unsubscribe` 在 `m_Mtx` 内；`DistributeEvent` 在锁内清理已过期 key 并复制 `(View, callback)` 快照，释放锁后逐个 `View::lock()` 调用回调。**回调中可以再次 Subscribe/Unsubscribe/DistributeEvent**；分发开始时已存在的订阅者按快照被调用，之后的变更从下一次分发生效。
- `Application::Create<T>` 与 `LayerStack::Create()` 为全部事件类型注册回调；Application 回调只捕获裸指针、依靠弱 key 防悬垂。`LayerStack::DispatchEvent` 从栈顶向下，调用 `Layer::OnEvent`，遇到 `WillConsume` 停止。
- `KeyInfo.keycode` / `MouseButtonInfo.keycode` 保存 GLFW 原始码；`pressed` 仅在 press 为 true（兼容字段），新增的 `InputAction action` 区分 `release` / `press` / `repeat`（GLFW 回调映射）。Sandbox 的 ESC 与左键释放按 `action == release` 判断。`GetCursorPos` / `IsKeyDown` 是独立查询；`GetCursorPos` 返回应用内坐标（见下条）。
- **应用内坐标与指针（2026-12-20，REN-11 的 DPI 切片）**：每个应用窗口一份内容空间，内容区左上角为原点、+x 向右、+y 向下，1 单位 = 1 个 framebuffer 像素。它不随系统显示缩放放大，也不是 Sandbox 的“世界坐标”。`WindowPosToApplicationPos(x,y,windowWidth,windowHeight,framebufferWidth,framebufferHeight)` 按两轴各自的 framebuffer/window 比例换算，尺寸非正时原样返回；`MousePosInfo`（普通与 customized-border 路径）和 `GetCursorPos` 都返回这种坐标，窗口初始宽高取创建后的实际 framebuffer。`Window::SetCursorCaptured(bool)` / `IsCursorCaptured()` 映射 `GLFW_CURSOR_DISABLED`；捕获时 `GetCursorPos` 是隐藏抓取的无界虚拟位置，连续相减得到与显示缩放无关的相对增量。`OrthographicCamera::AppPosToWorldPos` 接收应用坐标，输出只是该相机的 Sandbox 场景坐标；没有通用世界坐标或子窗口区域接口。

<a id="render"></a>
## 渲染链路

- `Renderer` 单例由 `Renderer::Init`（渲染线程）建立；`SetShader` / `SetCamera` 填充 `m_RenderContext`，`DrawTesselator` 每次绘制前显式校验 shader、camera、VAO、VBO 与 shader cache。Sandbox 的 `MyLayer` 在构造时接线 `ShaderLib::GetBasicShader()` 与正交相机。
- **立即绘制**：`DrawTesselator` 每次调用清空该图元的 VBO，按 Tesselator 的顶点逐个 `VertexBuffer::Submit`；容量不足时先画满当前批、清空再继续；循环结束把剩余批画完并清空。`DrawSprite` 先 `GLTexture::Bind` 纹理，再提交 4 个 `square` 顶点并调用 `DrawTesselator`。因此**纹理与绘制顺序按调用顺序生效**，没有跨调用的延迟 batch，也没有无序 map 遍历造成的乱序。代价是失去跨精灵批处理的性能收益；需要时另立计划。
- **容量**：`defaultPrimitivePerDraw = 1000`。VBO 的最大字节数 = 顶点容量 × `VertexBufferLayout::GetStride()`（当前 Pos+UV 为 20 字节）。除 `triangle_fan` 外顶点容量为 `1000 * VertexCountPerPrimitive(primitive)`；`triangle_fan` 为 `1000 + 2`。EBO 用同一 `1000` 个图元调用 `GenerateByMode<mode>(1000)`，因此 VBO 与 EBO 覆盖同一批容量。
- **图元**：`point→GL_POINTS`、`line→GL_LINES`；`triangle`、`square`、`cube` 与由 `IndexGenerator<TriangleFan>` 编码为三角形列表的 `triangle_fan` 使用 `GL_TRIANGLES`。索引数：非 fan 为 `floor(V / VertexCountPerPrimitive) * IndexCountPerPrimitive`，fan 为 `V >= 3 ? (V-2)*3 : 0`。`InitContext` 初始化六种图元（含此前缺失的 line）。`triangle_fan` 若超过单批 1002 顶点会拆批，后一批从新的扇心开始，不保证跨批连续扇面。
- `BeginScene` 清颜色；`EndScene` 排空 resize 队列、只对最新有效 `WindowSizeInfo` 调一次 `glViewport`，随后 `SwapFrameBuffers`（不再遍历 VAO/VBO 绘制）。`DrawPipeline` 仍属未接线/冻结范围。
- 资源链：`Image`（stb_image；正常加载统一请求 4 通道归一化为 RGBA，源通道非 4 时记 warn）→ `Atlas`（RGBA CPU 拼图；按写入行序分配 V 带：row 0 映射到低 V `0..1/rows`，不再倒序）→ `Sprite::UseAtlas` 取得每帧 `Texture` 句柄并可 `AccumulateTime`（`m_IntervalMs<=0` 或空帧不播放）；`Renderer::MakeTexture` 将图集上传为 `GLTexture` 并缓存。`GLShader` 的 basic shader 内嵌（`#version 420 core`），`ShaderLib` 持强引用；shader 编译/链接状态有检查与 info log，失败返回 0 且不缓存，`u_Texture` 显式绑定到纹理单元 0；`Renderer::CleanRenderer` 调 `ShaderLib::Cleanup` 清空 shader 引用并复位初始化状态。**Vertex 唯一受支持布局是 Pos+UV（20 字节）**；Color/Texture 顶点属性路径已删除，`GetSize()` 按现存组件计算。
- **相机（REN-06）**：`OrthographicCamera::GetVPMatrix(w,h)` 的缩放/旋转已移到视图变换：`ortho(-w/2, w/2, -h/2, h/2) * R(angle) * S(scale) * T(-center)`，`center=(Pos.x+w/2, Pos.y+h/2)`；角度为弧度、正角逆时针，`scale=1` 且 `angle=0` 时与原矩阵一致，`Pos` 仍是可见世界矩形左下角。`AppPosToWorldPos` 是它的逆（含旋转与 `scale≠1` 的中心偏移），customized border 的 user area 与百分比 user area 按与 `SetWindowDrawArea` 相同的整数像素矩形换算（否则按整窗）。`PerspectiveCamera` 可实例化：`OnEvent` 为空，VP 由 `Pos`、yaw/pitch（弧度；yaw=0/pitch=0 朝 -Z、+Y 向上，正 yaw 朝 +X，正 pitch 向上）、垂直 `FOV` 与传入宽高 aspect 构造，near/far 固定 0.1/100，pitch 仅计算时夹到 ±(π/2−0.0001)。`OpenGLRenderer` 记录 `SetWindowDrawArea` 实际设置的视口像素宽高并在 `DrawTesselator` 传给相机（`EndScene` resize 排水同步；未设置前回退窗口宽高）；`AppPosToWorldPos` 仍假设 customized 窗口使用 user-area 视口。本轮已处理 DPI/应用内坐标与指针语义（见上条），未启用深度测试/剔除/MSAA；快速 resize 的帧级体验仍未完整验证。`RenderPipeline`、`FrameBuffer`、FBO 存储等仍是半成品/冻结（见 [issues.md](issues.md)）。

<a id="memory"></a>
## 内存与所有权

- `Scope<T>` 唯一所有权；`Ref<T>` 强引用（控制块 refs/weak_refs 原子计数，`MakeRef`/`AllocateMakeRef` 合并分配）；`View<T>` 弱引用，`lock()` 用控制块 CAS 原子检查存活并加引用，过期返回空 `Ref`。一次性验证在 Debug/Release 均为 153 checks / 0 failures（见[执行记录](reviews/2026-12-19-execution.md#decision-4)）；不构成并发使用所有 API 的保证。
- 主要所有者：`Engine::s_App` 持 Application，`Engine::s_Window` 持 Window；`LayerStack` 持 Layer；`MyLayer` 持自己的 `Ref<Window>`、`Ref<Renderer>`、相机与 Sprite；`Renderer` 持 Window、`m_RenderContext` 的相机/shader 及 GL 资源缓存；`ShaderLib` 持 Shader；事件订阅 key 为弱 View。
- `ObjectPool`（事件池 1000 槽）、`LockfreeQueue`、`VectorRef`、`Buffer` 保留。`ObjectPool` 的地址边界、回退块与重复释放已收口（MEM-06，见[工具边界收口执行快照](reviews/2026-12-20-util-boundaries.md#summary)）；`LockfreeQueue` 只保留 `Ref<T>` 的串行用法，删除了 `Emplace`/Scope 分支，并发回收/ABA 仍未修（MEM-07）。其余见 [issues.md](issues.md)。
- `Types.ixx` 的指针辅助契约已修（MEM-05）：`Is_View` / `Is_Ref_Or_Scope` 用 `value_type`，`PtrWrapperTraits::ele_type` 是元素类型；`GetRawPtr(Ref/Scope)` 返回 `get()`，对 View 短暂 lock 后返回借用指针（过期或空为 nullptr），`ViewEqual` 使用 `View::operator==`；`RefCast` / `ScopeCast` 只接受静态可转换的上转。`Scope<U>` 友元使 `ScopeCast` 的转换移动构造可访问 peer 的 `m_Obj`。
- `Timer.ixx` 不再引用 `std::_Is_ratio_v`，`Duration_Convertible` 用公开的 `RatioPeriod`（`type`/`num`/`den`）；`ScopedTimer` 使用 `steady_clock`、`std::move` 回调，空 `std::function` 在析构时安全跳过。`UUID` 构造在互斥锁内取 128 位随机数（两个 `mt19937_64` 输出，零值重试），移动会清空两字段；它仍非 RFC 4122/密码学随机，并发测试只证明功能唯一性而非 TSAN 通过（GEN-01/GEN-02 见[工具契约收尾执行快照](reviews/2026-12-20-utility-contracts.md#summary)）。

<a id="serialization"></a>
## 序列化与存档

- `.ado` 记录格式仍为 `[size_t len][bytes]`（本机 64 位为 8 字节长度头），无魔数/版本/校验/记录数；`PLAIN_CODEC<T>` 直接写 `sizeof(T)` 原始字节，只适用于同 ABI、无 padding 的 trivially-copyable POD（当前 `Pos` 为两个 float）。没有升级格式。
- `ObjDataFile::Open` 在目录/文件创建或打开失败时返回 `nullptr`（对象仍有 `IsOpen()`）；`ReadObj` 校验完整长度头、文件剩余字节、`streamsize` 上限与短读，失败记日志返回 `nullptr`；`WriteObj` 检查流/buffer 有效性；`Clear` 关闭旧流、清状态、以 trunc 重新打开并定位 0。`IsReadable` 要求流已打开且非 bad 后 `peek()!=EOF`；命中 EOF 时在返回 false 前恢复查询前的 `rdstate()`，因此 `peek` 的 `eofbit` 不会阻塞同一对象随后 `Serialize`，原有 `failbit`/`badbit` 不清除（**SER-02 已修**，见[SER-02 修复执行快照](reviews/2026-12-20-ser-02.md#summary)）。
- `Buffer` 用字节偏移 + `std::memcpy` 读写，禁 copy/move；`ReadRaw` 越界设置 sticky `HasReadError`、游标不动并返回 `T{}`；`Deserialize` 在文件为空、`ReadObj` 返回空或 `HasReadError` 时返回空 `DataProvider`，因此调用方的 `.Or(default)` 生效。`Serialize` 对 null 文件或空编码结果记日志并返回。Sandbox 的 `LoadPos`/`SavePos` 使用这套 `PLAIN_CODEC<Pos>` 路径。

<a id="sandbox"></a>
## Sandbox 端到端

`MyApp` 在 `Init` 中建立 `LayerStack` 并压入 `MyLayer`。`MyLayer` 加载六张 `enemy_left_*.png` 为 6×1 图集，`m_Sprite` 设 80ms、150×150 绘制；启用 VSync/Blend/浅蓝清屏和正交相机（scale=1）。`MyApp::OnEvent` 在 ESC 释放时置原子 `m_Running=false`；`OnUpdate` 锁 `m_SpriteMtx` 推进动画并驱动约 400ms 的渐隐协程（完成后 `MarkShouldClose`）。`OnEvent` 的左键释放用 `GetCursorPos` 的应用内坐标经 `AppPosToWorldPos` 更新 `m_SpritePos`；鼠标 y≤80（应用坐标）设置手形光标，离开恢复。`MyLayer::~MyLayer` 调 `SavePos`，`LoadPos`/`SavePos` 用 `PLAIN_CODEC<Pos>` 读写当前 CWD 的 `data/pos_data.ado`（16 字节）。

<a id="verification"></a>
## 验证入口

- 原整理轮：构建、默认 Sandbox 的启动/六帧/点击/ESC/保存恢复、Ref/Scope/View 验证见[执行记录](reviews/2026-12-19-execution.md#verification)，原文冻结见[审阅快照](reviews/2026-12-19.md)。
- 本轮（2026-12-19 后续）：文档拆分、build.bat、EVT-02/REN-02/REN-03 的修改与自测、复验边界见[后续执行快照](reviews/2026-12-19-followup.md#summary)。
- 真实系统鼠标复验（阶段 3 后的左键点击、顶部 80px 手形光标、保存/重启）已由[鼠标复验补记](reviews/2026-12-19-mouse.md#summary)确认通过；其余未验证边界与全部未修项见 [issues.md](issues.md#unverified)。不要把未验证项当作通过。
- 2026-12-20 批次：REN-05（shader）、REN-07（Vertex 布局）、RUN-07（退出期引用）的修改、自测与最终 clean Rebuild 见[渲染健壮性执行快照](reviews/2026-12-20-render-robustness.md#summary)。
- 2026-12-20 事件批次：EVT-04（事件信息 API）与 EVT-05（`InputAction`）的修改、自测与最终回归见[事件信息与输入语义执行快照](reviews/2026-12-20-event-api.md#summary)。
- 2026-12-20 序列化批次：SER-01（`.ado` 读边界、`Buffer`、`Deserialize` 失败回退）的修改、自测与最终回归见[序列化与缓冲区安全执行快照](reviews/2026-12-20-serialization.md#summary)。
- 2026-12-20 验证收口：临时 MSVC ASan Release / Debug 4,076 checks、普通 Release `--scale=200` 19.35 秒高频回归、受控越界探针与复原后 clean Rebuild 见[验证收口执行快照](reviews/2026-12-20-verification.md#summary)；不改生产代码。
- 2026-12-20 SER-02 修复：`IsReadable` 在 EOF 查询后恢复流状态、新增 16 条断言（全套 4,092 checks）与最终 clean Rebuild 见[SER-02 修复执行快照](reviews/2026-12-20-ser-02.md#summary)。
- 2026-12-20 工具边界收口：MEM-06 的 ObjectPool 边界修复、MEM-07/EVT-03 的无选型清理与事件名（4,097 checks、ASan Release、最终 clean Rebuild）见[工具边界收口执行快照](reviews/2026-12-20-util-boundaries.md#summary)。
- 2026-12-20 EVT-01：同步默认不变，补全可选事件队列、恢复 `ScrollCallback`、resize 队列每帧排空取最新（4,115 checks、实窗 scroll/resize 探针、ASan Release、最终 clean Rebuild）见[EVT-01 执行快照](reviews/2026-12-20-evt-01.md#summary)。
- 2026-12-20 工具契约收尾：MEM-05 指针辅助、GEN-01 Timer/ScopedTimer 与 MathHelper include、GEN-02 线程安全 UUID（4,135 checks、20 条新增、ASan Release、最终 clean Rebuild）见[工具契约收尾执行快照](reviews/2026-12-20-utility-contracts.md#summary)。
- 2026-12-20 REN-08：`Atlas` 多行 UV 改为按行写入顺序、`Image` 统一请求 4 通道 RGBA 并对非 RGBA 源记 warn（4,143 checks、2×2 Atlas 回归、ASan Release、最终 clean Rebuild）见[REN-08 执行快照](reviews/2026-12-20-ren-08-textures.md#summary)。
- 2026-12-20 REN-08 显示补验：真实窗口画 2×2、3 通道 PPM 图集，CUA 截图四色 bbox/中心像素与象限一致，4 条转换 warn；复原后 Release/Debug clean Rebuild 与默认截图未变，见[REN-08 显示补验](reviews/2026-12-20-ren-08-visual.md#summary)。
- 2026-12-20 REN-06：正交相机世界空间旋转/缩放与 `AppPosToWorldPos`（REN-06 时名 `WindowPosToWorldPos`）逆、`PerspectiveCamera`、视口尺寸来源（4,166 checks、23 条新增、+90° 实窗旋转 bbox 与系统鼠标中心点击、ASan Release、最终 clean Rebuild）见[REN-06 执行快照](reviews/2026-12-20-ren-06-camera.md#summary)。
- 2026-12-20 RUN-06：`FixedStepAccumulator` 与默认主线程 60 Hz 固定步长（11 条新增 checks、4,177 总数；实窗 234 次 update 平均 16.663 ms、`time_step` 恒为 16.666666 ms；ASan Release、最终 clean Rebuild）见[RUN-06 执行快照](reviews/2026-12-20-run-06-frame-pacing.md#summary)。
- 2026-12-20 RUN-06 验证补口：不改生产代码，补跑 ASan Debug（4,177 checks）与 Release `--scale=10` / `--scale=200`（40,177 / 800,177 checks），均 0 failure；复原后 clean Rebuild 与默认 Sandbox 回归通过，并保留 `sleep_for` 等待策略，见[验证补口执行快照](reviews/2026-12-20-run-06-verification-closure.md#summary)。
- 2026-12-20 应用内坐标与指针语义：`ApplicationPosition` / `WindowPosToApplicationPos` / `GetCursorPos` / `MousePosInfo` 统一为应用内坐标，`SetCursorCaptured` / `IsCursorCaptured` 提供 GLFW 虚拟位置实现；6 条新 checks（4,183 总数）、Release / Debug / ASan Release、Release `--scale=10` / `200` 与 200% 实窗未捕获/捕获探针见[应用内坐标与指针语义执行快照](reviews/2026-12-20-application-coordinates.md#summary)。
- 2026-12-20 GEN-04：`ACFT_LOG_FATAL` 变为不可返回（有日志 critical+flush，所有构建 exit 1），`Logger::Init` 幂等与非致命空 logger 安全、GL 日志分级、Config setter 返回 bool、FPS/UUID 口径收口；18 条新 checks（4,201 总数）、ASan Release、Release `--scale=10/200`、Release / Debug / Dist clean Rebuild 与默认/Dist 实窗回归见[GEN-04 执行快照](reviews/2026-12-20-gen-04-contracts.md#summary)。
- 2026-12-20 RED-01/02 清理：删除 3 个死文件及 `AppExisted`/`SetPrimitive`/`Atlas::AddTexture(Image&&)` 等无引用 API；不新增 checks，既有 4,201 checks、ASan Release、Release `--scale=10/200`、Release / Debug / Dist clean Rebuild 与默认实窗回归通过，见[RED 清理执行快照](reviews/2026-12-20-red-cleanup.md#summary)。
