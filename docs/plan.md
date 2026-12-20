# ACFT 下一批整理计划

> 类型：常驻 · 计划（已完成） ｜ 最近核对：`render_dev` @ `ee2971b`，2026-12-19（Asia/Shanghai）
> 来源：项目所有者于 2026-12-19 接受“文档拆分 → 收尾验证 → 下一批代码工作（EVT-02、REN-02、REN-03）”。当前事实见 [architecture.md](architecture.md)，问题状态见 [issues.md](issues.md)。
> [返回文档入口](README.md) · [文档约定](conventions.md) · [文档拆分方案](reviews/2026-12-19-doc-split.md) · [执行记录](reviews/2026-12-19-execution.md)
> 后续批次见 [2026-12-20 渲染健壮性计划](plans/2026-12-20-render-robustness.md)、[事件 API 计划](plans/2026-12-20-event-api.md)、[序列化计划](plans/2026-12-20-serialization.md)、[验证收口计划](plans/2026-12-20-verification.md)、[SER-02 修复计划](plans/2026-12-20-ser-02.md)、[工具边界收口计划](plans/2026-12-20-util-boundaries.md)、[EVT-01 计划](plans/2026-12-20-evt-01.md) 、[工具契约计划](plans/2026-12-20-utility-contracts.md) 、[REN-08 计划](plans/2026-12-20-ren-08-textures.md) 、[REN-06 计划](plans/2026-12-20-ren-06-camera.md) 与 [RUN-06 计划](plans/2026-12-20-run-06-frame-pacing.md)、[RUN-06 验证补口计划](plans/2026-12-20-run-06-verification-closure.md)、[应用内坐标与指针语义计划](plans/2026-12-20-application-coordinates.md)、[GEN-04 日志/配置契约计划](plans/2026-12-20-gen-04-contracts.md)、[RED 清理计划](plans/2026-12-20-red-cleanup.md)。

<a id="scope"></a>
## 范围与顺序

1. **文档拆分**：按[拆分方案](reviews/2026-12-19-doc-split.md)建立常驻的架构事实与问题台账，更新入口与约定；由于下一批工作已获接受，本批同时建立本计划。本步只改文档。
2. **收尾验证**：把 [build.bat](../build.bat) 的工程生成命令改为 `--cc=msc-v145 vs2022`；补做阶段 3 之后未复验的真实鼠标点击、顶部 80px 手形光标和 Debug 启动。暴露的回归先修再继续。
3. **EVT-02**：订阅表增删都在同一把锁内；分发只在短锁内复制订阅快照，释放锁后调用回调。回调内允许再次订阅、退订或分发，不持锁调用用户代码。
4. **REN-02 / REN-03**：按调用顺序改为即时绘制，不再把所有图元延迟到 `EndScene` 按无序 map 统一刷新；按布局 stride 与每批图元数计算 VBO 字节容量，EBO 覆盖同一批容量，按图元选择 GL draw mode 与索引数。
5. **回归与记录**：Release/Debug clean rebuild，默认 Sandbox 回归；按文档约定把结果写入新快照、更新 issues 状态并提交。

<a id="acceptance"></a>
## 验收标准

- [x] `architecture.md`、`issues.md`、本计划存在；`README.md` 保持 1～2 屏入口；旧快照的结论、编号、证据不改写。
- [x] 新的 `build.bat` 能生成 v145 工程；无需再手工拼 `--cc=msc-v145`。
- [x] Debug 配置能启动（进程存活、窗口标题 `Sandbox`、`Responding=True`、OpenGL 日志正常；未取得 Debug 截图/交互）。
- [x] 真实系统鼠标复验：阶段 3 后的实际鼠标左键点击仍可移动精灵；鼠标进入顶部 80px 显示手形光标、离开恢复（[鼠标复验补记](reviews/2026-12-19-mouse.md#summary)）。
- [x] EVT-02：订阅/退订与分发不数据竞争；分发快照在锁外执行；回调中可以订阅/退订/再次分发而不死锁（Debug/Release 自测通过）。
- [x] REN-02：绘制顺序等于调用顺序，不同纹理的精灵不会错采最后绑定的纹理；不再保留“伪批处理”的无序跨调用 flush。
- [x] REN-03：VBO 容量以字节计并与 EBO 索引覆盖一致；`square` 容量达到 `defaultPrimitivePerDraw` 个图元；point/line/triangle/square/cube/triangle_fan 使用各自的绘制模式与正确索引数（六图元容量边界自测无 GL 错误）。
- [x] 默认配置验收（不含鼠标）：Release 与 Debug clean rebuild 通过；Release Sandbox 启动、六帧动画、ESC 渐隐退出、保存与重启恢复通过。
- [x] 新执行快照记录变更、验证边界与仍未做项；`issues.md` 的 EVT-02 / REN-02 / REN-03 状态与证据一致。

<a id="non-goals"></a>
## 明确不做

- 不改变默认线程模型，不迁 GLFW 调用（RUN-05 仍是已知架构债）；不修未接受的其它问题。
- 不解冻 UI/Maths，也不补 RenderPipeline/FBO/Particle/Physics 功能。
- 不做真正的高性能批处理/排序系统；即时绘制优先保证顺序与纹理正确。未来需要性能时另立计划。
- 不引入长期测试框架、CI 或新的构建目标。
- 不推送远端；提交留在本地。

<a id="status"></a>
## 执行状态

| 步骤 | 状态 |
|---|---|
| 文档拆分 | 已完成，见[后续执行快照](reviews/2026-12-19-followup.md#docs) |
| build.bat 与收尾验证 | 已完成：build.bat、Debug 启动、真实系统鼠标点击与顶部手形光标均已复验 |
| EVT-02 | 已完成，Debug/Release 自测 5 项通过 |
| REN-02 / REN-03 | 已完成，Debug/Release 自测 9 项通过 |
| 回归、快照与提交 | 回归与快照完成；代码提交与随后文档提交见[后续执行快照](reviews/2026-12-19-followup.md#commits) |
