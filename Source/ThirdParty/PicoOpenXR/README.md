# PICO OpenXR Loader

Android arm64 的加载器来自 [PICO Unreal Integration SDK 6.0.0](https://github.com/Pico-Developer/PICO-Unreal-Integration-SDK/tree/6.0.0/UE_5.7/Plugins/PICOOpenXR/Source/ThirdParty/PICOOpenXRLoader)。原始库位于 `libs/arm64-v8a/libopenxr_loader_pico.so`，SHA-256 为 `294be520c633aafd517d884938206fb45a616da4d4ebfdbea7f2b91231619d0a`。本目录保留上游声明及 `Licenses/` 中的两份 OpenXR 协议。

Android 构建时，`SunForgePico_UPL.xml` 将此库单独放入 APK。只有 PICO 设备通过 `GetCustomLoader` 尝试初始化它。若初始化或扩展枚举失败，UE 继续使用引擎自带的 OpenXR 加载器。升级时同时核对清单版本、扩展接口、原始库的校验值和许可文件。

