# ACFT 下一批计划：渲染与生命周期健壮性 — 2026-12-20

> 类型：常驻 · 计划（已完成） ｜ 最近核对：`render_dev` @ `9148bbc`（代码基线），2026-12-20（Asia/Shanghai）
> 来源：项目所有者于 2026-12-20 授权继续自主推进；按[issues.md](../issues.md)选择与渲染主路径最相关的下一批。上一批计划见[plan.md](../plan.md)（已完成）。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [架构事实](../architecture.md) · [问题与状态](../issues.md) · [上一批计划](../plan.md)

<a id="scope"></a>
## 范围与顺序

1. **REN-05（shader 健壮性）**：在窗口创建时明确请求 OpenGL 4.5 兼容上下文（匹配 DSA 纹理调用与 `#version 420 core`）；编译/链接失败要记录具体日志并返回无效标识，不把错误程序塞进缓存；显式把 sampler `u_Texture` 设为纹理单元 0；uniform 名传 `glGetUniformLocation` 时保证 NUL 终止；`ShaderLib` 增加清理入口并在渲染上下文清理时复位，`Init` 容忍缺失/空 shader 目录。
2. **REN-07（顶点布局）**：保持当前唯一的合法布局 `VertexPos + VertexUVCoords`（Pos3+UV2、stride 20）。删除未接线且会错位的 ColorRGB/ColorRGBA/VertexTexture 顶点属性路径；`Vertex::GetSize()` 改为按现存组件计算，不再用会重复累加的成员；修复拷贝/PushVertex 的大小语义，使 `Tesselator::PushVertex` 可用。`GLVertexBuffer::Submit` 只写该布局允许的属性。
3. **RUN-07（退出期引用）**：Sandbox 不再保存指向 `Renderer` 单例内部的 `Ref<Renderer>&`；`MyLayer` 持有自己的强引用副本，退出顺序仍为先释放 App/Layer 再释放 Renderer。
4. **回归与记录**：Release/Debug clean Rebuild、默认 Sandbox 启动/动画/真实系统鼠标点击/ESC/保存恢复；写 2026-12-20 新快照，更新 issues 的状态，提交本地 Git。

<a id="acceptance"></a>
## 验收标准

- [x] REN-05：上下文请求 4.5 兼容 profile 后默认 Sandbox 仍正常渲染；编译/链接有显式状态检查与信息日志，失败返回 0 且不缓存无效程序；`u_Texture` 被显式设到单元 0，非 NUL 结尾的 uniform 名也能查询；`ShaderLib::Cleanup` 清空缓存并复位状态。
- [x] REN-07：`Vertex` 只保留 Pos+UV 路径；`GetSize()` 不再随重复 Set 累加；拷贝构造与 `Tesselator::PushVertex` 后大小正确；临时自测通过 `PushVertex` 提交并绘制一个 quad。
- [x] RUN-07：`MyLayer` 不再持有 `Ref<Renderer>&`；默认退出仍完成 `SavePos`，Release 正常退出。
- [x] Release 与 Debug clean Rebuild 退出码 0、0 error / 0 warning；Release 默认 Sandbox 启动、六帧动画、真实系统左键点击移动、ESC 退出、存档与重启恢复通过。
- [x] 新快照、README/architecture/issues 的状态一致；旧快照不改写；本轮提交本地 Git（未推送）。

执行结果见 [2026-12-20 渲染与生命周期健壮性执行快照](../reviews/2026-12-20-render-robustness.md#summary)。

<a id="non-goals"></a>
## 明确不做

- 不合入其它 open 项（SER-01、MEM-05～08、EVT 的其它项、REN-06/08/11 等）；`RUN-05` 继续是已知架构债，UI/Maths 继续冻结。
- 不新增 shader 文件/热重载/完整校验框架；不启动 RenderPipeline/FBO；不做真正的批处理系统。
- 不为删除的顶点属性路径保留兼容 API──当前仓库内无消费者，Git 可恢复。
