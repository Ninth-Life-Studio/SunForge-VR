# 《悬炉铸日》片头署名 · 第二版审片

[播放带《窗边》的完整预览](SunForge-Credits-Review.mp4) · [程序开发](Development.png) · [美术设计](Art.png)

每张署名只出现一位主创。姓名用暖白金色行楷，配同姓朱印，职务用宋体。程序开发的日轮沿浑仪刻度展开，背景是一张星图。美术设计的日轮从山脊间露出，远处留几只飞鸟。两幅画的姓名位置保持一致，退场时笔画向右散成微小火星。

| 片头时间 | 画面与声音 |
| --- | --- |
| 0.00 至 7.80 秒 | 九条命工作室标志、项目标志，沿用第一版素材和音效。 |
| 7.80 至 9.30 秒 | 项目标志片段结束，立即播放《窗边》。保留整整 1.5 秒黑场。 |
| 9.30 至 12.80 秒 | [程序开发 · 唐世一](Artwork/Development-Mark.png) |
| 12.80 至 13.10 秒 | 短暂黑场，音乐继续。 |
| 13.10 至 16.60 秒 | [美术设计 · 田原野](Artwork/Art-Mark.png) |
| 16.60 至 17.10 秒 | 黑场。仅审片稿在最后 1 秒收掉配乐。 |

## 素材与复现

- 两张独立的透明标志均为 1440 × 960，静帧为 1920 × 1080。书法姓名取自[透明字稿](Artwork/Credits.png)，由内置图像生成工具制作，[字稿提示词](Artwork/Lettering-Prompt.txt)随稿保存。图案、印章、岗位、背景和动效由 [Motion](Motion/) 中的脚本绘制。
- 在本目录运行下列命令。需 Node.js、`@napi-rs/canvas` 0.1.100、Noto Serif SC 及支持 libx264 和 AAC 的 FFmpeg。若 FFmpeg 未加入系统路径，将 `SUNFORGE_FFMPEG` 指向可执行文件。只需重出静帧和透明标志时用 `node Motion/render.cjs stills`。
- 输出依赖[第一版片头](../v01/SunForge-Opening.mp4)、[独立项目标志](../v01/SunForge-Logo.mp4)和[已选音乐《窗边》](../../UI/Reality/v01/Audio/A-Window.wav)。合成时分开读取片头和纯项目标志，避开第一版末尾提前出现的双人署名。

```powershell
$env:SUNFORGE_WORK = Join-Path $env:TEMP 'SunForge-Credits-v02'
node Motion/render.cjs
node Motion/assemble.cjs
```

## 后续接入游戏

本版仅用于评审。预览 MP4 已混入配乐，不能直接替换运行时影片，否则会与 UE 的音乐重叠。确认后需另导只含片头音效的影片，在 `SunForgeRealityCue.cpp` 中将配乐起点从 7.10 秒调整到 7.80 秒，保持《窗边》跨入 MR 连续播放。原来 11.52 秒起显示的全黑遮罩也要移到第二张署名结束后，避免盖住主创姓名。
