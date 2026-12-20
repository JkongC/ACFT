# ACFT 下一批计划：REN-08 多行图集 UV 与非 RGBA 归一化 — 2026-12-20

> 类型：常驻 · 计划（已完成） ｜ 最近核对：`render_dev` @ `2c01438`（代码基线），2026-12-20（Asia/Shanghai）
> 来源：2026-12-20 提议下一步做 REN-08；所有者回复“按你推荐的处理方式来，同时我觉得非rgba可以记日志警告”，即采用“多行 UV + Image 加载统一转 RGBA”，并对非 RGBA 源记 warn。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [架构事实](../architecture.md) · [问题与状态](../issues.md)

<a id="scope"></a>
## 范围与顺序

1. **多行 Atlas UV**：`Atlas::AddTexture` 的 V 波段按已上传的数据行顺序计算：第 `row` 行（= `m_CurrentRow`）占 `[row/rows, (row+1)/rows]`，不再使用 `rows-row-1` 的倒序映射。单行图集结果不变；保留按列递增、满列换行的布局与 `TextureInfo` 结构。
2. **Image 归一化为 RGBA**：`Image::InitImage` 调 `stbi_load(..., 4)`；成功时把 `m_Channels` 置 4、`m_Data` 是 RGBA 字节；通过 `channels_in_file` 的原始通道数，若 != 4 就 `ACFT_LOG_WARN`（含路径与源通道数），但继续加载转换后的 RGBA。加载失败仍 warn、`m_Data=nullptr`、`m_Channels=0`，后续 Atlas/GLTexture 的检查继续拒绝空或非 RGBA 数据。
3. **验证与记录**：临时 selftest 生成内存/临时 PGM/PPM 文件，验证 1/3 通道图片转换后的 RGBA 字节与通道数、2×2 Atlas 四个槽位的 U/V 波段以及旧公式会失败的倒序对照；复用 Release / Debug / ASan Release 与最终 clean Rebuild；写快照并更新 issues/architecture/README。

<a id="acceptance"></a>
## 验收标准

- [x] 2×2 Atlas 的四个 TextureInfo 的 U/V 波段与写入顺序一致；旧 `rows-row-1` 公式在测试中会失败。
- [x] 灰度（1 通道）与 RGB（3 通道）图片加载后 `GetChannels()==4`，RGBA 数据逐像素正确；stdout 出现包含路径与源通道数的 warn；4 通道 PNG 仍正常。
- [x] 空/失败图片行为不变；原有事件/工具/序列化/对象池/队列回归全部通过（预期 4,135 → 更多 checks，0 failure）。
- [x] 复原生产源后 Release / Debug clean Rebuild 0 error / 0 warning；最终 Sandbox 截图有精灵、Escape 退出与 16 字节存档正常。
- [x] issues / architecture / README / 快照一致；旧快照不改写；仅本地提交。

完成记录见[REN-08 执行快照](../reviews/2026-12-20-ren-08-textures.md#summary)。

<a id="non-goals"></a>
## 明确不做

- 不新增 Image 的路径/自定义内存构造或外部 RGBA 写入接口；只改正常加载路径。
- 不改 `flip_vertically` 的调用语义；不改 Sprite 的 UV 顶点顺序/Quad 布局。
- 不恢复已删除的 Vertex Color/Texture 路径；不解冻 UI/RenderPipeline；不修其它 open 项。
- 不引入常驻测试框架或 CI，不推送远端。
