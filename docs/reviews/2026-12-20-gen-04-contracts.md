# ACFT GEN-04 日志、配置与 FPS 契约收口 — 2026-12-20

> 类型：快照 · 本轮后续执行 ｜ 依据：`render_dev` @ `f960749`（代码）及随后文档提交 ｜ 日期：2026-12-20（Asia/Shanghai）
> 范围：按[本批计划](../plans/2026-12-20-gen-04-contracts.md)收口 GEN-04：FATAL 停机语义、日志编译与初始化契约、配置锁定返回值、GL 日志等级、FPS opt-in 与 UUID 口径。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [当前架构](../architecture.md) · [问题与状态](../issues.md) · [上一批快照](2026-12-20-application-coordinates.md#summary)

<a id="summary"></a>
## 结论摘要

- **FATAL 已变成不可返回的日志 API**：`ACFT_LOG_FATAL` 为 `[[noreturn]]`，日志启用时记 `critical` 并 flush，捕获日志异常后仍执行 `std::exit(EXIT_FAILURE)`；无日志构建同样终止。原先四处调用点各自写的 `exit(-1)` 已删除。
- **日志初始化可重复且空 logger 安全**：`Logger::Init` 用 `std::call_once` 只创建一次两个 logger；ERROR/WARN/INFO/TRACE 及新的 GL 日志函数在 logger 为空时安全忽略。Debug/Release 仍编译日志，Dist 有意无日志（Windows 子系统，无控制台），不新增文件日志。
- **配置锁的拒绝可观察**：7 个 setter 改返回 `bool`。锁定前成功写入返回 true；锁定后返回 false、保持原值并记一条含 setter 名字的 warn。无消费者的 `SetTexturePath` / `GetTexturePath` 已删除。
- **FPS 与 UUID 口径**：FPS 保持默认关闭、显式调用 `UseFPSProfiler(true)` 的诊断；删除 Sandbox 两处重复写死的 false，未改 `FPSProfiler` 实现。UUID 在源码与架构中注明为非 RFC 4122 的进程内随机标识。
- **验证**：临时 selftest 新增 18 checks（总数 4,183 → **4,201**）；Release / Debug / ASan Release 及 Release `--scale=10` / `200` 全部 0 failure。FATAL 的有日志、无 logger、无日志编译三条子进程探针均按约定退出；最终 Release / Debug / Dist clean Rebuild 0 diagnostics，Release 与 Dist 的实窗 Escape/存档回归通过。GEN-04 转 `resolved`。

<a id="contracts"></a>
## 契约与实现

- **Fatal 调用点**：[Log.ixx](../../ACFT/src/Log/Log.ixx) 的 `ACFT_LOG_FATAL` 在 `ACFT_ENABLE_LOG` 下记 `critical` 并 flush；logger 未初始化也照常退出；日志本身抛异常不会让调用方继续执行。实际终止用 `std::exit(EXIT_FAILURE)`，即失败码 1；原调用点使用的 `exit(-1)` 的退出码不同。四处调用点是 [OpenGLWindow.cpp](../../ACFT/src/Rendering/GLImpls/OpenGLWindow.cpp) 的 glfw / window / glew 初始化和 [Renderer.cpp](../../ACFT/src/Rendering/Renderer.cpp) 的未初始化 `Renderer::Get()`。
- **日志初始化与等级**：[Log.cpp](../../ACFT/src/Log/Log.cpp) 用 `std::call_once`；重复 `Logger::Init` 是幂等 no-op 且不重置 logger 等级。`ACFT_LOG_ERROR/WARN/INFO/TRACE` 与三个 GL 函数均在调用前检查 shared logger。[Log.ixx](../../ACFT/src/Log/Log.ixx) 删除笼统的 `ACFT_GL_LOG`，换成 `ACFT_GL_LOG_INFO` / `_WARN` / `_ERROR`；[OpenGLWindow.cpp](../../ACFT/src/Rendering/GLImpls/OpenGLWindow.cpp)、[GLShader.cpp](../../ACFT/src/Rendering/GLImpls/GLShader.cpp)、[GLFrameBuffer.cpp](../../ACFT/src/Rendering/GLImpls/GLFrameBuffer.cpp)、[gldbg.h](../../ACFT/src/Rendering/GLImpls/gldbg.h) 分别把版本、缺失 uniform、FBO/GL 错误放到 info / warn / error。
- **构建日志边界**：Debug/Release 的 `ACFT_ENABLE_LOG` 定义不变；Dist 的预处理器定义没有它，且 Sandbox 仍是 Windows 子系统。因此 Dist 的日志编译为空，FATAL 仍退出 1 但没有文本；不尝试用控制台、文件或环境变量补日志。
- **配置**：[Config.ixx](../../ACFT/src/Config/Config.ixx) 的 `SetRenderAPI`、`SetShaderPath`、`SetWindowIcon`、`SetWindowName`、`SetWindowSize`、`SetWindowUserArea`、`UseFPSProfiler` 返回 `bool`；[Config.cpp](../../ACFT/src/Config/Config.cpp) 的 `CanSet` 统一输出 `[Config] <setter> ignored: configuration is locked; configure before Engine::Start().` 并拒绝写入。`LockConfig` 仍只把锁置真。`SetWindowIcon` 的 true 仅表示配置被接受，不保证图像加载成功。
- **FPS / UUID**：[FPSProfiler.ixx](../../ACFT/src/Profiler/FPSProfiler.ixx) 注明它是显式 opt-in，默认由 Config 置 false；只在支持默认循环的 `OnRender` 后由 `RecordFrame` 计数并约每秒写 info，只对有日志的构建可见，不是 HUD 或主线程固定更新速率。[Sandbox.cpp](../../Sandbox/src/Sandbox.cpp) 删除两处 `UseFPSProfiler(false)`。[UUID.ixx](../../ACFT/src/UUID.ixx) 与架构补充非 RFC 4122/非密码学口径，实现未改。
- **范围**：只删了与配置契约直接相关的无消费者 texture path API；未清理其它 RED-01/02 候选，未触碰 EVT、MEM、RUN、REN 或冻结模块。

<a id="verification"></a>
## 自测、探针与构建

临时 selftest 在上一批 4,183 checks 基础上增加 `gen04-contracts` 18 checks：初始化创建两个 logger、重复 `Logger::Init` 幂等、两个空 logger 非致命日志安全、三个 GL 宏的等级与文本、FPS 默认关闭、7 个 setter 锁定前成功、`LockConfig` 幂等、锁定后全部返回 false、可观察值不变、7 条 warn 的数量与格式。

| 运行 | checks | failures | elapsed_ms |
|---|---:|---:|---:|
| Release，`--scale=1` | 4,201 | 0 | 135 |
| Debug，`--scale=1` | 4,201 | 0 | 272 |
| ASan Release，`--scale=1` | 4,201 | 0 | 848 |
| Release，`--scale=10` | 40,201 | 0 | 979 |
| Release，`--scale=200` | 800,201 | 0 | 19,024 |

五次运行均 exit 0、stderr 空；ASan Release 输出 `sanitizer=asan`。ASan 构建沿用临时 `CL=/fsanitize=address /D_DISABLE_VECTOR_ANNOTATION /D_DISABLE_STRING_ANNOTATION`（禁用 STL 标注以匹配预构建 spdlog/fmt 对象）、`/p:LinkIncremental=false`，运行时把 MSVC 的 ASan DLL 目录加入 PATH；没有改生产工程。最终 Release / Debug / Dist（含无日志分支）clean Rebuild 均 0 error / 0 warning。

| 子进程模式（Release selftest；最后一项是 Dist） | exit | 输出与含义 |
|---|---:|---|
| `--gen04-preinit-log-probe`（未初始化） | 0 | 仅 `GEN04_PREINIT_SURVIVED`；ACFT/GL 的非致命日志都安全 no-op |
| `--gen04-fatal-probe`（已初始化、有日志） | 1 | `GEN04_FATAL_BEFORE` 与 `critical\|GEN04_FATAL_VALUE 42`，没有返回标记 |
| `--gen04-fatal-uninit-probe`（有日志编译、无 logger） | 1 | 仅 `GEN04_FATAL_UNINIT_BEFORE`；无空指针崩溃仍终止 |
| Dist 无日志临时 `wWinMain` 探针 | 1 | stdout / stderr 均 0 字节；FATAL 仍终止 |

构建和探针日志位于 `D:\ACFT-verify-logs\gen04-*`，不入库。临时 selftest / 探针构建已复原；最终仓库只有生产代码与文档改动，没有常驻测试文件。

文档审计：41 个 Markdown、923 个相对链接、214 个显式锚点引用，0 缺失，无重复显式锚点。旧快照未改写。

<a id="live"></a>
## 实窗回归

- 最终 Release Sandbox 通过 CUA 启动，窗口 `Sandbox` 截图 1638×1043，SHA-256 `F1E930FF…EAA8BB9`；Escape 后进程退出，`bin/Release-windows-x86_64/Sandbox/data/pos_data.ado`（16 字节）前后 SHA-256 都是 `0B2A64AD…24EA92E9`。本次未点击改变精灵位置。
- 最终 Dist Sandbox 也启动成功并正常渲染（WindowedApp，无控制台）；截图 SHA-256 `57903273…600CCF7`，Escape 后退出，该目录的存档 hash `C5CBC9FB…6162901` 前后不变。

<a id="boundary"></a>
## 未验证 / 边界

- FATAL 由临时 selftest 直接调用验证；没有人为破坏驱动或删除 GLEW DLL 来强迫真实 GLFW / window / glew 初始化失败路径。四个生产调用点的改动只是去掉重复 exit，入口仍调用同一个宏。
- 未做并发重复 `Logger::Init` / 日志竞争压力测试（`std::call_once` 的线程安全由标准库提供，未用 TSAN）；未跑 ASan Debug、泄漏统计或长时间 soak。
- 未做启用 FPS 后的实窗输出探针；本轮验证的是默认关闭、setter 返回值和文档口径，`FPSProfiler` 实现没改。Dist 按设计没有可观察的日志输出。

<a id="commits"></a>
## 提交

- 代码提交：`f960749` — `fix: make logging and config contracts explicit (GEN-04)`（12 个文件，126 insertions / 88 deletions）。
- 文档提交：本快照、[本批计划](../plans/2026-12-20-gen-04-contracts.md)及 README / architecture / issues / plan.md 的同步更新；仅本地，未推送。
