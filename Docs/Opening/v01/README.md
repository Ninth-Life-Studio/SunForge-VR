# 《悬炉铸日》动态标志与片头 · 第一版

[5 秒项目标志](SunForge-Logo.mp4) · [12 秒完整片头](SunForge-Opening.mp4) · [静帧](SunForge-Key.png) · [透明底中文题字](Artwork/SunForge-Gold.png)

![项目标志无声循环](SunForge-Logo.webp)

## 画面与声音

| 片头时间 | 内容 |
| --- | --- |
| 0 至 3 秒 | 九条命工作室原标淡入、停留、淡出。中英文名称独立排版，原图见 [NinthLife.png](Artwork/NinthLife.png)。 |
| 约 3 至 7.5 秒 | 锻击点亮「悬」的起笔，金光向右推进，光环上有九处刻度。「日」字中横的火光短暂亮起，笔画随后自左向右脱落，灰烬顺势向右飘散。 |
| 约 7.5 至 11.5 秒 | 程序开发 · 唐世一，美术设计 · 田原野。策划姓名待补，当前画面只呈现已确认的两位。 |
| 最后半秒 | 黑场留给序章「受牒」。序章的提示音、玉简和语音未放入片头。 |

MP4 为 1920 × 1080、60 帧每秒，含立体声音效，无内嵌配乐。WebP 只用于快速查看节奏。PICO 版在 `L_Opening` 播放到第 7.1 秒时单独播放《窗边》。影片结束后接入[真实房间与地点题字](../../UI/Reality/v01/README.md)，再回到 `L_Startup`。游戏使用[单独的运行时副本](../../../Content/Movies/SunForgeVR/Opening.mp4)，重新导出预览不会自动覆盖游戏片头。

## 继续调整

- [排版与署名](Motion/layout.cjs)中的 `names` 控制主创名单。新增一项后，各列会重新居中。
- [画面](Motion/title.cpp)控制金箔显影、光环、火星与飞灰。换题字时须重新核对「日」字中横处的高光位置。
- [声音](Motion/mix.cjs)单独控制锻击位置、炉火、消散声和署名尾音。原始音效位于 `Sound/`。
- 如需复现，在本目录打开 Visual Studio x64 开发人员命令提示符，执行 `Motion\render.cmd`。脚本会重写本版的两个 MP4、关键帧与 WebP。需要支持 AVX2 的处理器、Node.js、可解析的 `@napi-rs/canvas`（本版为 0.1.100）、Noto Serif SC、Palatino Linotype 和支持 libx264 与 libwebp_anim 的 FFmpeg。可通过 `SUNFORGE_FFMPEG` 指定 FFmpeg 路径，`SUNFORGE_WORK` 指定中间文件目录。
