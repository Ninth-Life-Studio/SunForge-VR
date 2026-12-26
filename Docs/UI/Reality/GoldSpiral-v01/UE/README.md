# 可复用金流 · BP_GoldFlow

[金缕卷云 · 直角墙](GoldFlow-A.mp4)　[三羽逐日 · 直角墙](GoldFlow-B.mp4)

两段视频来自 UE 5.9 桌面渲染，均为 1920 × 1080、30 帧/秒、7.6 秒。测试墙由 1,440 个三角形组成，两面夹角 90°。蓝灰色三角形只用来观察贴合位置。视频保留早期的自动消散方式。PICO 的首轮对比已选 B「三羽逐日」，保留正反两种卷向。独立测试版 0.1.1 起让金纹长完后留在原处。

## 在场景里使用

1. 在内容浏览器打开 `/Game/SunForgeVR/Shared/VFX/GoldFlow/`，把 **BP_GoldFlow** 拖进关卡。没有指定目标时，仅预览金线自身。默认纹样是 `DA_CloudScroll`，把 **Pattern** 换成 `DA_SolarPlumes` 就可以使用另一套。
2. 将 Actor 原点靠近希望起笔的表面，让本地 +X 朝向表面，+Y 沿画面向右，+Z 向上。保持 Actor 缩放为 1，用 **Span** 控制原稿宽度，单位为厘米。**Surface Offset** 是防止深度闪烁的微小偏移，默认 0.15 厘米。
3. 把 **Surface Actor** 设为目标物体。优先读取第一个程序网格组件，也支持打开 **Allow CPU Access** 的静态网格 LOD 0。更换几何后点击 **Rebuild**。若物体会整体移动，可把金流附加为其子物体。直接传程序网格可用 **Conform To Component**，传世界坐标顶点和三角形索引可用 **Conform To Triangles**。
4. 调整 **Gold**、**Thickness**、**Speed**、**Loop** 和 **Auto Play**。**Preview Time** 控制编辑器定格时刻。运行时调用 **Set Style** 改颜色、粗细，**Play From Start** 重播，**Seek** 指定秒数和播放状态，**Clear Flow** 清除并停止跟随。改变纹样和尺寸后需重新贴合。
5. 要保持金纹，请在绑定前勾选 **Hold After Growth**，再执行 **Rebuild** 或重新绑定。此选项优先于 Loop，整幅笔画长完后仅保留沿线流光。保留到主动清除、重新绑定或退出场景。
6. 桌面与墙面若彼此分离，分别放置一个实例。两者可以共享纹样和主材质，实例独立计时。

## 空间扫描

独立预览工具负责申请空间权限、启动扫描、保持透视及主投影，并把金流原点放到视线与网格的交点。这个 Actor 不会自行开启传感器、切换透视或存储房间数据。金流仅保留在资源目录和预览工具中。正式开场已停用旧版日印和云雷纹。

| 蓝图节点 | 行为 |
| --- | --- |
| Conform To Room | 从已经运行的 Android 空间扫描读取一帧，固定到本次演出。找不到可用面时返回 false 并隐藏。 |
| Follow Room | 开始跟随，默认每 0.75 秒检查一次，限制在 0.25 至 10 秒。仅网格版本或 Actor 变换变化时重算。重算保留播放秒数，丢失表面时隐藏，重新获得后续播。 |
| Stop Following Room | 固定最近的结果，播放继续。手动重新绑定其他网格也会退出跟随。 |

表面从距离 Actor 原点最近的有效三角形开始，沿共边展开，0.05 厘米内的重复点会焊接。断开的网格不会被连接，未扫描的空洞不补面。强曲率、闭环或多面共边可能产生形变或局部缺口。重新扫描可能改变起笔面。对于一次短演出，优先取一帧稳定网格。

## SunForge Gold 独立头显测试

在仓库根目录按 [Android 打包说明](../../../../../README.md) 运行 `Tools/Build-Pico.ps1`，加上 `-GoldPreview`。默认输出在仓库同级的 `Builds/SunForgeVR/GoldPreview-v02/Android_ASTC/`。独立包名为 `com.NinthLifeStudio.SunForgeGold`。不要同时指定 `-MeshPreview`。

1. 首次启动允许「空间数据」。先看向一面墙，等青色线框覆盖目标，保持头部朝向稳定约半秒。程序使用头显正前方的射线，中心落在小孔时才检查周围约 5° 内的扫描面。
2. 线框隐藏后，三羽逐日会在选中的网格上长出来并保持。第一处开始后约 8 秒，转向相距较远的桌面、墙面或天花板，朝着新位置停约 1 秒，观察第二处能否长出金纹。回头检查第一处仍然完整。
3. 每处使用选中时的网格，后续扫描不会移动已有金纹。邻近区域去重，本次最多同时保留 6 处。不会自动清除较早的纹样，重新启动应用后重新扫描。
4. `adb logcat -s SunForgeMR` 下查看 `gold ready`、`gold bind`、`gold retained after growth`。记录资源加载状态、是否中心命中、朝向类别、网格面数和绑定耗时。金纹能否看清、两眼是否对齐及是否随转头漂移需要佩戴者验证。

## 实现和复测

- 曲线来自[动效试稿](../README.md)，在导入时精简控制点。运行时只生成笔画窄带与扫描面的交集，逐面裁剪、插值，再合并为一个网格区段。UV0 记录横向位置和沿线进度，UV1 记录笔尖和消散经过的时刻，UV2 记录线宽与亮度。
- **M_GoldFlow** 用双面、无光照、遮罩材质显示金线。每个 Actor 共用主材质，单独持有动态材质实例。播放时只改时间。当前实现包含沿螺旋运行的亮点和同向消散，未加粒子、真实物体深度遮挡或整幅纹样的持续几何扭转。
- 开发版可用 `UnrealEditor.exe SunForgeVR.uproject -game -NoHMD -MeshPreview -GoldFlowFixture` 检查折角，附加 `-SolarPlumes` 切换 B。仅 Windows 非 Shipping 版可用。再加 `-GoldFlowCapture` 会在项目 Saved/Screenshots/WindowsEditor 写入 228 帧固定步长的模拟画面。
- 在 UE 自动化测试中运行 `SunForge.GoldFlow`，几何与 Actor 测试分别检查接缝、断面、材质插值、独立实例和播放状态。
- 若要从原始曲线重新生成资产，先从仓库根目录运行 `node Tools/Reality/ExportGoldPaths.cjs`，再用 UE Python 执行 `Tools/Reality/BakeGoldFlow.py`。脚本会覆盖这四个生成资产的曲线、材质图和蓝图默认引用。日常拖放不需要运行脚本。
