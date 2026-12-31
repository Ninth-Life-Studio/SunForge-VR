# 悬炉铸日 · SunForge VR

面向 PICO 4 的单人 VR 核聚变科普体验。玩家站在原地或坐着，通过双手操作悬炉，为人间造出新的太阳。

## 界面设计

物品提示保留已确认的[云彩与寒冰外观](Docs/UI/Approved/Items-v1/rewards.png)。[二维进退场预览](Docs/UI/Motion/index.html)和[示范手](Docs/UI/README.md)仍在评审。样稿位于 `Docs/UI`，尚未接入头显运行版本。

## 打开工程

1. 安装 Unreal Engine 5.9 和 Visual Studio 的 C++ 游戏开发工具。
2. 首次克隆后，右键 `SunForgeVR.uproject`，选择生成 Visual Studio 项目文件。
3. 打开 `SunForgeVR.sln`，选择 `Development Editor` 和 `Win64`，生成 `SunForgeVR`，再打开 `SunForgeVR.uproject`。

## 美术如何调整门后场景

编辑器默认打开暖霞版 **`L_GatePreview_WarmDawn`**。如果 UE 恢复了上次的关卡，在内容浏览器中打开 `Content/SunForgeVR/Scenes/Reality/Maps/L_GatePreview_WarmDawn`。不用点运行，就能看到敞开的青铜门、石阶、四根盘龙柱、云海和日出时的天宫。

1. 在世界大纲的「03 盘龙柱」里选中要移动的柱子，例如 `Column_Near_L`。移动柱子时，下挂的柱脚会一起移动。
2. 在编辑状态下调整位置，按 **Ctrl+S** 保存关卡。正式开场 `L_Opening` 与独立预览共用这份布局。保存后重新运行即可检查，头显上已安装的版本需重新打包更新。
3. 要看开门过程，在当前关卡点击运行，等门靠近停稳后按 **空格**。退出运行后再做修改。提交时带上 `L_GatePreview_WarmDawn.umap` 及改过的相关资源。原版 `L_GatePreview` 也可直接运行对照，正式开场只读取暖霞版。

门轴、门框和门洞遮罩需要对齐，远殿绘制在天空曲面上。调整前请看[场景分组和编辑注意事项](Docs/Opening/GatePreview.md#编辑门后场景)。

## 当前工程

- **SunForge VR v0.1.18** 从 `L_Opening` 播放 [22.4 秒片头](Content/Movies/SunForgeVR/Opening.mp4)。片名消散时（第 7.80 秒）响起《门外》。片名结束后留出 1.5 秒黑场，再依次显示程序开发唐世一、美术设计田原野和项目总监孔祥龙。每张署名含进退场共 4 秒，卡片间留 0.3 秒黑场。署名结束后用 2.6 秒渐亮到实际房间。日轮与「现实世界」依次出现，随后笔画化为火星。
- 题字消散后保留透视，三声叩门过后，青铜门缓缓显形。引路人开口，风沙聚成字幕，门向玩家靠近。玩家提环、松手，金光沿浮雕传开，门扇转动，灰尘落下。日光沿殿脊向飞檐展开，日轮越过屋脊时，正视可见柔和透光，稍微偏头可见轻微的棱镜折射。日光随太阳升高照到盘龙柱、石栏、石阶和铜门，踏面阴影逐渐缩短。日轮短暂停留后熄灭，引路人的最后一句话在视野中央横排显现。正式版不扫描房间，旧版日印、云雷纹和金流仍只供预览。
- 正式游戏从 `L_Opening` 启动，预加载 `L_GatePreview_WarmDawn` 作为子关卡。片头或透视失败时回退到手势测试关卡 `L_Startup`。开发版也可通过 `-SkipOpening` 跳过片头。
- 在手势测试关卡，`ASunForgeGameMode` 默认生成 `ASunForgePawn`。相机跟随头显，使用 Local 追踪原点。关卡中的 PlayerStart 表示初始视点，当前高度为 160 厘米。
- 已启用 OpenXR 和 OpenXRHandTracking。Android 目标使用 ARM64、Vulkan 和移动多视图。

## 工程目录

资源按剧本中的地点归档。同一地点的不同章节共用一套场景资源。下表路径都相对于 `Content/SunForgeVR/`，随资源交付按需创建。

| 目录 | 用途 |
| --- | --- |
| `Maps/` | 游戏片头 `L_Opening.umap` 和手势测试 `L_Startup.umap` |
| `Scenes/Reality/` | MR 地点题字、《门外》、青铜门和门后景观、引路人语音与风沙字幕、交互音效 |
| `Scenes/Forge/` | 天宫·铸日台，包括九柱、悬炉和白金云纹 UI |
| `Scenes/FrostCavern/` | 人间·寒渊洞，包括寒泉、冰棱和寒冰 UI |
| `Shared/` | 跨场景共用的资源，如物品提示控件、字体和手势示范 |

场景内按 `Maps`、`Art`、`Interaction`、`UI`、`Audio`、`VFX`、`Sequences` 分类。美术模型放在 `Art/Meshes/`，交互蓝图放在 `Interaction/`。C++ 代码在 `Source/SunForgeVR/` 按功能组织。

新增或移动资源前，请查阅[工程目录规范](Docs/ProjectStructure.md)中的引用规则和美术交付示例。

运行时视频放在 UE 的 `Content/Movies/SunForgeVR/`。更新片头时替换该目录的 `Opening.mp4`，保持 16∶9 画幅和内嵌立体声音效。《门外》由游戏按视频进度单独播放一次。Windows 开发版打开 `L_Opening`，加 `-game -NoHMD -PreviewReality -GateAuto` 可自动演示到日出。桌面以黑底代替房间，透视合成与真实手势需在设备上验证。

## 在 PICO 4 上测试

1. 在头显的系统设置里打开手势追踪，启动 **SunForge VR**。如果系统询问是否允许追踪双手，选择允许。
2. 确认九条命工作室标志、《悬炉铸日》题字和主创署名依次出现，能听见锻击与炉火声。观察房间渐亮、题字消散。三声叩门时应仍能看见房间，最后一声过 3 秒才开始显形。
3. 保持原位，等门停稳。先张开手，再把拇指和食指靠近铜环下沿，捏住后松开。观察金光、门楣落尘和日出，确认「要是人间也能看见」「就好了」在日轮右侧竖排显现，日陨后「你愿意和我一起，再铸一轮太阳吗？」在中央收尾。此时无需走向门。详见[青铜门时序与复查方法](Docs/Opening/GatePreview.md)。

### 单独测试手势

打开 `L_Startup` 后，张开双手，举到头显前方。左手为青色，右手为橙色。分别捏合拇指和食指，再松开。每捏一次，对应的数字应增加 1。保持捏合时，数字应保持不变。将一只手移出视野，另一只手应能继续操作。移回时先张开手，再次捏合。

| 面板 | 含义 |
| --- | --- |
| `WAITING` | 正在等这只手进入追踪范围 |
| `TRACKED` | 已识别这只手 |
| `PINCH` | 正在捏合，手和文字变绿 |
| `NO XR HANDS` | 尚未获取手部追踪接口。若一直显示，请检查头显系统版本、手势开关和应用权限 |

每只手显示 26 个关节点。两指尖相距不超过 2.5 厘米时判为捏合，相距至少 3.5 厘米时松开。首次追踪和追踪中断后都需要先松开手，避免重复计数。计数在退出应用后重置。

## Android 打包

在 UE 5.9 的安装选项中启用 Android。工程采用 SDK 36、Build Tools 36.0.0、NDK r27c 和 JDK 21。NDK 编译级别与引擎预编译库一致，使用 android-26，应用最低系统版本为 API 29。关卡数据内置，安装时只需 APK。

日常调试用 Android ASTC 的 Development 配置。交给 PICO 4 试玩时，在工程根目录运行以下命令生成精简的 Shipping 测试包。将路径换成本机的引擎、SDK 和 JDK 根目录。

```powershell
.\Tools\Build-Pico.ps1 -EngineRoot 'D:\Engine\Unreal\UE_5.9' -AndroidHome "$env:LOCALAPPDATA\Android\Sdk" -JavaHome 'D:\AndroidStudio\jbr'
```

脚本先编译 Win64 编辑器模块，再打包片头、MR 题字、青铜门演出和手势测试关卡，最后验证 APK 签名。默认输出到仓库同级的 `Builds/SunForgeVR/Reality-v18/Android_ASTC/`，可用 `-ArchiveDirectory` 指定其他目录。脚本使用本地测试签名，不会安装到设备。上架时需另配发行签名。

加 `-GatePreview` 可另打 **SunForge Gate v0.1.7**，直接进入青铜门预览。两个包共用 `L_GatePreview_WarmDawn`、引路人的七段白话配音和风沙字幕。独立预览支持双手捏合重播。

- 保留 SDK 下 `ndk/27.2.12479018/` 的版本目录名。UE 5.9 会把目录名传给 Gradle，路径错误时原生库可能带入调试符号。异常时查看 `Saved/Logs/PicoShipping.log`。
- 当前只用手势，`DefaultGame.ini` 排除了 `/OpenXR/Devices` 下的通用手柄模型。后续若需显示这些模型，移除对应的 `DirectoriesToNeverCook` 条目并重新打包。

引擎的 OpenXR 插件负责沉浸式启动入口。PICO 设备优先使用[官方加载器](Source/ThirdParty/PicoOpenXR/README.md)，初始化失败时回退到引擎自带的加载器。`Source/SunForgeVR/SunForgePico_UPL.xml` 声明手势权限，仅为独立扫描和金流预览包添加空间数据权限。手部显示与捏合判定在 `USunForgeHandDisplay` 中实现。

## PICO 透视检查

从 0.1.10 起，地点题字固定在 `L_Opening` 出生点沿世界 +X 方向 2.5 米处，沿用原有高度。片尾署名时先向左或右转头，保持到入场声响起，再转回场景正前方。题字应始终留在正前方，轻响和火星声都从那里发出。转头时，渐变遮罩仍应覆盖双眼。正式开场无需授权「空间数据」。

`SunForgeXR` 在进入现实世界时移除片头的黑色投影层，保留渐变遮罩和地点字效。题字结束后，在透视背景上合成双眼各自的青铜门画面。门后景观覆盖双眼后才关闭透视。优先选择头显声明支持的 OpenXR Alpha Blend 模式，离开时恢复原模式。缺少此模式的设备改用 `XR_FB_passthrough` 重建层作为背景。

## 可复用金流

金纹蓝图 `BP_GoldFlow`、材质和两套纹样保留在 `/Game/SunForgeVR/Shared/VFX/GoldFlow/`，暂不放入游戏关卡。详见[放置方法、蓝图节点与 UE 折角录屏](Docs/UI/Reality/GoldSpiral-v01/UE/README.md)。

在 PICO 上单独测试金流时，给打包命令加 `-GoldPreview`，安装 **SunForge Gold**。首次运行需单独允许「空间数据」。青色线框出现时正对一个表面。0.1.1 版使用三羽逐日，金纹出现后会保留。转向不同表面可陆续添加至 6 处。[查看金流测试步骤](Docs/UI/Reality/GoldSpiral-v01/UE/README.md)

## 单独检查 PICO 空间网格

使用上面的打包命令并加上 `-MeshPreview`，可生成独立应用 **SunForge Mesh**（`com.NinthLifeStudio.SunForgeMesh`）。默认输出目录为 `Builds/SunForgeVR/MeshPreview-v01/Android_ASTC/`。应用可与 SunForge VR 共存，首次启动需单独允许「空间数据」。

1. 启动后直接看透视画面，缓慢转向桌面、墙角和天花板，每处停几秒。工具会持续运行，测试结束后从系统菜单退出。
2. 青色线条沿 PICO 返回的三角形边绘制。此模式跳过片头、音乐、日印和花纹，不读取预设房间、不拟合平面，也不会人为细分或填平空缺。最多显示 98,304 个三角形。
3. 用 `adb logcat -s SunForgeMR` 查看 `spatial access`、`mesh preview start` 和 `mesh drawn revision`。数量变化表示程序在更新网格。还需在头显中检查墙角、桌沿是否贴合，转头时线条有无偏移。

**实机基线**　SunForge Mesh 0.1.0 在 PICO A9210 上已确认透视清晰，桌面、墙壁和天花板均有青色线框。复测时以实际覆盖为准，三角形数量会随房间和观察范围变化。游戏 0.1.9 的花纹仍只在桌面上可见，需单独验证取样时机、表面筛选和花纹绘制。

Windows 开发版加 `-game -NoHMD -MeshPreview -MeshFixture` 可以用 192 个测试三角形检查线框材质。该测试网格只在 Windows 开发版可用。需要重建材质时，在 UE 的 Python 环境中执行 [BakeMeshPreview.py](Tools/Reality/BakeMeshPreview.py)。

## 旧版转场预览

Windows 开发版用 `-game -PreviewReality -NoHMD` 检查默认流程。额外加上 `-PreviewRoom` 可以复看旧版[模拟房间演示](Docs/UI/Reality/v04/RoomTransition.mp4)。日印和云雷纹由 `Tools/Reality/Bake-Bronze.cjs` 生成，蒙版保留在 `Scenes/Reality/VFX/`，不随正式 APK 打包。
