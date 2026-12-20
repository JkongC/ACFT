# ACFT

> 个人学习项目 · 最近整理：2026-12-21

ACFT 是一个学习性质的小型游戏引擎实验项目，使用 C++23 和 OpenGL。它包含一个可运行的 2D 精灵示例程序（Sandbox），并在静态库 `ACFT` 中提供渲染、事件和基础工具。它不是通用引擎，接口与目录结构可能继续调整；仓库目前未声明开源许可证。

<a id="capabilities"></a>
## 功能概览

默认验收配置为 Windows + MSVC 下的 2D 精灵程序：主线程更新，渲染线程绘制（Render-only）。主要能力如下：

| 类别 | 当前能力 |
|---|---|
| 渲染 | GLFW 窗口和 OpenGL 4.5 兼容上下文；`Renderer` 立即绘制；Image → Atlas → Sprite 的 2D 精灵与帧动画；RGBA 纹理；正交/透视相机；内嵌 basic shader。 |
| 事件与输入 | 鼠标、键盘、滚轮、窗口尺寸的同步事件；事件订阅/分发与可选手动队列；应用内坐标和指针捕获。 |
| 程序结构 | `Application` / `LayerStack`；默认 Render-only 线程（主线程更新、渲染线程绘制）；60 Hz 固定步长 `OnUpdate`；启动、退出与清理。 |
| 基础工具 | `Ref` / `Scope` / `View`；对象池、串行 `LockfreeQueue`、Buffer；`.ado` 二进制存档；Timer、UUID、`TimestepTask<void>` 协程；日志与配置。 |
| 构建 | premake5 生成 Visual Studio 工程；MSVC v145、C++23 命名模块；Debug / Release / Dist 三配置。 |

更详细的架构事实见[架构与运行事实](docs/architecture.md)，各能力的限制见[问题与状态](docs/issues.md)。

---

<a id="quick-start"></a>
## 快速开始

环境要求：Windows x64、Visual Studio 2026（MSVC v145），显卡驱动支持 OpenGL 4.5。

<a id="quick-run"></a>
### 运行示例 Sandbox

#### 运行步骤

1. 在仓库根目录运行 [build.bat](build.bat)，生成 `ACFT.sln`。
2. 使用 Visual Studio 打开 `ACFT.sln`，选择 `Release | x64`，编译 `Sandbox`。
3. 进入输出目录运行：

   ```powershell
   cd bin\Release-windows-x86_64\Sandbox
   .\Sandbox.exe
   ```

---

<a id="controls"></a>
#### 预期效果与操作

运行后，窗口标题为 `Sandbox`，显示浅蓝背景和六帧动画的精灵。示例程序的操作与效果如下：

| 操作 | 效果 |
|---|---|
| 鼠标左键点击 | 将精灵移动到点击位置 |
| 鼠标移至窗口内容顶部 80 像素范围内 | 显示手形光标 |
| 按 `Esc` | 画面渐暗后退出，并保存位置 |

完整的环境要求与构建步骤见[构建、产物与运行](docs/architecture.md#build)。

<a id="quick-own"></a>
### 创建自己的 Sandbox

示例 Sandbox 是演示程序；也可以通过不同的 Sandbox 使用 ACFT。从最小可运行示例开始的完整步骤见[创建自己的 Sandbox](docs/creating-a-sandbox.md)。

---

<a id="scope"></a>
## 支持范围

目前仅在 Windows + Visual Studio 的默认配置下测试。界面、渲染管线、帧缓冲、粒子和物理等模块仍为草稿，尚未接入程序。更多限制见[问题与状态](docs/issues.md#active)。

<a id="documents"></a>
## 文档索引

- [项目记录](docs/README.md)：当前状态、修复记录和测试记录。
- [架构与运行事实](docs/architecture.md)：环境、启动流程、模块说明和限制。
- [问题与状态](docs/issues.md)：已知问题、暂不支持的内容与已修复项。
- [创建自己的 Sandbox](docs/creating-a-sandbox.md)：从最小可运行示例开始，新增一个可执行程序。

这是一个学习项目，接口与目录结构可能继续调整。仓库目前未声明开源许可证。
