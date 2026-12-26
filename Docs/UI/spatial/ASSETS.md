# 手势与物品预览资源

- 背景沿用剧本内的两张参考图，不打入 UE 包。
- `vendor/three.min.js` 为 Three.js 0.160.1，许可见 [LICENSE](vendor/LICENSE)。
- [物品提示图集](../Approved/Items-v1/rewards.png) 由内置图像生成工具生成，上下两格各为 1536 × 512。图中没有文字，标题与获得标签由界面另行渲染。
- 物品提示已在第二轮确认。独立的 [v1.0 开发参考](../Approved/Items-v1/README.md) 记录了外观、时序和 UE 接入检查项。物品动效与示范手分别实现。

## 第四轮手部模型

- [原始参考](jade/palm-reference.png)由项目方提供，保留原图。模型在掌面使用原图的 UV 贴图，手背单独着色。网格通过手腕、手掌、拇指和其余四指的截面构造，含掌心凹面、掌垫和指蹼。侧面深度与骨骼位置是依据单视图估计的，手背暂用简化材质。
- [右手 GLB](jade/SunForge-JadeHand-R.glb)含 22,102 个共享顶点、44,200 个三角面、17 根骨骼，单位为米。五指各三根骨骼，另有腕和掌。动画为 2.56 秒的单次摊掌，含 12 个关键帧。左手在演示中沿 X 轴镜像。
- [近景](jade/index.html)与[场景](index.html)共用 [renderer.js](jade/renderer.js) 的实时蒙皮、随观察方向变化的金边和腕部渐隐。通用 GLB 查看器使用内置的基础材质，边缘高光效果与网页会有差异。离线预览从 hand-data.js 读取 GLB 的相同字节，浏览器无需本地服务器。
- 在仓库根目录用 `node Docs/UI/spatial/jade/tools/sculpt.cjs` 可重建 GLB 及网页数据。生成器依赖现有的 Three.js 与 [glb.cjs](jade/tools/glb.cjs)。修改模型后请同步更新两个文件。
- 样稿只做视觉选型，不能直接代替 PICO 手部追踪骨架或作为移动端面数预算。UE 接入时要复核掌向、左右手、骨骼映射、双眼深度、边缘高光和透明排序。

## 图集生成提示原文

Create one beautiful commercial-quality original game GUI sprite sheet with a real transparent background, 1536 x 1024 landscape. It has EXACTLY TWO different wide horizontal ornamental item-acquisition cartouche designs stacked vertically with plenty of transparent negative space between them, no overlap. Each symmetrical design occupies 92% canvas width and at most 36% canvas height, centered at y=25% and y=75%. No text, no icons in the middle, no human. These are two distinct ethereal material effects for a high-end Chinese mythological fantasy VR game, rendered in polished luminous realistic 3D with painterly refinement and exceptionally fine elegant detailing. Organic, tapering ends, no rectangular box, no bars, ribbons, no labels. IMPORTANT about BOTH: The central 44% of the total width and 38% of each design's individual height should be a softly shaded unobstructed negative area with material in it (not a hole), leaving ample room to overlay 4 big Chinese characters later. Keep main decorative detail toward left and right, fading off with small wisps on the ends, so it reads clearly even at distance. Top sprite: a soft tapered bank of floating luminous IVORY-WHITE celestial clouds, with wrapping, streaming wisps of mist, delicately undulating, illuminated by the sunset in heaven. It is formed from the clouds themselves. Beautiful restrained East Asian sculpted auspicious ruyi cloud whorls on the side edges merging with the soft billows. A few delicate fluid strands of polished Chinese gold tracing flowing curves, and small touches of pale celadon jade near the ends. No dark plate, central empty area is very light warm nearly white mist, solid enough to host dark text. Very airy. Bottom sprite: a slender, magical elongated sheet of translucent icy midnight BLUE crystal with jagged broken ends, gorgeous clusters of aquamarine frost and a few sharp clear glacial crystals jutting up at each end, white frosty branching dendrites and thin icy blue cracks tapering toward the center, very fine icy dust. Formed naturally out of ice. Central empty text zone is even, smooth deep dark navy blue glacial glass, suitable for overlaying white text. A few frosty silver slivers along outer edges. No gold in this second design. Both floating individually, alpha transparent everywhere outside the cloud and ice shapes. NO writing, NO fonts, NO inscriptions, no jewels in center, no texture samples or boxes, no borders along canvas, no logo, no vignette, no backdrop.
