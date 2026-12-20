# 创建自己的 Sandbox

> 类型：常驻 · 指南 ｜ 最近核对：`render_dev` @ `86b7085`，2026-12-21（Asia/Shanghai）
> 读者：想基于 ACFT 新建一个自己的可执行程序的人。
> [返回文档入口](README.md) · [文档约定](conventions.md) · [架构与运行事实](architecture.md#build)

ACFT 是静态库。可以通过不同的 Sandbox 使用 ACFT：每个 Sandbox 是一个可执行程序，有自己的目录、`project` 声明和输出目录，共用同一个 `ACFT`。

本指南以仓库里的最小示例 [MinimalSandbox](../MinimalSandbox/src/MinimalSandbox.cpp) 为起点：打开一个纯色窗口，按 Esc 或关闭窗口即退出，不含图片、精灵、shader 文件或存档。

<a id="minimal"></a>
## 先理解：最小示例

[MinimalSandbox](../MinimalSandbox/src/MinimalSandbox.cpp) 是一个 `Application` 子类加一份入口代码：

| 位置 | 它在做什么 |
|---|---|
| `MinimalApp::Init` | 取得 `Renderer`，设置清屏色并开启 VSync |
| `MinimalApp::OnUpdate` | 空实现；以后可以把动画或游戏逻辑放这里 |
| `MinimalApp::OnRender` | 只做 `BeginScene()` → `EndScene()`，清屏并交换缓冲 |
| `MinimalApp::OnEvent` | Esc 释放时调用 `Window::MarkShouldClose()` |
| `main` / `wWinMain` | 设置窗口名和尺寸，绑定 Application，然后调用 `Engine::Start(...)` |

- `wWinMain` 用于没有定义 `ACFT_ENABLE_LOG` 的 Dist 构建，其余配置走 `main`。
- 它不需要 `resources/imgs`，也不调用 `SavePos` / `LoadPos`；纯色窗口只需要 ACFT 内嵌的 basic shader。

<a id="before"></a>
## 开始之前

- [ ] Windows x64、Visual Studio 2026（MSVC v145），显卡驱动支持 OpenGL 4.5。
- [ ] 已按[根 README 的快速开始](../README.md#quick-start)跑过自带的 `Sandbox`，至少执行过一次 `build.bat`。
- [ ] 想好自己的项目名；下面用 `MySandbox` 作例子。

<a id="create"></a>
## 五步创建自己的 Sandbox

<a id="step-copy"></a>
### 1. 复制源码

在仓库根新建 `MySandbox/src/`，把 [MinimalSandbox.cpp](../MinimalSandbox/src/MinimalSandbox.cpp) 复制进去。类名可以不改；建议把 `MinimalSandbox` 字样改成自己的名字，避免和示例混淆。

```text
MySandbox/
└─ src/
   └─ MinimalSandbox.cpp
```

不要复制生成的 `.vcxproj`、`bin/`、`bin-int/`。

<a id="step-premake"></a>
### 2. 在 premake5.lua 注册项目

复制 [premake5.lua 的 MinimalSandbox 块](../premake5.lua#L114-L145)，改两处名字：

| 字段 | 怎么处理 |
|---|---|
| `project "MinimalSandbox"` | 改成 `project "MySandbox"` |
| `location "MinimalSandbox"` | 改成 `location "MySandbox"` |
| `files`、`targetdir`、`objdir` | 不改；都用了 `%{prj.name}`，会自动跟着项目名走 |
| `includedirs`、`links { "ACFT" }` | 原样保留 |
| `postbuildcommands` | 原样保留，见下一步 |

> `startproject "Sandbox"` 只决定默认启动项目。不改它也可以在 Visual Studio 里把 `MySandbox` 设为启动项目。

<a id="step-postbuild"></a>
### 3. 保留 postbuild

| 命令 | 作用 |
|---|---|
| `{COPYFILE} ../lib/*.dll ...` | 把 `glew32.dll`、`glfw3.dll` 复制到输出目录；没有它们 exe 起不来 |
| `if not exist ... mkdir ...` | 建立空的 `resources/shaders`，避免 `ShaderLib` 的“目录不可用”警告；不建只影响日志 |

<a id="step-code"></a>
### 4. 改入口和渲染逻辑

先改 `MinimalApp`，够用后再加功能：

| 想改什么 | 改哪里 |
|---|---|
| 窗口名、窗口大小 | `main` / `wWinMain` 里的 `Config::SetWindowName`、`SetWindowSize` |
| 清屏颜色 | `MinimalApp::Init` 里的 `SetClearColor(...)` |
| 动画或游戏逻辑 | `OnUpdate(float time_step)`；这里是主线程 60 Hz 固定步长 |
| 每帧绘制 | `OnRender()`；在 `BeginScene()` 与 `EndScene()` 之间画 |
| 键鼠输入 | `OnEvent`；用 `GetInfo<KeyInfo>()` / `GetInfo<MouseButtonInfo>()` 读取 |

要加载图片、画精灵时，照现有 [Sandbox.cpp](../Sandbox/src/Sandbox.cpp) 的路径：加载 `Image` → `Atlas` → `Sprite`，调用 `Renderer::SetShader(ShaderLib::GetBasicShader())` 和 `SetCamera(...)`，再在 `OnRender` 里 `DrawSprite`。纯色窗口不需要这些。

<a id="step-build"></a>
### 5. 重建并运行

在仓库根运行 [build.bat](../build.bat) 重新生成 `ACFT.sln`，再用 Visual Studio 生成 `MySandbox`。命令行等价于：

```powershell
MSBuild ACFT.sln /t:MySandbox:Rebuild /p:Configuration=Release /p:Platform=x64
cd bin\Release-windows-x86_64\MySandbox
.\MySandbox.exe
```

预期：窗口标题是你在代码里设的名字（示例是 `MinimalSandbox`），窗口内是设置的清屏色；按 Esc 或关闭窗口后退出码 0。

<a id="faq"></a>
## 常见问题

| 问题 | 回答 |
|---|---|
| 为什么不用改 `files`、`targetdir`？ | 它们写的是 `%{prj.name}`，premake 会换成项目名。 |
| 为什么启动时报找不到 DLL？ | 没保留 postbuild 的 `{COPYFILE} ../lib/*.dll ...`。 |
| 为什么有一条 shader 目录警告？ | 输出目录没有 `resources/shaders`；postbuild 的 mkdir 会建空目录，不建也不影响纯色窗口。 |
| 可以再加第二个 Sandbox 吗？ | 可以。重复这套步骤，再加一个 `project` 块即可；所有项目共用 `ACFT`。 |
| 资源从哪里读？ | 按当前工作目录；默认从输出目录运行，见 [architecture.md](architecture.md#build)。 |
