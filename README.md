# ACFT

> 个人学习项目 · 最近整理：2026-12-20

ACFT 是一个学习性质的小型游戏引擎实验项目，使用 C++23 和 OpenGL。现在能运行的是一个 2D 精灵演示（Sandbox）；它不是通用引擎，接口也可能继续调整。

## 快速开始

目前在 Windows x64 上用 Visual Studio 2026（MSVC v145）测试通过，显卡驱动需支持 OpenGL 4.5。

在仓库根目录运行 [build.bat](build.bat) 生成工程，再用 Visual Studio 打开 `ACFT.sln`，选择 `Release | x64` 编译 `Sandbox`。然后进入可执行文件所在目录运行：

```powershell
cd bin\Release-windows-x86_64\Sandbox
.\Sandbox.exe
```

环境要求、完整构建步骤和目录说明见[运行方式与代码结构](docs/architecture.md#build)。

## 操作

- 左键点击：把精灵移到点击位置。
- 鼠标进入窗口内容顶部 80 像素范围：显示手形光标。
- `Esc`：画面渐暗后退出，并保存位置。

## 目前的范围

目前只在 Windows + Visual Studio 的默认配置下测试过。界面、渲染管线、帧缓冲、粒子和物理等模块仍是草稿，尚未接入程序。更多限制见[问题清单](docs/issues.md#active)。

## 文档

- [项目记录](docs/README.md)：当前状态、修复记录和测试记录。
- [运行方式与代码结构](docs/architecture.md)：环境、启动流程、模块说明和限制。
- [问题清单](docs/issues.md)：已知问题、暂不支持的内容和已修复项。

这是一个学习项目，接口和目录结构可能继续调整。仓库目前没有声明开源许可证。
