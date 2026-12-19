# ACFT 渲染与生命周期健壮性执行 — 2026-12-20

> 类型：快照 · 本轮后续执行 ｜ 依据：`render_dev` @ `9148bbc`（代码）及随后的文档提交 ｜ 日期：2026-12-20（Asia/Shanghai）
> 范围：在 2026-12-19 已验收基线上，按[本批计划](../plans/2026-12-20-render-robustness.md)执行 REN-05、REN-07、RUN-07；不改写旧快照，不修其它 open 项。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [架构事实](../architecture.md) · [问题与状态](../issues.md) · [本批计划](../plans/2026-12-20-render-robustness.md)

<a id="summary"></a>
## 结论摘要

- **REN-05 已修**：[OpenGLWindow.cpp](../../ACFT/src/Rendering/GLImpls/OpenGLWindow.cpp) 在创建窗口前明确请求 OpenGL **4.5 兼容上下文**（匹配 DSA 纹理与 GLSL 420）；shader 编译/链接都有状态检查与详细日志，失败返回 0 并不进入缓存；`u_Texture` 显式设为 0、uniform 名 NUL 安全；`ShaderLib` 增加 `Cleanup` 并在渲染上下文清理时复位。
- **REN-07 已修**：`Vertex` 统一为唯一合法布局 **Pos + UV**，删除未用且在旧布局下会错位的 ColorRGB/ColorRGBA/VertexTexture 路径；`GetSize()` 按现存组件计算（重复 Set 不加倍，拷贝保留大小）；`Tesselator::PushVertex` 可用，`VertexBuffer::Init` 先绑定。
- **RUN-07 已修**：Sandbox 的 `MyLayer` 持自己的 `Ref<Renderer>`（值）而不是指向单例内部的引用；清理顺序仍为 App/Layer → Renderer → Window。
- **验证**：恢复生产源码后 Release 与 Debug clean Rebuild 均 exit 0、**0 error / 0 warning**；Release 默认 Sandbox 启动、**6 种动画帧**、真实系统鼠标左键点击移动、顶部 80px 手形光标、ESC 退出、保存与重启恢复均通过。
- 仍按既定边界：`RUN-05` 是已知架构债，UI/Maths 与其它未接线草稿仍冻结；其余 open/partial 项见[issues.md](../issues.md)。

<a id="ren-05"></a>
## REN-05：shader 创建、上下文与清理

- **上下文**：[OpenGLWindow.cpp](../../ACFT/src/Rendering/GLImpls/OpenGLWindow.cpp) 在 `glfwCreateWindow` 前设置 `GLFW_CONTEXT_VERSION_MAJOR=4`、`GLFW_CONTEXT_VERSION_MINOR=5`、`GLFW_OPENGL_PROFILE=GLFW_OPENGL_COMPAT_PROFILE`。本机启动日志仍为 `OpenGL Version: 4.6.0 NVIDIA 581.94`（驱动返回兼容的更高修订）。
- **编译与链接**：[GLShader.cpp](../../ACFT/src/Rendering/GLImpls/GLShader.cpp) 抽出 `BuildProgram`：编译和链接后用 `glGetShaderiv(GL_COMPILE_STATUS)` / `glGetProgramiv(GL_LINK_STATUS)` 判定；失败时读取完整 info log 并 `ACFT_LOG_ERROR`，清理 shader/program 后返回 0。删除了创建时的 `glValidateProgram` 调用（该状态取决于当时的 GL 状态，不是链接期检查）。`GLShader::GetUniformLocation` 改为 `int`，`GetUniformLocation` 时构造 `std::string` 再传 `c_str()`，不再依赖 `string_view::data()` 恰好 NUL 结尾；`SetUniform*` 遇 `-1` 不调用 GL。
- **失败不缓存**：[OpenGLRenderer.cpp](../../ACFT/src/Rendering/GLImpls/OpenGLRenderer.cpp) 的 `MakeShader`/`MakeBasicShader` 在 id 为 0 时记日志并返回 0、不 `try_emplace`；[Shader.cpp](../../ACFT/src/Rendering/Shader.cpp) 的 `ShaderLib::Init` 扫描到失败的 shader 文件也不会注册进 `s_Shaders`，目录不存在/为空时只警告并保证 basic shader 可用。
- **sampler 与清理**：`BuildProgram` 链接后保存当前 program、临时 `glUseProgram(program)` 并把 `u_Texture` 设为单元 0，再恢复原 program。新增 `ShaderLib::Cleanup()` 清空 `s_Shaders` 并复位 `s_Initialized`；[Renderer.cpp](../../ACFT/src/Rendering/Renderer.cpp) 的 `Renderer::CleanRenderer` 先做 `ShaderLib::Cleanup` 再释放单例，[ACFT.cpp](../../ACFT/src/ACFT.cpp) 的 `Engine::ReleaseRenderer` 改走 `Renderer::CleanRenderer`。默认退出已执行该路径，进程正常结束；**同进程二次 `ShaderLib::Init` 未单独做端到端验证**。
- **无效 shader 自测**：在 Release 输出目录的 `resources/shaders` 临时放入 `zz_broken_test.glsl`，启动时 stdout 出现
  `[GLShader] Vertex shader compilation failed:`、
  `[GLRenderer] Failed to create shader '...zz_broken_test.glsl'; it was not cached.`、
  `[ShaderLib] Failed to load shader '...zz_broken_test.glsl'; it was not registered.`；
  进程仍存活、`Responding=True`、窗口标题 `Sandbox`；关闭后删除测试文件，**没有留下该文件或失效缓存**。

<a id="ren-07"></a>
## REN-07：Vertex 规范布局与大小

- [Vertex.ixx](../../ACFT/src/Rendering/Vertex.ixx) 与 [Vertex.cpp](../../ACFT/src/Rendering/Vertex.cpp)：删除 `VertexColorRGB`、`VertexColorRGBA`、`VertexTexture` 及 `VertexBuilder::Color` / `Texture` 等未用路径；只保留 `VertexPos`（3 floats）与 `VertexUVCoords`（2 floats），与 VAO 的 `Pos+UV` layout、stride 20 一致。`GetSize()` 由 `g_Manager` 中实际存在的 Pos/UV 组件求和（不再有重复累加的 `m_VertexSize`），拷贝构造只复制这两个组件；析构对 `entt::null` 做保护。
- [GLVertexBuffer.cpp](../../ACFT/src/Rendering/GLImpls/GLVertexBuffer.cpp)：`Submit` 只写 `VertexPos` + `VertexUVCoords`，且先要求 `GetSize()==20`（否则记日志拒绝）；`Init` 先 `Bind()` 再 `glBufferData`、清空计数并解绑。`OpenGLRenderer.cpp` 的失败日志改为通用的 “vertex submission was rejected… check layout/capacity”。
- **一次性自测**（临时修改 Sandbox.cpp 加 `ACFT_VERTEX_SELFTEST` 环境入口；Debug 与 Release 各 5 项 PASS，随后从备份恢复生产源并 clean Rebuild）：
  1. 重复 `SetPos`/`SetUVCoords` 后 `GetSize()` 仍为 20；
  2. `Vertex` 拷贝后大小保留；
  3. `Tesselator::PushVertex` 存入的 4 个顶点大小都为 20；
  4. 用 PushVertex 的 quad 采样绑定绿色纹理，像素为绿色；
  5. 该 quad 未产生 GL 错误（Debug 下 `GLCall` 每次检查）。
- 结果：`VERTEX_SELFTEST: PASS (failures=0)`（Release 与 Debug）；自测代码/绿色测试纹理已移除，最终生产 Rebuild 0 warning。

<a id="run-07"></a>
## RUN-07：退出期引用

- [Sandbox.cpp](../../Sandbox/src/Sandbox.cpp) 的 `MyLayer` 成员 `Ref<Renderer>& r_Renderer` 改为 `Ref<Renderer> r_Renderer`（构造时 `Renderer::Get()` 的副本）。不再保存指向单例内部的引用；Layer 析构释放自己的引用，Engine 随后 `Renderer::CleanRenderer()` 释放单例并清理 ShaderLib，最后释放 Window。默认退出路径已多次实测保存与正常退出。

<a id="verification"></a>
## 构建与运行验证

- **最终 clean Rebuild**（恢复生产源码并删除临时自测后）：`MSBuild ACFT.sln /t:Rebuild`，Release 与 Debug（x64）均 exit 0、**0 error / 0 warning**。
- **Release 默认 Sandbox（生产 exe）**：启动日志 `OpenGL Version: 4.6.0 NVIDIA 581.94`、stderr 为空；取样 24 张截图中精灵区域得到 **6 种不同帧哈希**；系统级鼠标移动后顶部 80px 的 `GetCursorInfo.hCursor == LoadCursorW(NULL, IDC_HAND) == 0x1001F`。
- **真实系统鼠标点击**：移动到 CUA 窗口截图坐标 `[1000,700]` 后系统点击，stdout 记录 `[00:09:53] ... Sprite moved to pos [x = 1014, y = 347]!`；精灵 bbox 从 `[804,520,943,611]` 移到 `[1005,720,1142,811]`。系统级 ESC 退出后 `data/pos_data.ado` 为 16 字节 `(1014.0, 347.0)`（mtime `00:10:07.253`）；重启截图 bbox `[1004,720,1143,819]`，与保存点一致（底边差异为动画帧）。
- **Debug**：clean Rebuild 后直接启动，进程存活、`Responding=True`、`MainWindowTitle=Sandbox`、stdout 输出 OpenGL 版本、stderr 为空，正常关闭；无 CUA 截图。
- 自测的最终结果：REN-07 自测 Debug/Release 各 5 项 PASS；无效 shader 注入后主程序继续运行；`ShaderLib` 只在默认退出路径实际执行，二次初始化未单独做 E2E。

<a id="commits"></a>
## 改动与提交

- 代码提交：`9148bbc` — `fix: harden shader setup and normalize vertex layout`（12 个文件：ACFT.cpp、GLShader.cpp/.ixx、GLVertexBuffer.cpp、OpenGLRenderer.cpp、OpenGLWindow.cpp、Renderer.cpp、Shader.cpp/.ixx、Vertex.cpp/.ixx、Sandbox.cpp）。
- 文档提交：本记录、[本批计划](../plans/2026-12-20-render-robustness.md)、[issues.md](../issues.md)、[architecture.md](../architecture.md)、[README.md](../README.md) 与 plan.md 链接更新。
- 仅本地提交，未推送；先前快照不改写。下一步仍见 [issues.md](../issues.md) 的 open/partial 项（SER-01、MEM-05～08、EVT 其它项、REN-06/08/11 等）。
