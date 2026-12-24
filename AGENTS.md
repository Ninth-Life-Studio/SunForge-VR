# 《悬炉铸日》开发约定

本仓库使用 UE 5.9，目标设备为 PICO 4 一体机。新增、导入或移动资源前，先阅读[工程目录规范](Docs/ProjectStructure.md)。

## 资源归属

- 以 `Content/SunForgeVR/` 为资源根目录。天宫·铸日台用 `Scenes/Forge/`，人间·寒渊洞用 `Scenes/FrostCavern/`。多个章节回到同一地点时复用场景资源。
- 在所属场景内按用途建目录。模型放入 `Art/Meshes/`，交互蓝图放入 `Interaction/`，界面、音效、特效和演出分别放入 `UI/`、`Audio/`、`VFX/`、`Sequences/`。
- 跨场景共用的部分只在 `Shared/` 维护一份。场景之间避免直接引用对方的专属资源。由当前场景提供主题素材，避免共用控件硬引用各场景资源。
- C++ 代码放在 `Source/SunForgeVR/`，按功能组织。美术源文件与 UE 导入资源分开管理。

## 调整已有资源

- 在 UE 内容浏览器中移动或重命名资源，修复重定向器，检查引用、代码和配置中的路径。保留手势测试关卡 `/Game/SunForgeVR/Maps/L_Startup` 的现有路径。
- 修改目录约定时，同步更新[工程目录规范](Docs/ProjectStructure.md)、[README](README.md) 和本文件中的相关说明。
