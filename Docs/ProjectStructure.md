# 《悬炉铸日》工程目录规范

本规范适用于 UE 5.9 工程 `SunForgeVR`。场景目录按地点命名，子目录随实际交付创建。下文以九柱和物品提示为例说明资源归属，示例文件名不代表资产已经交付。

## 先看这个资源会在哪儿用

| 使用范围 | 归属 | 剧本示例 |
| --- | --- | --- |
| 现实世界 | `Scenes/Reality/` | 头显透视上的地点题字、火星、《门外》与青铜门演出 |
| 天宫·铸日台 | `Scenes/Forge/` | 序章、第二至四关、终章共用九柱和悬炉。净火时才出现的灰烬特效放在 `Scenes/Forge/VFX/` |
| 人间·寒渊洞 | `Scenes/FrostCavern/` | 第一关的寒泉、冰棱、守烬真身和洞内环境声 |
| 两地都用的同一份资源 | `Shared/` | 物品提示控件、中文字体、通用手势示范、追踪丢失提示 |

同一地点在多个章节出现，保留一套场景资源。章节专属的演出和交互多了，再在对应的 `Sequences` 或 `Interaction` 下按章节分组。两个地点即使共用一个角色，也可以分开放置角色的通用逻辑和各地独有的表现。

## UE 工程里的位置

```text
Content/SunForgeVR/
├── Maps/
│   ├── L_Opening.umap                    片头、MR 题字与青铜门演出
│   └── L_Startup.umap                    手势测试与开场失败时的回退关卡
├── Scenes/
│   ├── Reality/
│   │   ├── Art/                          BP_Reality_Gate_01、门与门后景观资源
│   │   ├── Audio/                        SW_GateMusic、SW_UI_Glow、SW_UI_Cinders、门与铜环音效、Guide/ 引路人语音
│   │   ├── Maps/                         L_GatePreview_WarmDawn.umap（编辑器默认打开，正式开场和独立预览共用）
│   │   ├── UI/                           Location.sfr、Guide/ 风沙字幕、Materials/M_GuideSand
│   │   └── VFX/                          SunSeal.r8、Thunder.r8（仅旧版桌面预览）
│   ├── Forge/
│   │   ├── Maps/                         铸日台专属关卡（如有）
│   │   ├── Art/
│   │   │   ├── Meshes/                   SM_Forge_Pillar_01.uasset
│   │   │   ├── Materials/                材质和材质实例
│   │   │   └── Textures/                 模型贴图
│   │   ├── Interaction/                  BP_Forge_Pillar.uasset
│   │   ├── UI/                           白金云纹、云线聚散动效
│   │   ├── Audio/                        炉声、九柱共鸣
│   │   ├── VFX/                          炉火、灰烬
│   │   └── Sequences/                    各章节演出
│   └── FrostCavern/                      沿用相同分类，按需创建
└── Shared/
    ├── UI/                               WBP_ItemPickup.uasset、字体
    ├── Interaction/                      通用交互蓝图和手势数据
    ├── Art/
    ├── Audio/
    └── VFX/
        └── GoldFlow/                     BP_GoldFlow、M_GoldFlow、DA_CloudScroll、DA_SolarPlumes
```

- **模型和交互分开交付。** 美术更新九柱造型时，重新导入 `SM_Forge_Pillar_01`。负责交互的人在 `BP_Forge_Pillar` 里引用模型、响应触碰、触发音效和特效。静态网格体用 `SM_`，骨骼网格体用 `SK_`，参见 [Epic 资源命名建议](https://dev.epicgames.com/documentation/en-us/unreal-engine/recommended-asset-naming-conventions-in-unreal-engine-projects)。
- **C++ 代码**按功能放在 `Source/SunForgeVR/`。Android 的 OpenXR 透视扩展在 `Source/SunForgeXR/`，随 PostConfigInit 加载。
- **设计预览**放在 `Docs/UI/`。导入 UE 时，将白金云纹和寒冰素材分别放到 `Scenes/Forge/UI/` 和 `Scenes/FrostCavern/UI/`。

## 引用和复用

每个地点可以引用自己的资源和 `Shared`。如果寒渊洞也要用铸日台的一份资源，把共用部分移到 `Shared`，各自的局部变化留在原场景。例如两地共用一套基础材质，冰霜版材质实例只留在寒渊洞。

以物品提示为例，`Shared/UI/WBP_ItemPickup` 负责显示物品名和控制提示时机。铸日台传入白金云纹和云线聚散效果，寒渊洞传入冰锥成形和消散效果。共用控件中避免直接绑定两套场景素材，以免打开控件时一并加载。可以用 [UE 引用查看器](https://dev.epicgames.com/documentation/en-us/unreal-engine/reference-viewer-in-unreal-engine) 检查依赖。

目录只表达归属。剧本要求两次转场时玩家原地不动，可以先用两个场景目录组织内容，再根据 PICO 4 上的内存和转场实测决定如何[加载和卸载关卡](https://dev.epicgames.com/documentation/en-us/unreal-engine/level-streaming-in-unreal-engine)。分目录本身不会隔离[加载依赖](https://dev.epicgames.com/documentation/unreal-engine/referencing-assets-in-unreal-engine)，也不会自动拆分[打包内容](https://dev.epicgames.com/documentation/en-us/unreal-engine/packaging-your-project)。

## 美术交付和后续调整

**青铜门及门后日出场景**统一在 `Scenes/Reality/Maps/L_GatePreview_WarmDawn` 中摆放。`L_GatePreview` 保留作对照。暖霞版引用 `Scenes/Reality/Art/` 下的门蓝图和 `Art/WarmClouds/` 材质，并沿用美术交付的 `Content/XuanLuZhuRi/` 天空和盘龙柱资源。在世界大纲中调整模型位置、旋转、缩放或灯光，保存关卡后，下一次运行即使用新布局。提交关卡和改过的资源，无需在开场关卡重新摆放。详细步骤见[编辑门后场景](Opening/GatePreview.md#编辑门后场景)。

美术源文件在工程外的交付目录按相同地点命名，记录版本和对应的 UE 资源路径。例如同一根柱子从交付到使用会有三个位置。

| 用途 | 示例路径 |
| --- | --- |
| 美术交付原件 | `ArtDelivery/Scenes/Forge/Art/Models/SM_Forge_Pillar_01.fbx` |
| UE 导入后的模型 | `Content/SunForgeVR/Scenes/Forge/Art/Meshes/SM_Forge_Pillar_01.uasset` |
| 使用模型的交互蓝图 | `Content/SunForgeVR/Scenes/Forge/Interaction/BP_Forge_Pillar.uasset` |

当前 [Git 忽略规则](../.gitignore)会忽略 `SourceArt` 下的 PNG、TGA 和工程中的 OBJ 文件。如果后续决定在本仓库管理美术原件，先核对这些规则。

移动已导入的资源时，使用 UE 内容浏览器，修复[资源重定向器](https://dev.epicgames.com/documentation/en-us/unreal-engine/asset-redirectors-in-unreal-engine)，并检查配置和代码中的路径。

## 片头与启动流程

SunForge VR v0.1.18 在片名消散时播放 `SW_GateMusic`《门外》。「现实世界」题字和两声空间音效使用开场出生点沿世界 +X 方向 2.5 米处的固定位置。正式开场预加载 `L_GatePreview_WarmDawn`，在题字消散后保留透视，按演出时序显现青铜门。门扇与铜环来自 `Art/BP_Reality_Gate_01`，`Source/SunForgeVR/Reality/` 控制叩门、开门、日出和转场。修改材质和检查开门时序时参阅[青铜门文档](Opening/GatePreview.md)。

正式游戏和独立预览共用 `SW_GateVisitor`（远处三声叩门）、`SW_GateApproach`（门靠近）、`SW_GateKnock`（铜环落下）和 `SW_GateRumble`（开门）。两种入口共用 `Audio/Guide/SW_Guide01` 至 `SW_Guide07`，字幕数据 `UI/Guide/Guide01.sfg` 至 `Guide07.sfg` 按编号与语音配对，使用 `UI/Materials/M_GuideSand` 显示。`SW_Window`《窗边》保留在源工程中，正式包不使用。金流仍只供独立预览，正式开场不请求空间扫描，也不播放旧版日印和云雷纹。

[启动配置](../Config/DefaultEngine.ini)将游戏入口设为 `/Game/SunForgeVR/Maps/L_Opening`，编辑器默认打开 `/Game/SunForgeVR/Scenes/Reality/Maps/L_GatePreview_WarmDawn`。手势测试关卡 `/Game/SunForgeVR/Maps/L_Startup` 也用于片头或透视失败时回退。正式游戏的[打包设置](../Config/DefaultGame.ini)和[打包脚本](../Tools/Build-Pico.ps1)需包含这三个关卡。

片头材质位于 `Content/SunForgeVR/Shared/UI/Opening/M_OpeningScreen.uasset`。视频采用 UE 的电影目录，运行时只读取 [Content/Movies/SunForgeVR/Opening.mp4](../Content/Movies/SunForgeVR/Opening.mp4)。三人署名版采用 [v03 导出脚本](Opening/v03/Motion/export-game.cjs) 合成游戏片头，保留标志音效，配乐由 UE 单独播放。审片稿和源文件留在 `Docs/Opening/`。
