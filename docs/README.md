# ACFT 项目记录

> 新增、拆分或移动文档前，请先阅读 [文档约定](conventions.md)。

## 当前状态

- 记录日期：2026-12-19（Asia/Shanghai）
- 代码基线：分支 `render_dev`，`62b916b`（2026-12-19 整理提交；原审阅基线为 `6ce6db6`，2025-10-04 “Temporary commit.”）
- 最新记录：[2026-12-19 提交记录](reviews/2026-12-19-commit.md#summary) · [执行记录](reviews/2026-12-19-execution.md#summary)
- 构建：VS 18 / v145 下 Release 与 Debug 均 clean Rebuild 通过（0 error / 0 warning）
- 运行：默认 Release Sandbox 已实测启动、六帧动画、真实鼠标点击移动、ESC 退出、保存位置和重启恢复
- 验收边界：只验收 Windows + MSVC + 默认 `ACFT_RENDER_THREAD`；UI/Maths 源码保留但不参与构建；GLFW 跨线程仍是 `RUN-05` 已知架构债
- 决策状态：第 1～4 项已执行；第 5 项先形成[文档拆分方案](reviews/2026-12-19-doc-split.md)，**尚未实际拆分文档**
- Git：整理结果已提交为 `62b916b`（源码/构建）与随后的文档提交；仅本地提交，尚未推送；`origin/render_dev` 仍指向 `6ce6db6`；`D ACFT/src/Reflection.hpp` 的删除已包含在 `62b916b` 中

## 一句话理解

这是一个个人自研的 C++23 游戏引擎原型：当前代码基线已恢复编译并可运行默认 2D 精灵 Sandbox；UI、RenderPipeline、FBO、Particle 等未接线功能仍不是现有功能。原始 `6ce6db6` 不能编译，其证据与旧结论保留在[原审阅快照](reviews/2026-12-19.md)里，不再代表当前状态。

## 整体结构

```text
Sandbox（MyApp / MyLayer）
  └─ Engine::Start ── Config / Thread / Timer / Log
       ├─ Application ── LayerStack ── Layer
       ├─ EventManager ← GLFW 回调（当前为同步分发）
       └─ Renderer ── OpenGLRenderer ── Shader / Texture / VAO / VBO
              ├─ Window ── OpenGLWindow（GLFW + GLEW）
              └─ Camera / ShaderLib / Atlas / Sprite / Tesselator
基础层：Types ← Memory（Ref / Scope / View）← TemplateHelper.Type
其它：Serialization / Physics / UI / Maths（UI、Maths 已冻结，不参与构建）
Coroutine：仅保留修复后的 TimestepTask<void>；TemplateHelper 只保留 Type 与 Variant
```

- 构建：`premake5.lua` 生成 VS 工程，输出静态库 `ACFT` 与 `Sandbox`；使用 MSVC、C++23 命名模块。本机需 `.\premake5.exe --cc=msc-v145 vs2022`。
- 默认线程：**主线程跑 `OnUpdate`，渲染线程负责窗口、OpenGL、`OnRender` 和 `PollEvents`**；事件回调也发生在渲染线程；默认路径退出时会等待渲染线程结束再释放 Window。
- 演示：六个 `enemy_left` 帧拼成 6×1 图集，80ms 换帧、150×150 绘制；真实左键点击移动精灵，ESC 约 400ms 渐隐后退出，位置写入 `data/pos_data.ado` 并在重启时读取。
- 验证边界：点击定位已由真实鼠标点击确认；CUA 的窗口定向点击不移动系统光标，不能用于验证任意坐标，详见[执行记录](reviews/2026-12-19-execution.md#verification)。

## 先看这些结论

1. **当前基线已恢复编译并可运行**：Release/Debug clean build 通过；默认 Sandbox 的启动、动画、点击、退出、保存与重启恢复已实测。原 `HEAD` 的失败记录仍保留在[原审阅快照](reviews/2026-12-19.md#verification)。
2. **UI/Maths 从构建冻结**：已从 ACFT 工程排除，源码原样保留；不承诺它们可编译或可用。
3. **清理已执行**：删除了无消费者的坏协程/工具代码，只保留修复后的 `TimestepTask<void>`；`Ref`/`Scope`/`View` 的一次性验证 Debug 与 Release 均为 153 checks / 0 failures。
4. **仍不是“全部修完”**：`RUN-05` GLFW 跨线程债保留；默认路径以外线程配置冻结；EVT/SER/REN 等剩余问题见[执行记录的剩余边界](reviews/2026-12-19-execution.md#remaining)与原[问题清单](reviews/2026-12-19.md#findings)。
5. **文档拆分尚未执行**：第 5 项只产出[拆分方案](reviews/2026-12-19-doc-split.md)；没有新建 `architecture.md` / `issues.md` / `plan.md`。

## 下一步

- **已完成的整理**：决策第 1～4 项与阶段 1～2 已执行；阶段 3 的明确资源条目已完成，未做项列在[执行记录](reviews/2026-12-19-execution.md#remaining)。整理工作树已提交为 `62b916b`，见[提交记录](reviews/2026-12-19-commit.md#summary)。
- **等待决定**：是否执行[文档拆分方案](reviews/2026-12-19-doc-split.md)、下一批修哪些遗留问题、是否更新 [build.bat](../build.bat) 以匹配 v145 工具链，以及是否补做未覆盖的验证；原“是否提交当前工作树”已由[提交记录](reviews/2026-12-19-commit.md#summary)处理。汇总见[执行记录的待决定事项](reviews/2026-12-19-execution.md#open-decisions)。
- 后续执行结果写入新的日期快照；旧快照不改结论（仅按约定修复坏链）。

## 文档地图

| 文档 | 类型 | 给谁看 | 何时读 / 更新 |
|---|---|---|---|
| [README.md](README.md) | 常驻 · 入口 | 所有读者 | 首次进入；当前摘要或导航变化时更新 |
| [conventions.md](conventions.md) | 常驻 · 规则 | 准备新增或改动文档的人 | 新增、拆分、移动文档前必读；规则变化时更新 |
| [reviews/2026-12-19.md](reviews/2026-12-19.md) | 快照 · 原审阅 | 需要初始证据、完整问题清单和当时方案的人 | 按需查阅；已冻结，不改结论（仅做过删除文件的坏链维护） |
| [reviews/2026-12-19-decisions.md](reviews/2026-12-19-decisions.md) | 快照 · 决策补记 | 需要确认边界与执行顺序的人 | 按需查阅；确认结论已固定 |
| [reviews/2026-12-19-execution.md](reviews/2026-12-19-execution.md) | 快照 · 执行记录 | 需要本轮改了什么、怎么验证的人 | 按需查阅；执行结果已固定 |
| [reviews/2026-12-19-commit.md](reviews/2026-12-19-commit.md) | 快照 · 提交记录 | 需要确认整理结果的 Git 提交与提交后状态的人 | 按需查阅；提交已固定 |
| [reviews/2026-12-19-doc-split.md](reviews/2026-12-19-doc-split.md) | 快照 · 方案提案 | 决定是否执行文档拆分的人 | 按需查阅；**尚未执行** |
| [完整问题清单](reviews/2026-12-19.md#findings) | 快照章节 | 需要排查问题的人 | 按需查阅；当前状态见执行记录 |
| [未验证问题与审阅时开放决策](reviews/2026-12-19.md#open-questions) | 快照章节 | 需要了解证据边界的人 | 按需查阅；确认结果见决策补记 |

当前代码基线为 `render_dev` @ `62b916b`；整理执行见[执行记录](reviews/2026-12-19-execution.md)，提交情况见[提交记录](reviews/2026-12-19-commit.md)。文档维护规则见[文档约定](conventions.md)。
