# ACFT REN-08 执行：多行 Atlas UV 与 RGBA 归一化 — 2026-12-20

> 类型：快照 · 本轮后续执行 ｜ 依据：`render_dev` @ `2c01438`（代码）及随后的文档提交 ｜ 日期：2026-12-20（Asia/Shanghai）
> 范围：按[本批计划](../plans/2026-12-20-ren-08-textures.md)与所有者确认的方案，修 REN-08 的剩余两项：多行图集 UV、非 RGBA 加载归一化（非 RGBA 源记警告）。
> [返回文档入口](../README.md) · [文档约定](../conventions.md) · [当前架构](../architecture.md) · [问题与状态](../issues.md) · [上一批快照](2026-12-20-utility-contracts.md#summary)

<a id="summary"></a>
## 结论摘要

- **REN-08 已修（resolved）**。所有者回复：“按你推荐的处理方式来，同时我觉得非rgba可以记日志警告”。
- **多行 Atlas UV**：[Atlas.cpp](../../ACFT/src/Rendering/Atlas.cpp) 的 V 行带改为按写入顺序：第 `m_CurrentRow` 行占 `[row / rows, (row+1) / rows]`，不再把行倒序；水平 U 与布局不变，单行 6×1 素材结果不变。
- **RGBA 归一化**：[Image.cpp](../../ACFT/src/Rendering/Image.cpp) 调 `stbi_load(..., 4)`；成功时 `m_Channels` 固定为 4，数据为 RGBA；`channels_in_file` 的源通道数不等于 4 时 `ACFT_LOG_WARN`（含路径和通道数），并继续完成转换。失败仍 warn、返回空数据、通道数为 0。
- **验证**：临时 selftest 新增 **8 checks**（`ren08-textures`），总数 **4,135 → 4,143**；Release / Debug / ASan Release 均 0 failure，Release `--scale=10` 为 40,143 checks。最终 Release / Debug clean Rebuild 0 error / 0 warning，Sandbox 截图、Escape、16 字节存档正常。

<a id="ren-08-uv"></a>
## 多行 Atlas UV

- 原公式为 `min_v = (rows - row - 1) / rows`、`max_v = (rows - row) / rows`。`Atlas` 按 `m_CurrentRow` 顺序把图片数据写进 CPU 缓冲；`glTextureSubImage2D` 把第一行数据当作纹理最底部（GL 的 v 从底部起），所以 row 0 实际占低 V 带，而旧公式把它映射到高 V 带。单行时 `0..1` 完全相同，故 Sandbox 6×1 资源一直看不出问题。
- 新公式：`min_v = float(m_CurrentRow) / m_MaxVerticalTextures`、`max_v = float(m_CurrentRow + 1) / m_MaxVerticalTextures`。`min_u/max_u`、列为满后换行的布局、`TextureInfo` 与 `Sprite` 的 UV 顶点顺序都不变；`DrawSprite` 仍把 `max_v` 给上边顶点。
- **新增回归**：临时生成 4 张 2×2 灰度 PGM，值依次为 1..4、5..8、9..12、13..16；`Atlas(2,2)` 逐张 `AddTexture` 后，四个 `TextureInfo` 的 U/V 严格等于 (0/0.5)×(0/0.5) 的四个组合（8 项 UV 边界逐项检查）。再按每个 UV 中点从 `Atlas::GetInternalData()` 取一个像素，四块应分别读到 `4 / 8 / 12 / 16`，全部一致；旧 V 映射会让第一块读到别的行带。

<a id="ren-08-rgba"></a>
## 非 RGBA 加载与警告

- [Image.cpp](../../ACFT/src/Rendering/Image.cpp) 的 `stbi_load` 第五个参数由 `0`（保持源通道数）改为 `4`（请求 RGBA）；实际源通道数写到局部 `source_channels`，成功时 `m_Channels=4`。1 通道（灰度）转为 R=G=B=源值、A=255；3 通道（RGB）转为源 RGB、A=255，数据不再越界或把图集按错误字节数拷贝。
- 源通道 `source_channels != 4` 时打印 warn，例如本轮实际输出：
  `[Image] Image "verify_tmp/ren08\g0.pgm" has 1 source channel(s); converted to RGBA on load.`
  `[Image] Image "verify_tmp/ren08\rgb.ppm" has 3 source channel(s); converted to RGBA on load.`
  4 通道的 `Sandbox/resources/imgs/enemy_left_0.png` 加载正常且不打印该警告。所有测试日志均作为本轮临时 selftest 的输出捕获，没有新增常驻日志。
- **新增回归**：1 通道 PGM 加载后 `GetChannels()==4` 且 4 个像素逐字节为灰度值复制三份加 alpha=255；3 通道 PPM 加载后 2 个像素逐字节为 `[255,0,0,255]`、`[0,255,0,255]`；现有 4 通道 PNG 仍可加载；2×2 Atlas 接受四张归一化图片。
- 加载失败时仍走 failure warn，`m_Data=nullptr`、`m_Channels=0`；`Atlas::AddTexture` 与 `GLTexture` 既有的空/非 RGBA 防御检查保留。`flip_vertically` 的全局 stb 标记、Image 的移动语义、`GetChannels()` 返回归一化通道数（4）是本轮明确接受的约定。

<a id="verification"></a>
## 构建与最终验证

- 在上一轮保存的 `VerifySelftest.cpp` 上新增 `TestTextureAtlas()`，临时放到 `Sandbox/src`、在 `Sandbox.cpp` 的 main 最前调用 `RunACFTVerifySelftest(argc, argv)`；重新 premake 后运行，测完删除临时源、恢复 `Sandbox.cpp` 并重新 premake。最终工程没有 `VerifySelftest` 残留，未引入常驻测试框架。

| 运行 | scale | checks | failures | 耗时 |
|---|---:|---:|---:|---:|
| Release，普通 | 1 | 4,143 | 0 | 119 ms |
| Release，普通 | 10 | 40,143 | 0 | 1,055 ms |
| Debug，普通 | 1 | 4,143 | 0 | 319 ms |
| Release，MSVC ASan（同前轮临时 `EnableASAN` + 关闭容器注解环境） | 1 | 4,143 | 0 | 920 ms |

- 四次运行 exit 0、stderr 空；ASan 输出 `sanitizer=asan`，没有报告；stdout 中分别出现上列 1 通道、3 通道的两条 `converted to RGBA` warn，4 通道 PNG 无该 warn。
- 复原生产源后 Release / Debug clean Rebuild 均 exit 0、**0 error / 0 warning**（`Sandbox.exe` 时间 14:58:28 / 14:59:25）；临时 Release / Debug / ASan 带测试构建也无 warning/error。
- 最终 Release Sandbox：stdout `[14:59:29] [OpenGL] OpenGL Version: 4.6.0 NVIDIA 581.94`，CUA 截图可见蓝底精灵（与上轮 smoke 截图一致）；窗口定向 Escape 后进程退出，`data/pos_data.ado` 14:59:36 写入 16 字节，SHA-256 仍为 `0B2A64AD…24EA92E9`（解码 `x=608, y=753`）。

<a id="boundary"></a>
## 未做 / 仍未验证

- 新增图集回归验证到 CPU 侧 `Atlas::GetTextureInfo` / 内部像素数据与 UV 的对应；**没有**另做真实窗口上的双行图集屏幕截图/像素回读。最终默认 6×1 Sandbox 的启动、截图、退出和存档照常通过。
- 归一化只覆盖 `Image` 正常文件加载路径（stb_image 支持且可解码的格式）；没有新增构造/写入自定义像素的 API，没有改 `flip_vertically` 语义，也没有把滤镜/alpha 语义扩展成其它约定。
- 本轮没有重跑 ASan Debug 或 `--scale=200` 长时，也没有 TSAN/泄漏统计；其它未验证边界与 [issues.md](../issues.md#unverified) 一致。`EVT-03`、`MEM-07` 等其它 open/partial 项未改。

<a id="commits"></a>
## 提交

- 代码提交：`2c01438` — `fix: correct multi-row atlas UV and normalize RGBA loads (REN-08)`（[Atlas.cpp](../../ACFT/src/Rendering/Atlas.cpp)、[Image.cpp](../../ACFT/src/Rendering/Image.cpp) 共 2 文件）。
- 文档提交：本记录、[本批计划](../plans/2026-12-20-ren-08-textures.md)与 issues/architecture/README 的同步更新；仅本地，未推送。
