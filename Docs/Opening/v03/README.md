# 《悬炉铸日》三人署名 · 第三版审片

[播放三人版片头](SunForge-Credits-Review.mp4) · [项目总监画面](Director.png) · [项目总监透明标志](Artwork/Director-Mark.png)

程序开发、美术设计依次出场，最后由项目总监收尾。总监署名上方的悬炉托起日轮，九道光芒呼应铸日台的九柱。两侧云气向外舒展，为姓名和「孔」字朱印留出空间。三位主创均独立出场，每张 4 秒，相邻两张之间留 0.3 秒黑场。

从游戏 v0.1.14 起，每张署名完全显现后多停留 0.5 秒（30 帧）。入场和消散速度不变。每张画面中间的 1.35 至 2.50 秒延长为 1.35 至 3.00 秒，光点与金尘在此期间持续移动。[时间表](Motion/timing.cjs)按每秒 60 帧定义三张署名的长度、间隔和片尾黑场。

| 时间（秒） | 画面与声音 |
| --- | --- |
| 0.00–7.80 | 九条命工作室标志和《悬炉铸日》片名，保留原版音效。 |
| 7.80–9.30 | 游戏开始播放《门外》，审片稿沿用《窗边》。画面全黑 90 帧。 |
| 9.30–13.30 | [程序开发 · 唐世一](../v02/Development.png) |
| 13.60–17.60 | [美术设计 · 田原野](../v02/Art.png) |
| 17.90–21.90 | [项目总监 · 孔祥龙](Director.png) |
| 21.90–22.40 | 保留半秒黑场，供后续衔接 MR。 |

## 重新导出

[姓名字稿](Artwork/KongXianglong.png)由内置图像生成工具参照第二版书法制作，[生成提示词](Artwork/Lettering-Prompt.txt)随稿保存。徽记、云气和光环由[本版脚本](Motion/render.cjs)绘制，角色文字、印章边框和动效复用第二版组件。依赖上一版的原始文件、Node.js、`@napi-rs/canvas` 0.1.100、Noto Serif SC 和 FFmpeg。若需指定 FFmpeg 路径，设置 `SUNFORGE_FFMPEG`。

在本目录执行下列命令，仅需静帧和透明标志时执行 `node Motion/render.cjs stills` 即可。

```powershell
$env:SUNFORGE_WORK = Join-Path $env:TEMP 'SunForge-Credits-v03'
node Motion/render.cjs
node Motion/assemble.cjs
```

预览为 1920 × 1080、每秒 60 帧，共 1,344 帧。审片配乐在最后 1 秒淡出。第三张署名在第 21.90 秒消散完毕，游戏在片尾最后 0.35 秒接入 MR 黑幕。

执行 `node Motion/export-game.cjs` 以无损复制本版视频流，仅附上第一版的片头音效，导出到 `Content/Movies/SunForgeVR/Opening.mp4`。审片配乐留在本目录，避免与游戏音乐重叠。
