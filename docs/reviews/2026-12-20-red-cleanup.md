# ACFT RED-01/02 残留清理 — 2026-12-20

> 类型：快照 · 本轮后续执行 ｜ 依据：`render_dev` @ `8852c22`（代码）及随后文档提交 ｜ 日期：2026-12-20（Asia/Shanghai）
> 范围：按[本批计划](../plans/2026-12-20-red-cleanup.md)逐项处置 RED-01/RED-02 残留：只删除确认无引用、无行为依赖的死文件和 API，保留冻结模块及仍在使用/已修复的项。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [当前架构](../architecture.md) · [问题与状态](../issues.md) · [上一批快照](2026-12-20-gen-04-contracts.md#summary)

<a id="summary"></a>
## 结论摘要

- **RED-01 收口**：删除旧副本 `ACFT/include/ACFTEngine.h`、空模块实现 `ACFT/src/Application.cpp`、无消费者模块 `ACFT/src/Base_glm.ixx`。与它们容易混淆的 `ACFT/src/ACFTEngine.h` 仍被 [Sandbox.cpp](../../Sandbox/src/Sandbox.cpp) include，保留；`Reflection.h` 只被冻结 Maths 的 [Rectangle.ixx](../../ACFT/src/Maths/Rectangle.ixx) include，按 GEN-05 保留。
- **RED-02 收口**：删除没有调用者的 `Application::AppExisted` / `s_AppCreated`（以及随之无用的 `<atomic>` include）、`Renderer::SetPrimitive` 纯虚接口及 `OpenGLRenderer::m_CurrentPrimitive`、`Atlas::AddTexture(Image&&)` 转发重载和两处无用 `<utility>` import。
- **其余候选有明确归属**：Image 的复制/移动问题已在初始清理基线 `62b916b` 修复；指针辅助已由 MEM-05 修复并有 checks；`ScrollCallback`/`SCROLL` 已由 EVT-01 恢复使用，`Renderer::CleanRenderer` 在清理路径调用；`m_ElementCount` 属于冻结 UI。它们不再作为待删除项。
- **验证**：不新增 checks，沿用上一批 4,201-check 临时 selftest。Release / Debug / ASan Release 与 Release `--scale=10/200` 全部 0 failure；最终 Release / Debug / Dist clean Rebuild 0 error / 0 warning；默认 Release 实窗截图、Escape、16 字节存档 hash 回归通过。RED-01 / RED-02 转 `resolved`。

<a id="audit"></a>
## 候选处置清单

| 原候选 | 本轮处置 | 当前依据 |
|---|---|---|
| `ACFT/include/ACFTEngine.h` | 删除 | 旧入口副本，仍引用不存在的 `CreateApplication`/`Application::Entry`；不在工程中。保留被 Sandbox 使用的 `ACFT/src/ACFTEngine.h`。 |
| `ACFT/src/Application.cpp` | 删除 | 只有 `module Application;` 和空 `namespace ACFT {}`；模块改由接口单元提供。 |
| `ACFT/src/Base_glm.ixx` | 删除 | 导出模块 `Base.glm`，全仓没有 import/其他引用；工程重新生成后不再列出。 |
| `ACFT/src/Reflection.h` | 保留 | 唯一 include 是冻结的 `Maths/Rectangle.ixx`；按 GEN-05/UI 冻结边界保留。 |
| `Application::AppExisted` / `s_AppCreated` | 删除 | 仅剩 `Application.ixx` 自己引用，无调用者；析构回默认实现，删除 `<atomic>` include。 |
| `Renderer::SetPrimitive` / `OpenGLRenderer::m_CurrentPrimitive` | 删除 | 唯一派生类是 `OpenGLRenderer`；成员构造后从未被读取，渲染按 `Tesselator::GetMode()` 选择图元；接口、override、成员和赋值实现一并删除。 |
| `Atlas::AddTexture(Image&&)` | 删除 | 仅把命名 `img` 转调 `AddTexture(Image&)`，全仓无 rvalue 调用；Sandbox 与 selftest 使用 lvalue。保留 `AddTexture(Image&)`。 |
| `Image` 复制/默认移动 | 已修复 | 初始清理基线 `62b916b` 已删除复制、移动构造/赋值显式转移并清空源；无需再删。 |
| `m_UsingBasicShader`、Sandbox `m_EventQueue`、`Sprite::UseAtlas(Scope<Atlas>)`、`SetTexturePath` | 已在此前批次处理 | 前三项在初始清理基线 `62b916b` 已删除，`SetTexturePath` 在 GEN-04 删除；本轮 grep 无残留引用。 |
| `ScrollCallback`/`SCROLL`、`Renderer::CleanRenderer` | 保留 | EVT-01 已恢复滚动回调和分发，清理路径实际调用 `CleanRenderer`；属于当前行为。 |
| `ViewEqual` / `PtrWrapper` / `GetRawPtr` / `RefCast` / `ScopeCast` | 保留 | MEM-05 已修好并有 checks/static_assert；不再视为“不可用/未用”。 |
| `m_ElementCount` | 保留 | 位于冻结的 UI 源码 `ScreenQuadTree.ixx`，编译排除。 |

<a id="changes"></a>
## 实际改动

- 代码提交 `8852c22` 共 9 个文件：删除 3 个文件（24 行），修改 6 个文件；合计 2 insertions / 53 deletions。
- [Application.ixx](../../ACFT/src/Application.ixx)：移除对 `s_AppCreated` 的写入/查询和私有原子成员；`Application` 的虚析构改为 `= default`，其余生命周期和订阅逻辑不变。
- [Renderer.ixx](../../ACFT/src/Rendering/Renderer.ixx)、[OpenGLRenderer.ixx](../../ACFT/src/Rendering/GLImpls/OpenGLRenderer.ixx)、[OpenGLRenderer.cpp](../../ACFT/src/Rendering/GLImpls/OpenGLRenderer.cpp)：移除 `SetPrimitive` 纯虚接口/override、`m_CurrentPrimitive` 成员、构造初始化与 setter；`DrawTesselator`/`DrawSprite` 仍按实际图元路径绘制。
- [Atlas.ixx](../../ACFT/src/Rendering/Atlas.ixx)、[Atlas.cpp](../../ACFT/src/Rendering/Atlas.cpp)：移除 `AddTexture(Image&&)` 声明与定义，并删去不再使用的 `<utility>` import。
- 删除 `ACFT/src/Application.cpp` 后，重新运行 `premake5 --cc=msc-v145 vs2022`；生成的工程不再包含三个已删文件，也没有看到它们残留于源码引用搜索中。

<a id="verification"></a>
## 验证

使用上一批未修改的 4,201-check 临时 selftest（含 GEN-04 的 18 checks）；没有增加常驻测试或改动检查数量。

| 运行 | checks | failures | elapsed_ms |
|---|---:|---:|---:|
| Release，`--scale=1` | 4,201 | 0 | 127 |
| Debug，`--scale=1` | 4,201 | 0 | 266 |
| ASan Release，`--scale=1` | 4,201 | 0 | 808 |
| Release，`--scale=10` | 40,201 | 0 | 973 |
| Release，`--scale=200` | 800,201 | 0 | 19,209 |

五次运行均 exit 0、stderr 空；ASan Release 输出 `sanitizer=asan`。ASan 构建使用与上一批相同的临时 `CL=/fsanitize=address /D_DISABLE_VECTOR_ANNOTATION /D_DISABLE_STRING_ANNOTATION` 和 `/p:LinkIncremental=false`，运行时把 MSVC ASan DLL 目录加入 PATH；未改生产工程。

最终生产源恢复后，Release、Debug、Dist 各做 clean Rebuild，均 exit 0、**0 error / 0 warning**。默认 Release Sandbox 通过 CUA 启动：窗口 `Sandbox`，截图 1638×1043，SHA-256 `A508F2D4…594065A`；Escape 后进程退出，`data/pos_data.ado` 16 字节，SHA-256 前后都是 `0B2A64AD…24EA92E9`。未点击所以精灵位置未改。

临时 selftest 文件与临时 Sandbox main 已移除，最终仓库保留 clean 工作树和仅文档/源代码改动。

文档审计：43 个 Markdown、955 个相对链接、224 个显式锚点引用，0 缺失，无重复显式锚点。唯一触及旧快照之处是把 4 个指向本轮已删文件的历史链接改为纯代码文字（不改变结论）。

<a id="boundary"></a>
## 未验证 / 边界

- 本轮是死文件/API 清理，没有新行为需要新的功能 checks；验证依据是重新编译和既有回归。全仓引用搜索和生成工程检查证明没有仓库内残留消费者，但没有保证仓库外曾链接这些导出 API 的代码兼容（尤其 `AppExisted`、`SetPrimitive`、rvalue `AddTexture` 和 `Base.glm` 模块）。没有保留兼容 shim。
- 未跑 ASan Debug、TSAN、长时间 soak；未重新验证 UI/Maths 冻结源码能编译。未改 EVT-03、MEM-07/08、RUN-04/05、REN-11。

<a id="commits"></a>
## 提交

- 代码提交：`8852c22` — `refactor: remove confirmed dead files and APIs (RED-01/RED-02)`（9 个文件，2 insertions / 53 deletions）。
- 文档提交：本快照、[本批计划](../plans/2026-12-20-red-cleanup.md)及 README / architecture / issues / plan.md 的同步更新；仅本地，未推送。
