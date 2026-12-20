# ACFT 应用内坐标与指针语义执行 — 2026-12-20

> 类型：快照 · 本轮后续执行 ｜ 依据：`render_dev` @ `c5301e8`（代码）及随后的文档提交 ｜ 日期：2026-12-20（Asia/Shanghai）
> 范围：按[本批计划](../plans/2026-12-20-application-coordinates.md)完成 REN-11 的 DPI/应用内坐标切片：可查询的应用内坐标、统一的指针输入语义与指针捕获；不改系统 DPI 驱动的画面/UI 尺寸，也不实现世界坐标服务。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [当前架构](../architecture.md) · [问题与状态](../issues.md) · [上一批快照](2026-12-20-run-06-verification-closure.md#summary)

<a id="summary"></a>
## 结论摘要

- **应用内坐标已定义并可查询**：一个应用一份内容坐标，原点为内容区左上角，+x 向右、+y 向下，1 单位 = 1 个 framebuffer 像素。它不是 Sandbox 的“世界坐标”，不乘系统 content scale。新增 `ApplicationPosition` 与 `WindowPosToApplicationPos`；`GetCursorPos` 以及两条鼠标移动回调路径都输出这种坐标。
- **指针语义**：未捕获时，鼠标事件的坐标与 `GetCursorPos` 的查询都是应用内坐标，Sandbox 用同一个坐标走 `AppPosToWorldPos`（原 `WindowPosToWorldPos` 改名）与 80 单位热区，画面与点击一致；捕获时 `SetCursorCaptured(true)` 进入 GLFW 的隐藏、抓取、无界虚拟位置模式，连续 `GetCursorPos` 的差值就是与显示缩放无关的相对应用坐标增量。
- **不缩放游戏内容**：没有按 `glfwGetWindowContentScale` 缩放画面或 UI；没有新增 UI 缩放设置。窗口初始宽高改为创建后的实际 framebuffer 尺寸。
- **验证**：临时 selftest 增加 6 条 `application-coordinates` checks，总数 4,177 → **4,183**；Release / Debug / ASan Release 均 0 failure。最终 Release 另跑 `--scale=10`（40,183 checks）与 `--scale=200`（800,183 checks）均通过。200% 显示缩放的实窗探针验证了未捕获与捕获路径。最终 Release / Debug clean Rebuild 均 0 warning / 0 error，默认 Sandbox 截图、Escape 和 16 字节存档 hash 正常。
- REN-11 因此从 `open` 转为 `partial`：DPI/应用内坐标切片已完成，深度测试/剔除/MSAA 等仍未做。

<a id="contract"></a>
## 应用内坐标的约定

- `ApplicationPosition { double x, y; }` 在 `Window.ixx`；`WindowPosToApplicationPos(x, y, windowWidth, windowHeight, framebufferWidth, framebufferHeight)` 把 GLFW 窗口坐标按两轴各自的 `framebuffer / window` 比例换为应用坐标，保留小数，不读 content scale。任一角尺寸 `<= 0` 时原样返回输入（没有可绘制的应用区域）。
- `GetCursorPos(window)` 返回 `ApplicationPosition`，实现从 GLFW 取原始位置、当前窗口尺寸和 framebuffer 尺寸后调用同一转换函数。`OpenGLWindow` 的普通与 customized-border 鼠标移动回调都使用同样转换后写入 `MousePosInfo`；捕获时仍返回 GLFW 的虚拟位置。
- `Window` 的 `GetWidth()` / `GetHeight()` 文档改为应用坐标范围（framebuffer 像素）。`OpenGLWindow` 创建后立即用 `glfwGetFramebufferSize` 写入实际宽高；之后的 framebuffer resize 回调仍继续更新，因此首帧与 resize 后使用同一单位。
- 名称边界：`OrthographicCamera::AppPosToWorldPos` 明确接收应用坐标；它的输出只是使用该相机的 Sandbox 的场景坐标，不是 ACFT 的公共世界坐标系。没有新增子窗口区域、世界坐标查询、场景变换或 UI 缩放接口。
- `glfwGetWindowContentScale` 仍在初始化时读入私有 `ScaleX/ScaleY`，但这两个值与画面、输入、视口、UI 尺寸都无关；显示缩放没有参与内容大小计算。本机 Windows 200% 下实测 window = framebuffer = 1660×1000、content scale = 2.0，因此窗口坐标到应用坐标保持同一数字，未随显示缩放放大内容。

<a id="capture"></a>
## 指针捕获

- 新增纯虚 `Window::SetCursorCaptured(bool)` / `IsCursorCaptured() const`，`OpenGLWindow` 用 `glfwSetInputMode(..., GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL)`；查询用 `glfwGetInputMode(..., GLFW_CURSOR) == GLFW_CURSOR_DISABLED`。默认 Sandbox 不启用捕获。
- 捕获模式隐藏并抓取系统光标，`GetCursorPos` / `MousePosInfo` 是 GLFW 的无界虚拟位置，可小于 0 或超出窗口；连续样本相减得到相对应用坐标增量。ACFT 不做过滤、累积或灵敏度换算，不对鼠标硬件 DPI / 系统指针加速做归一化。
- 用法边界：在调用方启用捕获后，以之后的最新样本作为差分起点；本轮未对切换瞬间做首帧抑制。

<a id="verification"></a>
## 自测和构建

- 临时复用上一批 selftest，加入 `TestApplicationCoordinates` 6 条检查：窗口与 framebuffer 相等时坐标不变；窗口坐标换为 framebuffer 像素；x/y 独立缩放并保留分数；任一相关尺寸为零时原样返回；给定几何下相同原始位移得到相同应用空间增量；转换为应用坐标后的点经 `AppPosToWorldPos` → VP 回到原渲染像素（含位置、旋转与 scale）。

| 运行 | checks | failures | elapsed_ms |
|---|---:|---:|---:|
| Release，`--scale=1` | 4,183 | 0 | 120 |
| Debug，`--scale=1` | 4,183 | 0 | 274 |
| ASan Release，`--scale=1` | 4,183 | 0 | 832 |
| Release，最终 `--scale=1` | 4,183 | 0 | 118 |
| Release，最终 `--scale=10` | 40,183 | 0 | 949 |
| Release，最终 `--scale=200` | 800,183 | 0 | 18,872 |

- 六次运行均 exit 0、stderr 空；ASan Release 输出 `sanitizer=asan`。所有 `camera-ren06` 的已有 23 checks 在改名后保留，整套原有检查无失败。
- 最终 Release / Debug clean Rebuild 均 exit 0、0 warning / 0 error。临时 probe 构建（含 `getenv`）不在最终构建中。日志位于 `D:\ACFT-verify-logs\appcoord-*`，不入库。

<a id="live"></a>
## 200% 显示缩放的实窗探针

- 本机显示 2560×1600、Windows AppliedDPI=192（200%）；同一 `glfw3.dll` 的隐藏窗口读到 window 1660×1000、framebuffer 1660×1000、content scale 2.0×2.0。
- **未捕获**：临时在 Sandbox 打点（已移除）。初始化 `APPCOORD_PROBE init app=1660x1000 captured=0 cursor=(1551,793)`；CUA 系统指针移动到窗口截图坐标 [820,551] 后，事件与独立查询同为 `(831,502)`；系统左键点击该点后日志为 `APPCOORD_PROBE click app=(831,502) world=(831,498)`（纵向 502 → 498 是 y 向上翻转），同时 `Sprite moved to pos [x = 831, y = 498]!`，截图可见精灵移动。
- **捕获**：带捕获环境启动，初始化 `captured=1 cursor=(831,502)`；之后系统指针移动日志中 `event` 与 `query` 相等且 `captured=1`。虚拟位置从 609→437→316→246→74→−98（应用坐标），跨出窗口仍继续累计；同一鼠标动作重复两次都得到 `delta=(-172,-50)`。Win32 `GetCursorInfo` 在捕获中返回 flags=0（光标不显示），Escape 正常退出后恢复 flags=1。
- 未捕获探针在点击后退出，继续前用同一 SHA-256 的备份恢复了 `bin/Release-windows-x86_64/Sandbox/data/pos_data.ado`；捕获探针未点击，退出后仍为 16 字节、SHA-256 `0B2A64AD…24EA92E9`。最终无插桩 Release Sandbox 的 CUA 截图正常（1638×1043，SHA-256 `039EA19C…1ECA3E`），Escape 后进程退出，存档 hash 仍为 `0B2A64AD…24EA92E9`。
- 日志：`appcoord-probe-normal.out`、`appcoord-probe-capture.out`、`appcoord-probe-*.webp`、`appcoord-final-sandbox.webp`。

<a id="boundary"></a>
## 未验证 / 边界

- 没有实际把 Windows 显示缩放从 100% 切到 200%/150%，也没有拖到另一块 DPI 不同的显示器；DPI 无关性由“content scale 不参与换算”的源码约定、6 条几何/相机 checks 与现有 200% 环境验证，不是跨缩放 A/B 量测。
- 没有测 `SetCursorCaptured(false)` 在应用运行中的恢复路径（实际测的是捕获后按 Escape 退出，退出后系统光标恢复）；没有测失焦、最小化、多窗口或长时间捕获。启用捕获的最初日志有 ±(1,2) 的虚拟位置变化，未做首帧过滤。
- 未重跑 ASan Debug；未做 TSAN/泄漏/长时间 soak。鼠标硬件 DPI、Windows 指针速度/加速和 GLFW raw mouse motion 不在本批范围；没有新的 UI 缩放设置或真实 UI 验证（UI 模块仍冻结）。
- 其余 open/partial/known debt 未动：RUN-04/05、EVT-03、MEM-07/08、GEN-04、RED-01/02，以及 REN-11 的深度/剔除/MSAA 部分。

<a id="commits"></a>
## 提交

- 代码提交：`c5301e8` — `feat: expose DPI-independent application coordinates for pointer input (REN-11)`（10 个文件，100 insertions / 12 deletions）。
- 文档提交：本快照、[本批计划](../plans/2026-12-20-application-coordinates.md)及 README / architecture / issues / plan.md 的同步更新；仅本地，未推送。
