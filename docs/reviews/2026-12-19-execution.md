# ACFT 整理执行记录 — 2026-12-19

> 类型：快照 · 执行记录 ｜ 依据：`render_dev` @ `6ce6db6` 加 2026-12-19 未提交工作树 ｜ 日期：2026-12-19（Asia/Shanghai）
> 范围：执行[决策补记](2026-12-19-decisions.md)第 1～4 项，以及[审阅方案](2026-12-19.md#plan)阶段 1～3 的已做部分；不含实际文档拆分。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [原审阅快照](2026-12-19.md) · [决策补记](2026-12-19-decisions.md) · [文档拆分方案](2026-12-19-doc-split.md)

<a id="summary"></a>
## 结论摘要

- **编译恢复**：本机 VS 18（v145）下 clean Rebuild 的 Release 与 Debug 均退出码 0、0 error / 0 warning，产出 `ACFT.lib` 与 `Sandbox.exe`。
- **默认运行路径已跑通**：Release Sandbox 启动正常；六帧精灵动画循环；真实鼠标点击后精灵位置更新；ESC 后退出，`data/pos_data.ado` 写入，重启后恢复到上次位置；过程无崩溃、无错误日志。
- **决策第 1～4 项**：第 1、2 项已执行；第 3 项按确认保持线程模型不变并保留 RUN-05 架构债；第 4 项的一次性程序 Debug/Release 各跑一次，均为 **153 checks / 0 failures**，运行后已移除。
- **阶段 3 资源层**：完成 `Image`/`Atlas`/`Sprite`、GL 资源移动与析构、`GLShader` 析构、光标缓存等条目；未做项列在[剩余边界](#remaining)。
- **第 5 项**：已在前四项完成后启动，只形成[文档拆分方案](2026-12-19-doc-split.md)（未执行）；没有新建 `architecture.md`、`issues.md`、`plan.md`，也没有实际拆分文档。
- **没有提交 Git**：所有源码、构建描述和文档改动仍在工作树中；原 `D ACFT/src/Reflection.hpp` 删除保持不变。

<a id="baseline"></a>
## 基线与工具

- 分支 `render_dev`，HEAD `6ce6db6`（2025-10-04，“Temporary commit.”）；本轮在此基础上改动工作树，未 commit。
- 构建工具：VS Community 2026 18.12.12412.261，MSBuild / MSVC **v145**（14.52.37025），`premake5.exe` 5.0.0-beta6。
- 工程生成：`.\premake5.exe --cc=msc-v145 vs2022`。生成的 `.sln` / `.vcxproj` 仍在 `.gitignore` 中，不纳入提交。未改 `build.bat`；它仍只调用默认的 `premake5 vs2022`，在本机需显式带 `--cc=msc-v145` 才能生成 v145 工程。
- 验收范围仍为默认 `ACFT_RENDER_THREAD` 配置（Windows + MSVC + Render-only）；其它线程组合、Dist 和 UI/Maths 未纳入。

<a id="stage-1"></a>
## 阶段 1：恢复编译

- **UI/Maths 冻结（决策 1）**：在 [premake5.lua](../../premake5.lua) 的 ACFT `files` 后用 `removefiles` 排除 `ACFT/src/UI/**` 与 `ACFT/src/Maths/**`。源码未删除、未移动、未修改；重新生成的 ACFT 工程中已无这两个目录的文件。
- **无消费者代码删除（决策 2）**：删除 `ACFT/src/Coroutine/CoGenerator.ixx`、`ACFT/src/Util/Optional.ixx`、`ACFT/src/Util/TypeInfo.ixx`、`ACFT/src/Util/TemplateHelper/MetaGen.ixx`、`ACFT/src/Util/TemplateHelper/Storage.ixx`、`ACFT/src/Util/TemplateHelper/TemplateHelper.ixx`；同时从 `ACFT.CoTask` 中删除 `Task<T>` 与泛型 `TimestepTask<T>`。保留 `TemplateHelper.Type`、`TemplateHelper.Variant`。
- **COR-01 的 `TimestepTask<void>`**：在 [CoTask.ixx](../../ACFT/src/Coroutine/CoTask.ixx) 中只保留 `TimestepTask<void>`；改为 move-only；`operator()` 在空/已完成的 handle 上是 no-op；`operator bool` 仅在仍可恢复时为 true；析构总是销毁有效 frame；`final_suspend` 使用 `suspend_always`，由 owner 恰好销毁一次。
- **模板基础（BLD-06）**：在 [Type.ixx](../../ACFT/src/Util/TemplateHelper/Type.ixx) 中让 `SpecializationOf` 去掉 cvref，并把 `_SamePrimary` 的右侧改为 `T2<Args2...>`；另去掉 `Complex<T>` 偏特化上的 `export`（C7760）。
- **迁移残留（BLD-04/05）**：[OpenGLWindow.ixx](../../ACFT/src/Rendering/GLImpls/OpenGLWindow.ixx) 删除不存在的 `ACFT.EnhancingFuncs` 导入；[OpenGLRenderer.cpp](../../ACFT/src/Rendering/GLImpls/OpenGLRenderer.cpp) 改用 `TemplateHelper.Variant`（`Value` / `ValueOr` / `IsType`）。在 `DrawTesselator` 中补上 shader 或 camera 未设置、以及 shader 不在缓存时记录错误并返回的保护（REN-01 的防硬崩部分），由 `MyLayer` 显式接线（见阶段 2）。
- **公共导出（BLD-07）**：[ACFT.ixx](../../ACFT/src/ACFT.ixx) 增加 `export import Event;`。
- **新增构建修复（原审阅未列出）**：MSVC v145 在导入含 entt 声明的模块时，会让导入方实例化 entt 模板并找不到其内部运算符（`mixin.hpp(125): C2678`）。把 [Event.ixx](../../ACFT/src/Event/Event.ixx) 与 [Vertex.ixx](../../ACFT/src/Rendering/Vertex.ixx) 的全局模块片段 `#include <entt/...>` 改为 `export import Base.entt;` 后问题消失；两个模块的公开接口本来就直接使用 entt 类型。

<a id="stage-2"></a>
## 阶段 2：默认路径恢复与生命周期

- **RUN-01 / MEM-04**：[Application.ixx](../../ACFT/src/Application.ixx) 的订阅回调改为捕获裸指针（订阅 key 仍是弱 `View`）；`AppExisted` 在 `Create` 后为 true、析构后为 false；[Camera.cpp](../../ACFT/src/Rendering/Camera.cpp) 删除无用途的自动订阅（`Camera::OnEvent` 为空）。退出时 `Engine::s_App.reset()` 现在会真正析构 `MyApp` / `MyLayer` 并调用 `SavePos`。
- **RUN-02**：[ACFT.cpp](../../ACFT/src/ACFT.cpp) 的 `running`、Sandbox 的 `m_Running` 改为 `atomic<bool>`（release / acquire）；[Window.ixx](../../ACFT/src/Rendering/Window.ixx) / [Window.cpp](../../ACFT/src/Rendering/Window.cpp) / [OpenGLWindow.cpp](../../ACFT/src/Rendering/GLImpls/OpenGLWindow.cpp) 的宽度、高度改为 `atomic<int>`；Sandbox 用 `m_SpriteMtx` 保护 `m_Sprite` 在主线程 `OnUpdate` 与渲染线程 `OnRender` 之间的访问，并把事件中的 `GetInfo` 改为判空后使用。
- **RUN-03**：[Thread.ixx](../../ACFT/src/Util/Thread.ixx) / [Thread.cpp](../../ACFT/src/Util/Thread.cpp) 重写构造与线程管理：去掉“线程先启动再等 CV”的时序；立即启动的线程在所有成员构造完后创建；worker 只捕获 callable 副本；`JoinThread` 在锁外 join；`DetachThread` 设置 `m_Detached` 并保留记录；对未 start、已 detach、自 join 和移除 joinable 记录给出明确告警而非 UB。
- **RUN-04（仅默认 Render-only）**：默认路径不再 detach 渲染线程，改为主循环发现 `ShouldClose` → `running=false` → `JoinThread(RENDER)` → `CleanWindow()`；`CleanRendererContext` 仍按 App → Renderer 顺序释放并发出 `rendererContextCleaned`，主线程等待后再释放 Window。主循环每帧 `sleep_for(1ms)`，仅降低 CPU 空转（RUN-06 未做完整帧同步）。GLFW 窗口/事件/GL 仍在渲染线程，RUN-05 架构债未改变。
- **COR-01 的 Sandbox 使用**：`MyApp::OnUpdate` 改为 `if (!m_Running.load(acquire) && m_ShutdownProc) m_ShutdownProc(time_step);`；完成后 `operator bool` 为 false，不再 resume 已完成协程；约 400ms 渐隐后 `MarkShouldClose`。
- **REN-01 接线**：`MyLayer` 初始化相机后显式 `Renderer::SetShader(ShaderLib::GetBasicShader())` 与 `Renderer::SetCamera(m_Camera)`，并保留 Sandbox 原有行为：浅蓝清屏、VSync、混合、6 帧图集 80ms、150×150 绘制、左键释放移动、顶部 80px 手型光标与拖动开关。
- **REF/Scope/View**：见[第 4 项](#decision-4)（同一份 [Memory.ixx](../../ACFT/src/Util/Memory.ixx) 修复同时支撑运行与验证）。

<a id="decision-4"></a>
## 第 4 项：Ref / Scope / View 一次性验证

- **程序形式**：仓库外的临时独立工程，只编译 [Type.ixx](../../ACFT/src/Util/TemplateHelper/Type.ixx)、[Memory.ixx](../../ACFT/src/Util/Memory.ixx) 和一个临时 `RefValidation.cpp`；不引入测试框架、不加入仓库、不新增长期测试目标、不接 CI。断言使用自己的检查函数（Release 下也生效）加对象生命周期计数。运行后临时工程已移除。
- **结果**：Debug 与 Release 各构建、运行一次，均 `PASS: 153 checks, 0 failures`，进程退出码 0（2026-12-19）。用例：
  1. `Ref` 创建、默认/空指针构造、拷贝、移动、赋值与自赋值、置空、旧对象恰好释放一次；
  2. `Ref` 覆盖赋值、自赋值、`reset()` / `reset(ptr)` / 同指针 no-op、`nullptr` 赋值、`Scope→Ref`；
  3. `Scope` 移动、覆盖赋值、自移动、置空、`reset(nullptr)`、`release()` 与重新接管；
  4. `View` 的弱生命周期、拷贝/移动/赋值/自赋值、跨控制块赋值、`expired()`、`lock()`、置空、过期后 `lock()` 为空；
  5. 比较返回类型（`View` 的 `<=>` 修正为 `std::strong_ordering`、与 `nullptr` 的 `<=>`）、`nullptr` 比较、`Ref`/`Scope`/`View` 哈希、`Ref<void>`/`View<void>`、`unordered_set<View<...>>`；
  6. `EnableRefFromThis` 在 `MakeRef` 构造完成后可用；
  7. `AllocateMakeRef` 的左值与右值自定义分配器路径（含分配/释放计数）。
- **同时修正的 Memory 行为**（支撑验证与运行）：
  - `Ref`/`Scope`/`View` 的赋值改为 copy-and-swap/move-and-swap；空原始指针构造不建控制块；`reset` 安全；`View` 显式计数并支持移动；`lock()` 用控制块 CAS 原子地“检查存活并加强引用”，不会从 0 复活。
  - `EnableRefFromThis` 的 `m_View` 安装移到对象构造完成之后。
  - `_Ctrl_Owning_Allocator` 补上 `DefaultDeleter` 初始化（修复右值分配器路径的堆损坏），删除/移动时不再在半释放块上读取；三处 `<=> nullptr` 改为与带类型的空指针比较（MSVC 不支持 `pointer <=> nullptr`）。
  - `Ref<void>`、`View<T>`、`View<void>` 的 hash 改为按 `get()` 指针；`MakeView` 改为 `const Ref<T>&` 且 `noexcept`；`Scope/Ref/View` 的 `std::hash` 特化去掉 `export`（C7760），MSVC v145 下导入方仍可用。
- **边界**：验证的是顺序语义和上述用例；不等于形式化证明并发安全，也不等于覆盖所有 `Memory.ixx` API（例如 `ObjectPool`、`LockfreeQueue` 未纳入）。锁与 `use_count()` 并发语义的说明见 `Memory.ixx` 注释；不保证对同一 `Ref`/`View` 变量本身的并发修改。

<a id="stage-3"></a>
## 阶段 3：资源层修补与删减

- **REN-08（Image/Atlas/GLTexture）**：[Image.ixx](../../ACFT/src/Rendering/Image.ixx) / [Image.cpp](../../ACFT/src/Rendering/Image.cpp) 删除未使用的复制路径，改为显式安全移动（源指针/尺寸/路径清空，移动赋值先释放旧数据），`InitImage` 记录路径并重置尺寸。`Atlas` 初始化 `m_AtlasData`、补分配/尺寸/列越界/负索引/空数据检查、禁止复制；对 4 通道 RGBA 的约束显式化并在 `Atlas::AddTexture` 与 `GLTexture(Ref<Image>)` 中校验（现有素材均为 RGBA，不改变当前行为）。`GLTexture` 补移动赋值、空源/空数据保护；多行 UV 与非 RGBA 转换仍留给后续。
- **REN-09（Sprite）**：[Sprite.ixx](../../ACFT/src/Rendering/Sprite.ixx) / [Sprite.cpp](../../ACFT/src/Rendering/Sprite.cpp) 删除带 UAF 的 `UseAtlas(Scope<Atlas>)`；`UseAtlas(Ref<Atlas>)` 先清空旧帧并重置索引/计时；`m_IntervalMs <= 0` 或空帧时不再死循环（语义为“不播放”）；空帧时 `GetCurrentImage()` 返回稳定的空纹理。
- **REN-10（GL 资源）**：`IndexBuffer`、`GLFrameBuffer`、`GLShader`、`GLTexture`、`VertexArray`、`VertexBuffer` 明确禁复制并实现安全移动（源 GL id 归零、析构只删非 0、资源释放顺序正确）；`GLShader` 析构调用 `glDeleteProgram`；`OpenGLRenderer` 调整 `m_VBOs` / `m_VAOs` 声明顺序，使 VAO（及其 EBO）先于 VBO 销毁。`GLFrameBuffer` 的 FBO 内容缺陷（REN-04）不在本次范围内；`GLShader` 的 compile/link 检查与 sampler 设置（REN-05）也未做。
- **REN-12（光标）**：[OpenGLWindow.cpp](../../ACFT/src/Rendering/GLImpls/OpenGLWindow.cpp) 每个窗口按类型缓存标准 `GLFWcursor`；`normal` 使用默认光标，同类型重复设置不再新建；析构在销毁窗口前释放缓存。无边框拖窗仍未启用。
- **删减**：删除从未注册/无消费者的 `ScrollCallback`（`Events::SCROLL`/`ScrollInfo` 保留）；删除 `OpenGLRenderer::m_UsingBasicShader` 与 Sandbox 的未用 `m_EventQueue`。保留 `m_CurrentPrimitive` / `SetPrimitive` 公共接口、`Atlas::AddTexture(Image&&)` 和其他未确认删除项。
- **未做**：REN-02（批次）、REN-03（EBO/VBO 容量）、REN-04（FBO/Pipeline）、REN-05（shader 编译检查/GL 版本）、REN-06/07/11（相机、Vertex 布局、DPI/深度）保持原状；`Reflection.h` 保留（冻结的 Maths 源码仍 include）；UI/Pipeline/FBO/Particle/Physics 草稿和自定义内存均保留。

<a id="verification"></a>
## 构建与运行验证

| 检查 | 方式 | 结果 |
|---|---|---|
| 生成工程 | `.\premake5.exe --cc=msc-v145 vs2022` | 成功；ACFT 工程无 UI/Maths 文件 |
| Release clean build | `MSBuild ACFT.sln /t:Rebuild /p:Configuration=Release /p:Platform=x64 /m` | 退出码 0；0 error / 0 warning；产出 `bin/Release-windows-x86_64/ACFT/ACFT.lib` 与 `Sandbox.exe`（23:05） |
| Debug clean build | 同上，`Configuration=Debug` | 退出码 0；0 error / 0 warning；产出 `bin/Debug-windows-x86_64/` 下同名产物（23:06） |
| Ref/Scope/View 验证 | 临时工程 Debug、Release 各运行一次 | 均为 `PASS: 153 checks, 0 failures`，退出码 0 |
| Sandbox 启动 | Release，CWD=`bin/Release-windows-x86_64/Sandbox`，使用 `resources/imgs` 与 `data/pos_data.ado` | 窗口标题 `Sandbox`、图标与浅蓝背景可见；日志 `OpenGL Version: 4.6.0 NVIDIA 581.94`；无 stderr/错误日志 |
| 六帧动画 | 快速连续截图 24 次，按精灵区域像素聚类 | 6 种不同画面（与六张 `enemy_left` 帧对应）；截图整体哈希还会受窗口焦点/标题栏等差异影响，不能直接用整图哈希数帧 |
| 鼠标点击 | 见下方“点击取证边界” | 日志出现 `Sprite moved to pos`；精灵移动到对应可见区域；用户实际点击正常 |
| ESC 退出与保存 | 按 ESC 后等待，检查进程、日志与 `data/pos_data.ado` | 约 400ms 渐隐路径完成后进程退出；文件 16 字节，内容为 `size_t 8` + 两个 float；无崩溃（本轮四次退出均如此） |
| 重启恢复 | 写入 `(890, 515)` 后重启，截图比较 | 重启后精灵可见区域 bbox `[883,555,1020,654]`，退出前为 `[883,555,1020,655]`（仅动画帧差异）；位置显示一致 |

- **数据目录**：`postbuild` 只复制 `resources/imgs` 与 `resources/shaders`，不复制 `data/`。本次验证前把仓库 `Sandbox/data/pos_data.ado` 复制到 Release 输出目录的 `data/`；仓库内原始 fixture 未被修改。
- **点击取证边界**：CUA 的窗口定向点击（`click([x, y])`）不会移动系统光标；应用在左键释放时读 `glfwGetCursorPos()`，因此该点击使用了当时的系统光标位置，日志为 `(1890, 648)`（窗口宽 1660，精灵被移到画面外）。真实鼠标点击后日志为 `(890, 515)`，截图显示精灵到达该位置并继续播放，用户也反馈自己点击正常。因此：点击处理和坐标换算由真实鼠标点击确认；**不能用 CUA 窗口定向点击验证任意坐标定位**。真实点击样本发生在阶段 3 的光标缓存与资源移动改动之前；阶段 3 未改点击/坐标处理，但阶段 3 后没有再次由真实鼠标验证点击（只验证了启动、六帧动画和 ESC 退出）。
- **未验证/未做**：没有系统输入权限做可重复的任意坐标点击；光标在顶部 80px 的视觉切换未由本轮自动截图确认（代码与光标缓存已修）；没有精确毫秒测量 80ms 帧间隔（只确认六帧循环与源码参数）；FBO 创建/移动与 GLShader 非 Sandbox 路径未被实际执行覆盖；Debug 输出未启动 GUI；Dist、Event-only、无线程配置未构建；未运行 sanitizer/长时压力测试。以上不代表它们已通过。

<a id="remaining"></a>
## 剩余边界与未做项

- **保留的已知架构债**：RUN-05（GLFW 窗口/事件在非主线程）仍在；RUN-06 仅用 1ms sleep 降 CPU，不是固定步长；RUN-07 的 Sandbox `r_Renderer` 引用未改。默认路径现在会在释放 Window 前 join 渲染线程（仍保持窗口/GL/事件在渲染线程的模型）。
- **未修问题**：EVT-01～EVT-05、SER-01、GEN-02～GEN-05、MEM-05～MEM-08 中未触及部分、REN-02～REN-07、REN-11 以及 RED-01/RED-02 未做项仍在；UI-01～UI-04 仍冻结。稳定编号与原始证据保留在[原审阅快照](2026-12-19.md#findings)，本记录不重写旧结论。
- **冻结边界未变**：UI/Maths 源码原样保留但不参与构建、不承诺可编译；RenderPipeline、FBO、Particle、Physics、自定义内存等方向性草稿未删除。
- **工作树**：源码、`premake5.lua`、文档改动均未提交；`bin/` 下 Release/Debug 产物已由本轮构建更新，Dist 和旧备份文件未动。原 `D ACFT/src/Reflection.hpp` 删除保留。
- **下一步**：先审阅本记录与[拆分方案](2026-12-19-doc-split.md)；证据边界以内的后续项不再由本记录承诺。

<a id="open-decisions"></a>
## 未覆盖与待决定

- 未覆盖/未验证的清单见[构建与运行验证](#verification)末；剩余问题见[剩余边界](#remaining)。它们都没有被当作已通过。
- 以下事项本轮没有替项目所有者决定：
  1. 是否、何时执行[文档拆分方案](2026-12-19-doc-split.md)；该方案自己的[执行前需要所有者确认的点](2026-12-19-doc-split.md#open)列出了前置条件。
  2. 下一批优先修哪些遗留问题（`RUN-05` 保持架构债；其它 EVT/SER/REN 等见上）。
  3. 是否提交当前工作树，以及如何划分提交。
  4. 是否更新 [build.bat](../../build.bat) 以匹配本机 v145 工具链；当前未改，需要手工带 `--cc=msc-v145`。
  5. 是否补做未覆盖的验证：阶段 3 后的真实鼠标点击、顶部 80px 光标视觉切换、Debug GUI、FBO/非 Sandbox 路径等。

<a id="decision-5"></a>
## 第 5 项：文档拆分方案

前四项已按决策顺序完成，因此启动第 5 项并形成[文档拆分方案](2026-12-19-doc-split.md)。该文件只是具体方案提案：**本轮没有实际拆分文档**，没有新建 `architecture.md`、`issues.md` 或 `plan.md`；既有快照也没有被拆改（仅按约定做了删除文件的坏链维护）；是否执行、何时执行由项目所有者另行决定。

<a id="files"></a>
## 改动范围速查

- **构建**：[premake5.lua](../../premake5.lua)（UI/Maths 排除）。
- **删除**：`CoGenerator.ixx`、`Optional.ixx`、`TypeInfo.ixx`、`TemplateHelper/MetaGen.ixx`、`Storage.ixx`、`TemplateHelper.ixx`；另有本轮前已有的 `Reflection.hpp` 删除。
- **构建/迁移**：[ACFT.ixx](../../ACFT/src/ACFT.ixx)、[CoTask.ixx](../../ACFT/src/Coroutine/CoTask.ixx)、[Type.ixx](../../ACFT/src/Util/TemplateHelper/Type.ixx)、[Event.ixx](../../ACFT/src/Event/Event.ixx)、[Vertex.ixx](../../ACFT/src/Rendering/Vertex.ixx)、[OpenGLWindow.ixx](../../ACFT/src/Rendering/GLImpls/OpenGLWindow.ixx)、[OpenGLRenderer.cpp](../../ACFT/src/Rendering/GLImpls/OpenGLRenderer.cpp)。
- **运行/内存**：[ACFT.cpp](../../ACFT/src/ACFT.cpp)、[Application.ixx](../../ACFT/src/Application.ixx)、[Camera.cpp](../../ACFT/src/Rendering/Camera.cpp)、[Thread.ixx](../../ACFT/src/Util/Thread.ixx)、[Thread.cpp](../../ACFT/src/Util/Thread.cpp)、[Window.ixx](../../ACFT/src/Rendering/Window.ixx)、[Window.cpp](../../ACFT/src/Rendering/Window.cpp)、[Memory.ixx](../../ACFT/src/Util/Memory.ixx)。
- **阶段 3**：`Rendering/Image.*`、`Atlas.*`、`Sprite.*`；`Rendering/GLImpls/` 下 `GLIndexBuffer.*`、`GLFrameBuffer.*`、`GLShader.*`、`GLTexture.*`、`GLVertexArray.*`、`GLVertexBuffer.*`、`OpenGLRenderer.ixx`、`OpenGLWindow.*`；[Sandbox.cpp](../../Sandbox/src/Sandbox.cpp)。
- **文档**：本记录、[文档拆分方案](2026-12-19-doc-split.md)、[README](../README.md)、[conventions](../conventions.md)；[决策补记](2026-12-19-decisions.md)未改写。原[审阅快照](2026-12-19.md)只做了一次链接维护：把因决策 2 删除的 6 个文件链接改为代码路径并加顶部“执行后链接维护”注记；其证据、编号、行号与结论未改。
