# ACFT 下一批计划：应用内坐标与指针语义 — 2026-12-20

> 类型：常驻 · 计划（已完成） ｜ 最近核对：`render_dev` @ `c5301e8`（代码），2026-12-20（Asia/Shanghai）
> 来源：所有者于 2026-12-20 澄清显示缩放需求：内容/UI 的像素大小由游戏设置决定，不跟随系统显示缩放；ACFT 只提供每个应用自己的可查询“应用内坐标”，不把“世界坐标”当作框架公共坐标。上一批见 [RUN-06 验证补口计划](2026-12-20-run-06-verification-closure.md)。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [架构事实](../architecture.md) · [问题与状态](../issues.md)

<a id="scope"></a>
## 范围与顺序

1. **定义应用内坐标**：每个应用窗口一份内容坐标；原点为内容区左上角，+x 向右、+y 向下，1 单位 = 1 个 framebuffer 像素。它不是 Sandbox 的“世界坐标”，也不乘系统 content scale。
2. **统一指针查询与事件**：新增 `ApplicationPosition` 和 `WindowPosToApplicationPos`；把 GLFW 窗口坐标映射到 framebuffer 像素（两者不同时按各自轴缩放，任何尺寸不为正时原样返回）。`GetCursorPos`、`MousePosInfo`（普通与无边框路径）都返回应用内坐标；窗口初始尺寸改为创建后的实际 framebuffer 尺寸。
3. **相机命名边界**：`OrthographicCamera::WindowPosToWorldPos` 改为 `AppPosToWorldPos`，明确输入是应用内坐标，输出仅是该相机所属 Sandbox 的场景坐标方法，不是 ACFT 的通用世界空间。Sandbox 的 80 单位顶部热区继续用应用像素判断。
4. **捕获模式**：`Window::SetCursorCaptured(bool)` / `IsCursorCaptured()`，底层用 `GLFW_CURSOR_DISABLED`（隐藏、抓取、虚拟位置无界）。捕获中 `GetCursorPos` 返回虚拟位置，连续结果相减就是相对增量；不自动改灵敏度，不引入原始输入或硬件 DPI 处理。默认 Sandbox 不主动启用捕获。
5. **验证**：新增 6 条纯数学/相机往返 checks（总数 4,177 → 4,183），跑 Release / Debug / ASan Release、Release `--scale=10` / `--scale=200`；在 200% 显示缩放的实窗上验证未捕获的“指哪打哪”、捕获后的相对增量与隐藏光标，复原后 clean Rebuild 和默认 Sandbox 回归。
6. **记录**：新增计划与快照，更新 issues（REN-11 的 DPI 切片）、architecture、README；旧快照不改写，仅本地提交。

<a id="acceptance"></a>
## 验收标准

- [x] 应用内坐标定义、`ApplicationPosition`、`WindowPosToApplicationPos`、`GetCursorPos` 和两个 MousePosInfo 回调路径一致；初始应用尺寸取实际 framebuffer。
- [x] 显示内容尺寸不增加随系统显示缩放变化的逻辑；未新增 UI 内容缩放设置，未实现任何世界坐标/子窗口区域接口。
- [x] `SetCursorCaptured` / `IsCursorCaptured` 可用；捕获时实际隐藏光标、虚拟位置无界，连续相同动作产生相同应用坐标增量；退出后光标恢复。
- [x] 新增 6 checks、全套 4,183 checks 在 Release / Debug / ASan Release 通过，Release `--scale=10` / `200` 通过；最终 Release / Debug clean Rebuild 0 warning / 0 error。
- [x] 200% 实窗探针：未捕获事件/查询 (831,502) 一致，点击产生相机坐标 (831,498)；捕获日志为 unbounded 虚拟位置并记录相对增量。
- [x] 默认 Sandbox 复原后截图正常、Escape 退出、16 字节存档 hash 不变；文档交叉链接可解析，仅本地提交。

完成记录见[应用内坐标与指针语义执行快照](../reviews/2026-12-20-application-coordinates.md#summary)。

<a id="non-goals"></a>
## 明确不做

- 不按 content scale 缩放画面或 UI，不新增 UI 缩放设置；不改变窗口是否随 DPI 自动调整大小。
- 不实现世界坐标通用服务、子窗口区域、场景映射；`AppPosToWorldPos` 只保留既有相机反算的边界更名。
- 不处理鼠标硬件 DPI、Windows 指针加速/速度设置或 GLFW raw mouse motion；不改其它 open 项（EVT-03、MEM-07、GEN-04、RED 等）。
- 不实际切换系统缩放或跨显示器拖动做 A/B 量测；不新增常驻测试框架/CI，不推送远端。
