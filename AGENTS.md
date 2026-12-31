# 《悬炉铸日》开发约定

本仓库使用 UE 5.9，目标设备为 PICO 4 一体机。新增、导入或移动资源前，先阅读[工程目录规范](Docs/ProjectStructure.md)。

## 资源归属

- 以 `Content/SunForgeVR/` 为资源根目录。天宫·铸日台用 `Scenes/Forge/`，人间·寒渊洞用 `Scenes/FrostCavern/`。多个章节回到同一地点时复用场景资源。
- 在所属场景内按用途建目录。模型放入 `Art/Meshes/`，交互蓝图放入 `Interaction/`，界面、音效、特效和演出分别放入 `UI/`、`Audio/`、`VFX/`、`Sequences/`。
- 跨场景共用的部分只在 `Shared/` 维护一份。场景之间避免直接引用对方的专属资源。由当前场景提供主题素材，避免共用控件硬引用各场景资源。
- 现实世界的地点题字和音乐分别放在 `Scenes/Reality/UI/` 和 `Scenes/Reality/Audio/`。透视由头显合成，评审用客厅底图只留在 Docs 下。
- 青铜门与门后日出场景统一在 `Scenes/Reality/Maps/L_GatePreview_WarmDawn` 里编辑。编辑器和独立预览默认打开这张图，正式开场 `Maps/L_Opening` 将它作为子关卡加载。`L_GatePreview` 保留作对照。直接使用美术保存的 Actor、挂接关系、材质和灯光，保留 Actor 标签。调整布局时不要在 C++ 里另写坐标或重跑迁移脚本。参见[场景编辑说明](Docs/Opening/GatePreview.md#编辑门后场景)。
- 金纹蓝图和材质保留在 `Shared/VFX/GoldFlow/`，旧版日印和云雷纹蒙版保留在 `Scenes/Reality/VFX/`。目前两套效果都只用于预览。正式开场不扫描房间，「现实世界」题字固定在出生点沿世界 +X 方向 2.5 米处。
- 玩法代码放在 `Source/SunForgeVR/`，按功能组织。Android 透视扩展位于 `Source/SunForgeXR/`，在 PostConfigInit 注册。美术源文件与 UE 导入资源分开管理。
- 运行时 MP4 放在 UE 自动打包的 `Content/Movies/SunForgeVR/`。片头关卡用 `Maps/L_Opening`，播放材质用 `Shared/UI/Opening/`。开发测试仍可直接进入 `Maps/L_Startup`。

## 调整已有资源

- 在 UE 内容浏览器中移动或重命名资源，修复重定向器，检查引用、代码和配置中的路径。保留手势测试关卡 `/Game/SunForgeVR/Maps/L_Startup` 的现有路径。
- 修改目录约定时，同步更新[工程目录规范](Docs/ProjectStructure.md)、[README](README.md) 和本文件中的相关说明。

## Git 提交规范

- 提交标题遵循 Conventional Commits，格式为 `<type>(<scope>): <中文摘要>`。类型用小写英文，范围可省略。英文冒号后留一个空格，摘要用动词开头，写清改了什么。
- 按改动目的选择类型。新增功能用 `feat`，修复问题用 `fix`，性能优化用 `perf`，重构用 `refactor`，文档用 `docs`，测试用 `test`，构建和依赖用 `build`，持续集成用 `ci`，纯格式调整用 `style`，其他日常维护用 `chore`。
- 提交前检查暂存内容。能独立回退的不同改动分开提交，同一功能依赖的代码、UE 资源和配置一起提交。破坏兼容性的变更在冒号前加 `!`，并在正文说明影响和迁移方法。
- 示例
  - `feat(reality): 接入青铜门叩门交互`
  - `fix(xr): 修复进入现实世界后透视画面全黑的问题`
  - `perf(render): 减少云海材质的纹理采样次数`
  - `chore(release): 将版本号更新至 0.1.15`
