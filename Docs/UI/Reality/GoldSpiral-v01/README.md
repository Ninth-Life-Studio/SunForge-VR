# 悬炉铸日 · 金纹动效试稿 01

后续已制作[可复用 UE 金流蓝图和折角录屏](UE/README.md)。下文保留设计阶段的目标和原始画稿。

用浏览器打开 [预览页](index.html)。点画面暂停，再点 A 或 B 可保留同一时间点。滑动「线条粗细」可在 50% 到 160% 之间比较，点百分比恢复默认。客厅背景来自[项目已有的模拟房间](../v01/Room.md)。所有动画均为设计样稿，未接入 UE 或头显。

| 方向 | 运动与构图 | 纯纹样 | 客厅 |
| --- | --- | --- | --- |
| A 金缕卷云 | 亮点向左右游走，主线折回时分出细丝。大卷带小卷，中间留出可看清房间的空隙。 | [动效](A-CloudScroll.mp4) · [定帧](A-CloudScroll.jpg) | [动效](A-CloudScroll-Room.mp4) |
| B 三羽逐日 | 三道金羽错开起笔，每股沿弧线旋出，再在羽梢卷出小涡。三股呼应原日印的三足乌。 | [动效](B-SolarPlumes.mp4) · [定帧](B-SolarPlumes.jpg) | [动效](B-SolarPlumes-Room.mp4) |

## 动作与材质

- 0 至 1.4 秒，日心先亮，三道钩形火苗绕着一点白金色的光转起来。
- 约 1 至 5.2 秒，亮点沿曲线前进，后方沉成细金线。分支陆续抽出，各自收卷。客厅示意在第 2.15 秒左右让桌面跟着亮起。
- 约 5.1 至 7.6 秒，线根先碎成细屑，余光继续向卷尖移动。下一轮从空场起笔。
- 画稿以 1600 × 900 为参考，主线约 2 个画面单位，辅线约 0.7 至 1.2。白金色笔尖、淡金色线芯和窄琥珀色边缘共同构成亮度。实际头显线宽需要按视距和渲染分辨率复测。
- 桌面使用独立曲线和透视变换，按示意图中的书、杯子和果盘手工设定遮挡边界。只用来评估视觉节奏，尚未验证实机遮挡、跨墙角接续或天花板覆盖。

## UE 试做建议

1. 从空间扫描工具已验证的网格选取当前表面，取视野中心射线与网格的交点作为起笔位置。在一轮演出中固定参考网格，避免扫描刷新把已画出的线条带跑。
2. 用 [UE Spline](https://dev.epicgames.com/documentation/en-us/unreal-engine/blueprint-spline-components-overview-in-unreal-engine) 调主线，也可直接采样下方脚本的贝塞尔曲线。按弧长采样并沿相邻三角面铺设窄带。遇到墙角沿相邻面转折，跨空洞时收笔。桌面等分离物体根据距离错时起笔，避免空中连线。
3. 用 [动态材质实例](https://dev.epicgames.com/documentation/en-us/unreal-engine/instanced-materials-in-unreal-engine) 传入演出时间。顶点数据记录沿线距离、横向位置、分支时差和宽度。路径前端提亮、后端逐渐转金，退出时让消散边界沿同一方向行进。用局部坐标驱动涡心扭转，限制在已扫描区域。避免逐帧重建全屋几何。
4. 先试双面无光照材质，保留扫描工具的透视与双眼投影。当前工程关闭移动 HDR，先用分层颜色做光感。[Niagara](https://dev.epicgames.com/documentation/en-us/unreal-engine/render-module-reference-for-niagara-effects-in-unreal-engine) 仅用于少量笔尖余烬。接入时先验证一面墙，再验证墙角、桌沿遮挡和左右眼一致性，最后测帧耗。
5. 旧版的 `SunSeal.r8` 和 `Thunder.r8` 按中心距离显现，单纯换纹样无法表达沿线先后关系。可保留贴图作金属微纹理或噪声。扫描网格作为真实空间中的路径载体，不能假设投射到透视画面的普通贴花自动具备接收面。

## 调整与导出

- [paths.js](paths.js) 定义曲线控制点、卷曲半径、旋向、圈数和起笔时间。[draw.js](draw.js) 负责旋转、线宽、笔尖、散去及模拟客厅投影。
- [review.js](review.js) 默认播放预渲染视频，暂停、改变线宽或浏览器无法解码视频时使用实时画布。预览页不需要联网。
- 使用 Node.js、`@napi-rs/canvas` 和 FFmpeg。进入本目录运行以下命令。若 FFmpeg 未在 PATH 中，可通过环境变量 `SUNFORGE_FFMPEG` 指定路径。每条命令导出 1920 × 1080、60 帧/秒、456 帧的无声视频。

```sh
node export.cjs A
node export.cjs B
node export.cjs A room
node export.cjs B room
```

