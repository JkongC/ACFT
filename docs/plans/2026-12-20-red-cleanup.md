# ACFT 下一批计划：RED-01/02 残留清理收口 — 2026-12-20

> 类型：常驻 · 计划（已完成） ｜ 最近核对：`render_dev` @ `8852c22`（代码），2026-12-20（Asia/Shanghai）
> 来源：所有者于 2026-12-20 接受下一批清理 RED-01/02 的残留候选：只处理可确认没有引用/行为依赖的项，不改行为或线程模型。上一批见[GEN-04 计划](2026-12-20-gen-04-contracts.md)。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [架构事实](../architecture.md) · [问题与状态](../issues.md)

<a id="scope"></a>
## 范围与顺序

1. **盘点**：按原[2026-12-19 问题清单](../reviews/2026-12-19.md#findings)的 RED-01/RED-02 候选和当前 `issues.md` 摘要逐项查全仓引用、是否参与构建、可观察行为及是否属于冻结模块；删前再确认一次。
2. **删除已确认的死文件和死 API**：`ACFT/include/ACFTEngine.h` 旧副本（`ACFT/src/ACFTEngine.h` 仍被 Sandbox include）、空实现 `ACFT/src/Application.cpp`、无消费者模块 `ACFT/src/Base_glm.ixx`；`Application::AppExisted`/`s_AppCreated`；`Renderer` 的 `SetPrimitive` 及 `OpenGLRenderer::m_CurrentPrimitive`；`Atlas::AddTexture(Image&&)` 转发重载。删除后更新生成的工程再构建。
3. **保留并记录边界**：`ACFT/src/ACFTEngine.h`（当前入口头）、`Reflection.h`（被冻结 Maths include，GEN-05）、`ScrollCallback`/`SCROLL`（EVT-01 已恢复使用）、`Renderer::CleanRenderer`（清理期仍调用）、Image 的复制/移动修复、MEM-05 后的指针辅助和 `m_ElementCount`（冻结 UI）等；不再把已修复或已使用的项当作 RED 候选。
4. **验证**：重新 premake → Release / Debug / Dist clean Rebuild；用上一批的临时 selftest（4,201 checks，不新增常驻测试）做 Release / Debug / ASan Release 与规模回归；默认 Release Sandbox 的 CUA 截图 / Escape / 存档 hash 回归。
5. **记录**：新增本计划与执行快照，更新 issues（RED-01/02 状态与已解决项）、architecture、README、plan.md；只本地提交，不推送。

<a id="acceptance"></a>
## 验收标准

- [x] 每个原 RED-01/02 候选都有“删除 / 保留 / 已在前批修复”的最终处置与当前引用依据。
- [x] 确认删除的文件和 API 全仓无引用；删除后重新生成工程，Release / Debug / Dist clean Rebuild 0 error / 0 warning。
- [x] `ACFT/src/ACFTEngine.h`、冻结 Maths 的 `Reflection.h` 和其余有用途项保留，不因清理破坏现有行为。
- [x] 既有 4,201 checks 在 Release / Debug / ASan Release 及规模运行中通过；默认 Release 实窗截图、Escape、16 字节存档 hash 正常。
- [x] RED-01 / RED-02 在 issues 中转为 `resolved`；文档链接可解析；工作树干净且只本地提交。

完成记录见[RED 清理执行快照](../reviews/2026-12-20-red-cleanup.md#summary)。

<a id="non-goals"></a>
## 明确不做

- 不改变默认线程模型、事件/内存语义、相机/渲染行为或配置；不碰 `EVT-03`、`MEM-07/08`、`RUN-04/05`、`REN-11` 等其它 active 项。
- 不为“用完所有未用代码”做全仓删除；不改 UI/Maths/RenderPipeline/FBO 等冻结草稿，不恢复已删模块或历史代码。
- 不新增常驻测试框架、CI 或功能开关；不推送远端。
