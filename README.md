# 悬炉铸日 · SunForge VR

面向 PICO 4 的单人 VR 核聚变科普体验。玩家站在原地或坐着，通过双手操作悬炉，为人间造出新的太阳。

## 打开工程

1. 安装 Unreal Engine 5.9 和 Visual Studio 的 C++ 游戏开发工具。
2. 首次克隆后，右键 `SunForgeVR.uproject`，选择生成 Visual Studio 项目文件。
3. 打开 `SunForgeVR.sln`，选择 `Development Editor` 和 `Win64`，生成 `SunForgeVR`，再打开 `SunForgeVR.uproject`。

## 当前工程

- 启动关卡为 `/Game/SunForgeVR/Maps/L_Startup`，用于测试头显视角、双手追踪和捏合。尚未接入剧情关卡。
- `ASunForgeGameMode` 默认生成 `ASunForgePawn`。相机跟随头显，使用 Local 追踪原点。关卡中的 PlayerStart 表示初始视点，当前高度为 160 厘米。
- 已启用 OpenXR 和 OpenXRHandTracking。Android 目标使用 ARM64、Vulkan 和移动多视图。

## 工程目录

资源按剧本中的地点归档。同一地点的不同章节共用一套场景资源。下表路径都相对于 `Content/SunForgeVR/`，随资源交付按需创建。

| 目录 | 用途 |
| --- | --- |
| `Maps/` | 启动和测试关卡，保留现有的 `L_Startup.umap` |
| `Scenes/Forge/` | 天宫·铸日台，包括九柱、悬炉和白金云纹 UI |
| `Scenes/FrostCavern/` | 人间·寒渊洞，包括寒泉、冰棱和寒冰 UI |
| `Shared/` | 跨场景共用的资源，如物品提示控件、字体和手势示范 |

场景内按 `Maps`、`Art`、`Interaction`、`UI`、`Audio`、`VFX`、`Sequences` 分类。美术模型放在 `Art/Meshes/`，交互蓝图放在 `Interaction/`。C++ 代码在 `Source/SunForgeVR/` 按功能组织。

新增或移动资源前，请查阅[工程目录规范](Docs/ProjectStructure.md)中的引用规则和美术交付示例。

## 在 PICO 4 上测试

1. 在头显的系统设置里打开手势追踪，启动 **SunForge VR**。如果系统询问是否允许追踪双手，选择允许。
2. 放下手柄，先直视前方，再左右转头。测试面板应固定在场景中。
3. 张开双手，举到头显前方。左手为青色，右手为橙色。分别捏合拇指和食指，再松开。每捏一次，对应的数字应增加 1。保持捏合时，数字应保持不变。
4. 将一只手移出视野，另一只手应能继续操作。移回时先张开手，再次捏合。

| 面板 | 含义 |
| --- | --- |
| `WAITING` | 正在等这只手进入追踪范围 |
| `TRACKED` | 已识别这只手 |
| `PINCH` | 正在捏合，手和文字变绿 |
| `NO XR HANDS` | 尚未获取手部追踪接口。若一直显示，请检查头显系统版本、手势开关和应用权限 |

每只手显示 26 个关节点。两指尖相距不超过 2.5 厘米时判为捏合，相距至少 3.5 厘米时松开。首次追踪和追踪中断后都需要先松开手，避免重复计数。计数在退出应用后重置。

## Android 打包

在 UE 5.9 的安装选项中启用 Android。工程采用 SDK 36、NDK r27c 和 JDK 21，NDK 编译级别采用引擎预编译库的 android-26，应用最低系统版本为 API 29。先生成 Win64 编辑器模块，再用 UE 的 Android ASTC 目标打包 Development 版本。安装时只需 APK，关卡数据已设为内置。

引擎的 OpenXR 插件负责加载运行时和声明沉浸式启动入口。`Source/SunForgeVR/SunForgePico_UPL.xml` 补充了 PICO 手势追踪权限和运行时查询。手部显示与捏合判定在 `USunForgeHandDisplay` 中实现。
