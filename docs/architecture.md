# ACFT 架构与运行事实

> 类型：常驻 · 事实 ｜ 最近核对：`render_dev` @ `8852c22`，2026-12-20（Asia/Shanghai）
> 范围：Windows + MSVC v145 + C++23 命名模块，默认 `ACFT_RENDER_THREAD`（Render-only）路径。
> [返回文档入口](README.md) · [文档约定](conventions.md) · [问题与状态](issues.md) · [全部记录](README.md#records)

<a id="overview"></a>
## 一分钟版本

ACFT 是个人自研的 C++23 游戏引擎原型；当前可演示的业务是 Sandbox 的 2D 精灵。验收范围只有 Windows + MSVC v145 + 默认 Render-only 配置。

- **启动到一帧**：主线程启动 RENDER 线程并等它就绪；渲染线程建窗口、OpenGL 上下文，初始化渲染器与应用。之后主线程按 60 Hz 调 `OnUpdate`，渲染线程收 GLFW 事件并 `OnRender`。
- **事件**：默认同步分发；另有一套事件队列，需要调用方手动驱动，不是跨线程通道。
- **绘制**：`MyApp::OnRender → LayerStack::OnRender → MyLayer::OnRender → Renderer → OpenGLRenderer → GL`。按调用顺序立即绘制；顶点只有 Pos+UV，图像统一 RGBA，纹理来自图集，相机是正交投影。
- **基础层**：`Ref`（强引用）/ `Scope`（唯一所有权）/ `View`（弱引用）、对象池、队列、Buffer；事件由 `EventManager` 分发，输入另有查询 API。
- **存档**：Sandbox 只保存 `Pos` 到当前目录的 `data/pos_data.ado`（16 字节），格式为 `[size_t len][bytes]`。
- **不算现有功能**：UI、Maths 冻结；RenderPipeline、FBO、Particle、Physics 未接线；Event-only 等其它线程配置不可用。

**图 1 · 默认路径总览**（从上到下读；括号里是所在线程）

```text
① 启动
   主线程：Logger / Config → 启动 RENDER 线程 → 等待 appReady
   渲染线程：InitWindow → InitRendererContext → InitApp → 发出 appReady
              （GLFW 窗口、GL 4.5 兼容上下文、GLEW、回调）

② 每帧（两条线程并发，没有硬帧同步）
   主线程：OnUpdate（60 Hz 固定步长）
            → 每步检查 ShouldClose
   渲染线程：glfwPollEvents → GLFW 回调 → EventManager
             → Application / LayerStack → MyLayer.OnEvent
            OnRender → MyApp.OnRender → LayerStack.OnRender
             → MyLayer.OnRender → Renderer → OpenGLRenderer → GL

③ 退出（ShouldClose 之后）
   主线程：Join RENDER → 释放 Window
   渲染线程：ReleaseApp → ReleaseRenderer（SavePos 在释放 App 时执行）

资源：Image → Atlas → Sprite；Camera / ShaderLib / Tesselator → Renderer → DrawSprite → GL
事件：默认同步分发；另有可选队列，由调用方手动驱动，不是跨线程通道
边界：默认 Render-only 路径；Event-only、Event+Render、无线程分支未验收
```

## 目录

- [一分钟版本](#overview)
- [定位与支持边界](#position)
- [构建、产物与运行](#build)
- [默认线程、启动与关闭](#threads)
- [模块地图](#modules)
- [事件与输入](#events)
- [渲染链路](#render)
- [内存与所有权](#memory)
- [序列化与存档](#serialization)
- [Sandbox 端到端](#sandbox)
- [验证入口](#verification)

<a id="position"></a>
## 定位与支持边界

- ACFT 是个人自研的 C++23 游戏引擎原型；当前可演示的业务是 [Sandbox.cpp](../Sandbox/src/Sandbox.cpp) 中的 2D 精灵。默认窗口名与日志名分别由 Sandbox、Logger 设置。
- **只验收** Windows + MSVC v145 + 默认 `ACFT_RENDER_THREAD`（`ACFT_EVENT_THREAD` 未定义）。其它编译期线程组合仍冻结，不能当作可用配置。
- `ACFT/src/UI/**` 与 `ACFT/src/Maths/**` 源码保留，但从 ACFT 工程排除，不承诺可编译。`RenderPipeline`、`FrameBuffer`、`Particle`、`PhysicsComponents` 等未接线或半成品不属于现有功能。

<a id="build"></a>
## 构建、产物与运行

**工程与构建**

- [premake5.lua](../premake5.lua) 定义 workspace `ACFT`、配置 `Dist/Release/Debug`、x64、C++23，生成静态库 `ACFT` 与 `Sandbox`。`.sln`、`.vcxproj` 是生成物，已被忽略。
- [build.bat](../build.bat) 只生成工程：`call premake5 --cc=msc-v145 vs2022`，随后 `PAUSE`；它不负责编译。
- 实际构建（本机）：`MSBuild ACFT.sln /t:Rebuild /p:Configuration=Release|Debug /p:Platform=x64 /m`。产物为 `bin/<cfg>-windows-x86_64/ACFT/ACFT.lib` 与 `.../Sandbox/Sandbox.exe`。
- 运行资源按当前工作目录相对查找，通常以 `bin/<cfg>-windows-x86_64/Sandbox` 为 CWD。postbuild 会复制 `lib/*.dll`、`resources/imgs`、`resources/shaders`，**不复制 `data/`**。
- 存档目录不需要手工准备：`ObjDataFile::Open` 在父目录不存在时自动创建目录，文件不存在时先创建空文件。首次 `LoadPos` 读到空文件后用默认位置 (200, 200)，退出时 `SavePos` 写入 `data/pos_data.ado`（16 字节），下次启动自动读回。
- 宏：`ACFT_ENABLE_LOG` 只在 Debug/Release 定义，`ACFT_DEBUG` 只在 Debug 定义；默认定义 `ACFT_RENDER_THREAD`，未定义 `ACFT_EVENT_THREAD`。

**日志、配置与诊断**

- 日志：Debug/Release 写标准输出；Dist 有意不定义 `ACFT_ENABLE_LOG`（窗口程序、无控制台），也没有文件日志。`ACFT_LOG_FATAL` 不可返回：有日志时记 `critical` 并 flush，所有构建最终 exit 1。`Logger::Init` 幂等；logger 为空时非致命日志安全忽略。GL 日志分 info / warn / error 三级。
- 配置：7 个 setter 返回 `bool`。锁定前写入成功返回 true；`LockConfig` 之后返回 false、保持原值并记 warn。`LockConfig` 幂等；无消费者的 texture path API 已删除。
- FPS：`FPSProfiler` 默认关闭，需在 `Engine::Start` 前调用 `Config::UseFPSProfiler(true)`；它是日志诊断，不是 HUD，也不改变更新频率。Sandbox 默认不启用。
- UUID：进程内非零随机标识，非 RFC 4122、非密码学随机。

<a id="threads"></a>
## 默认线程、启动与关闭

1. 主线程初始化 Logger/Config，启动 RENDER 线程，等待 `appReady`。
2. 渲染线程依次 `InitWindow`（GLFW 窗口、OpenGL 4.5 兼容上下文、GLEW、回调）→ `InitRendererContext`（`Renderer::Init`、`ShaderLib::Init`）→ `InitApp`。`OnRender` 与事件回调都在渲染线程；循环里调用 `glfwPollEvents`。
3. 主线程按 **60 Hz 固定步长**调用 `OnUpdate`：步长 16,666,666 ns（`1'000'000'000 / 60` 的整数截断），`time_step` 恒为 16.666666 ms。`steady_clock` 的 elapsed 进入 `FixedStepAccumulator`，一次最多补 100 ms（6 步），再 `sleep_for` 等到下一步；每步后检查 `ShouldClose`。
4. 关闭：ESC 回调把 `MyApp::m_Running` 置 false → 主线程推进约 400 ms 的渐隐协程并 `MarkShouldClose` → 主循环退出 → `JoinThread(RENDER)` → 渲染线程 `ReleaseApp` → `ReleaseRenderer` → 主线程释放 Window。`MyLayer::SavePos` 在这条路径中执行。

**边界**：主线程与渲染线程之间没有硬帧同步，渲染由 VSync 节流。`RUN-05` 是已接受的 S1 架构债：GLFW 窗口/事件/GL 上下文仍在渲染线程。Event-only、Event+Render、无线程分支保持旧实现，未验收。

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

**事件模型**

- 内置事件类型：`MOUSE_POS`、`MOUSE_BUTTON`、`KEY`、`WINDOW_RESIZE`、`SCROLL`，五个类型都设置了 `Name`。
- `Event` 是 `EventManager::m_AllEvents`（静态 `entt::registry`）里的实体，信息作为组件保存，用 `GetInfo<T>()` 读取，返回可为空的 `const T*`。`AttachInfo` 对左值和显式模板实参都按去 cvref 的类型保存；`Const()` 之后不能再附加信息。
- 事件类型注册表与全局 registry 没有跨线程锁，支持范围是单一（render 线程）事件域。

**分发与队列**

- 默认同步：GLFW 的鼠标、键盘、resize 回调与 `ScrollCallback` 直接 `DistributeEvent`；`SCROLL` 同步收到 `ScrollInfo`。
- 另有可选手动队列：`QueueEvent` 入队；`PollEvent` 取队首；`PollEventAndDistribute` 取一条并分发；`PollAllEventsAndDistribute` 排空并返回条数；`GetQueuedEventCount` 查询。引擎与 `Application` 不调用这份队列，没有自动泵。只允许在同一事件域线程串行使用，不是跨线程通道。
- `Renderer::m_EventQueue` 仍用于 resize：`EndScene` 每帧排空，只对最新有效的 `WindowSizeInfo` 调一次 `glViewport`。`LockfreeQueue` 只在调用方串行的前提下使用。
- 订阅 key 是弱 `View<void>`，回调是 `std::function`。`Subscribe` / `Unsubscribe` 在锁内；`DistributeEvent` 在锁内清理过期 key 并复制订阅快照，锁外调用回调。回调内可以再次 Subscribe / Unsubscribe / DistributeEvent；改动从下一次分发生效。
- `Application::Create<T>` 与 `LayerStack::Create()` 为全部事件类型注册回调。Application 的回调只捕获裸指针，靠弱 key 防悬垂；`LayerStack::DispatchEvent` 从栈顶向下调用 `Layer::OnEvent`，遇到 `WillConsume` 停止。

**输入与坐标**

- `KeyInfo.keycode` / `MouseButtonInfo.keycode` 是 GLFW 原始码。`pressed` 仅 press 为 true；`InputAction action` 区分 release / press / repeat，Sandbox 的 ESC 与左键释放按 `action == release` 判断。`GetCursorPos` / `IsKeyDown` 是独立查询。
- **应用内坐标**：内容区左上角为原点，+x 向右、+y 向下，1 单位 = 1 个 framebuffer 像素，不随系统显示缩放。`WindowPosToApplicationPos(...)` 按两轴各自比例换算；`MousePosInfo` 与 `GetCursorPos` 都返回这种坐标。
- `Window::SetCursorCaptured(bool)` / `IsCursorCaptured()` 映射 GLFW 光标隐藏抓取模式。捕获时 `GetCursorPos` 是隐藏抓取的无界虚拟位置，连续相减可得与显示缩放无关的相对增量。`OrthographicCamera::AppPosToWorldPos` 只是该相机的场景反算，不是通用世界坐标服务。

<a id="render"></a>
## 渲染链路

**一次绘制**

- `Renderer::Init`（渲染线程）建立单例；`SetShader` / `SetCamera` 填充 `m_RenderContext`。`DrawTesselator` 每次绘制前校验 shader、camera、VAO、VBO 与 shader cache。
- **立即绘制**：`DrawTesselator` 每次清空该图元的 VBO，按 Tesselator 的顶点逐一 submit；容量不足时先画满、清空再继续，结束时画完剩余批。`DrawSprite` 先绑定纹理，再提交 4 个 `square` 顶点。因此纹理和绘制顺序就是调用顺序，没有跨调用的延迟批处理；代价是没有跨精灵批处理的性能收益。
- **容量与图元**：默认每批 `defaultPrimitivePerDraw = 1000` 个图元；VBO 容量按顶点数 × stride（Pos+UV 为 20 字节）计算，EBO 同容量。`point→GL_POINTS`、`line→GL_LINES`；`triangle`、`square`、`cube`、`triangle_fan` 用 `GL_TRIANGLES`。`triangle_fan` 单批最多 1002 顶点，跨批不保证连续扇面。
- `BeginScene` 清颜色；`EndScene` 排空 resize 队列（只应用最新有效尺寸）、`SwapFrameBuffers`。`DrawPipeline` 仍属未接线/冻结范围。

**资源与相机**

- 资源链：`Image`（stb_image 加载，统一转 RGBA；源通道不是 4 时记 warn）→ `Atlas`（RGBA CPU 拼图，V 带按写入行序）→ `Sprite`（每帧一个 `Texture` 句柄，`AccumulateTime` 换帧）→ `Renderer::MakeTexture`（上传并缓存 `GLTexture`）。
- 唯一支持的顶点布局是 Pos+UV（20 字节）。basic shader 内嵌（`#version 420 core`），`ShaderLib` 持强引用；编译/链接失败会记日志、返回 0 且不缓存；`u_Texture` 显式绑定到纹理单元 0；`Renderer::CleanRenderer` 调用 `ShaderLib::Cleanup`。
- 正交相机：`GetVPMatrix(w,h)` 的缩放和旋转在视图变换中，`VP = ortho(...) * R(angle) * S(scale) * T(-center)`；角度为弧度，正角逆时针；`Pos` 仍是可见世界矩形左下角；`AppPosToWorldPos` 是同一 VP 的逆。`PerspectiveCamera` 可按位置、yaw/pitch（弧度）、垂直 FOV 和传入宽高比构造；near/far 固定 0.1/100；pitch 只在计算时夹紧；`scale` 仍须非零。
- 视口用 `SetWindowDrawArea` 实际设置的像素宽高，并在 resize 排水时同步（未设置前回退窗口宽高）。未启用深度测试、剔除、MSAA；快速 resize 的帧级体验尚未完整验证。

精确约定与验证见 [REN-06 执行快照](reviews/2026-12-20-ren-06-camera.md#summary)、[REN-08 执行快照](reviews/2026-12-20-ren-08-textures.md#summary)、[RUN-06 执行快照](reviews/2026-12-20-run-06-frame-pacing.md#summary)。

<a id="memory"></a>
## 内存与所有权

- `Scope<T>` 唯一所有权；`Ref<T>` 强引用（控制块 refs / weak_refs 原子计数，`MakeRef` / `AllocateMakeRef` 合并分配）；`View<T>` 弱引用，`lock()` 用控制块 CAS 临时加强引用，过期返回空。
- 主要所有者：`Engine::s_App` 持 Application，`Engine::s_Window` 持 Window；`LayerStack` 持 Layer；`MyLayer` 持自己的 Window / Renderer 引用、相机与 Sprite；`Renderer` 持 Window、渲染上下文与 GL 资源缓存；`ShaderLib` 持 Shader。事件订阅 key 为弱 `View`。
- 事件池使用 `ObjectPool`（1000 槽）；队列是 `LockfreeQueue`；另有 `VectorRef`、`Buffer`。`ObjectPool` 的地址边界、回退块与重复释放已收口；`LockfreeQueue` 只支持调用方串行的 `Ref<T>` 用法，没有 hazard/epoch，不能当并发队列。`VectorRef` 随 RenderPipeline 冻结。
- 指针辅助（`GetRawPtr`、`RefCast` 等）、Timer 与 UUID 的当前契约见[工具契约收尾快照](reviews/2026-12-20-utility-contracts.md#summary)。

<a id="serialization"></a>
## 序列化与存档

- `.ado` 记录格式是 `[size_t len][bytes]`（本机 64 位为 8 字节长度头），没有魔数、版本、校验或记录数。`PLAIN_CODEC<T>` 直接写 `sizeof(T)` 原始字节，只适用于同 ABI、无 padding 的 trivially-copyable POD（当前 `Pos` 为两个 float）。
- 读路径校验长度头、剩余字节、`streamsize` 上限与短读，失败记日志并返回空。`ObjDataFile::Open` 失败返回 `nullptr`；`Buffer::ReadRaw` 越界时置 sticky `HasReadError`、游标不动、返回 `T{}`；`Deserialize` 在空文件、读失败或解码失败时返回空 `DataProvider`，让 `.Or(default)` 生效。
- `IsReadable()` 在 `peek()` 前保存、返回前恢复流状态（只撤销这次 `peek()` 新增的 `eofbit`），不会阻塞同一对象随后的 `Serialize`。`Clear` 关闭旧流并用截断方式重开。
- Sandbox 的 `LoadPos` / `SavePos` 使用 `PLAIN_CODEC<Pos>`，读写当前 CWD 的 `data/pos_data.ado`（16 字节）。

<a id="sandbox"></a>
## Sandbox 端到端

1. `MyApp::Init` 建立 `LayerStack` 并压入 `MyLayer`；`MyLayer` 把六张 `enemy_left_*.png` 载入 6×1 图集，设 80 ms 换帧、150×150 绘制，启用 VSync、Blend、浅蓝清屏与正交相机（scale=1）。
2. 渲染线程每帧 `OnRender`：`LayerStack::OnRender` → `MyLayer::OnRender` → `DrawSprite`。
3. 输入：ESC 释放时置 `m_Running=false`；主线程 `OnUpdate` 推进约 400 ms 渐隐协程，结束后 `MarkShouldClose`。左键释放时把 `GetCursorPos()` 的应用内坐标经 `AppPosToWorldPos` 写入 `m_SpritePos`；鼠标 y≤80（应用坐标）时设手形光标，离开恢复。
4. 退出时 `MyLayer::~MyLayer` 调 `SavePos`；下次启动 `LoadPos` 读回位置。

<a id="verification"></a>
## 验证入口

最新一轮是 [RED-01/02 残留清理](reviews/2026-12-20-red-cleanup.md#summary)：沿用 4,201-check 的临时 selftest，Release / Debug / ASan Release 与 Release `--scale=10/200` 全部 0 failure；Release / Debug / Dist clean Rebuild 0 error / 0 warning；默认 Release 实窗截图、Escape、16 字节存档 hash 稳定。

- 所有批次的日期、计划与执行快照：[README 的全部记录](README.md#records)。
- 当前仍未验证的边界：[issues.md](issues.md#unverified)；不要把它们当作通过。
- 复现命令、探针数字、日志与限制保留在各批快照里，本页不复述。
