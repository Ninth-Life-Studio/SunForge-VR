#include "SunForgeXR.h"

#if PLATFORM_ANDROID
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "IOpenXRExtensionPlugin.h"
#include "IOpenXRHMDModule.h"
#include "Misc/ConfigCacheIni.h"
#include "Modules/ModuleManager.h"
#include "OpenXRBlueprintFunctionLibrary.h"
#include "SunForgeRoomProvider.h"
#include <android/log.h>
#include <android_native_app_glue.h>
#define XR_USE_PLATFORM_ANDROID 1
#include <openxr/openxr_platform.h>

extern struct android_app* GNativeAndroidApp;

DEFINE_LOG_CATEGORY_STATIC(LogSunForgeXR, Log, All);

namespace SunForgeXR
{
    static TAtomic<ERequest> Desired(ERequest::Off);
    static TAtomic<EStatus> Current(EStatus::Waiting);
    static TAtomic<bool> UseEnvironment{false};
    static TAtomic<bool> SupportsNativeQuads{false};
    static EOpenXREnvironmentBlendMode SavedMode = EOpenXREnvironmentBlendMode::None;

    void Request(ERequest Mode)
    {
        check(IsInGameThread());
        using EXRMode = EOpenXREnvironmentBlendMode;
        using FXR = UOpenXRBlueprintFunctionLibrary;
        const ERequest Previous = Desired.Load();
        if (Previous == Mode) return;
        if (Mode == ERequest::Warmup)
        {
            const bool bAlpha = GEngine && FXR::GetSupportedEnvironmentBlendModes().Contains(EXRMode::AlphaBlend);
            UseEnvironment.Store(bAlpha);
            __android_log_print(ANDROID_LOG_INFO, "SunForgeMR", "warmup alphaSupported=%d", int32(bAlpha));
        }
        // A title-to-gate handoff keeps the original opaque blend mode for
        // the return to VR. Do not save AlphaBlend over the original mode.
        if ((Mode == ERequest::Visible || Mode == ERequest::Projection)
            && Previous != ERequest::Visible && Previous != ERequest::Projection
            && UseEnvironment.Load() && GEngine)
        {
            SavedMode = FXR::GetEnvironmentBlendMode();
            FXR::SetEnvironmentBlendMode(EXRMode::AlphaBlend);
            const EXRMode Selected = FXR::GetEnvironmentBlendMode();
            UseEnvironment.Store(Selected == EXRMode::AlphaBlend);
            __android_log_print(ANDROID_LOG_INFO, "SunForgeMR", "enter blend=%d previous=%d", int32(Selected), int32(SavedMode));
        }
        Desired.Store(Mode);
        if (Mode == ERequest::Off)
        {
            if (GEngine && SavedMode != EXRMode::None)
            {
                FXR::SetEnvironmentBlendMode(SavedMode);
            }
            __android_log_print(ANDROID_LOG_INFO, "SunForgeMR", "exit restore=%d", int32(SavedMode));
            SavedMode = EXRMode::None;
        }
    }
    EStatus Status() { return Current.Load(); }

    bool IsMeshPreview()
    {
        bool bEnabled = false;
        GConfig->GetBool(TEXT("SunForge.Scan"), TEXT("MeshPreview"), bEnabled, GEngineIni);
        return bEnabled;
    }

    bool HasNativeQuads()
    {
        // Match FOpenXRHMD::IsEmulatingStereoLayers in UE 5.9.
        const IConsoleVariable* Force = IConsoleManager::Get().FindConsoleVariable(TEXT("xr.OpenXRForceStereoLayerEmulation"));
        return SupportsNativeQuads.Load() && !(Force && Force->GetBool());
    }
}

using namespace SunForgeXR;

class FSunForgeXRModule final : public IModuleInterface, public IOpenXRExtensionPlugin
{
public:
    virtual void StartupModule() override { RegisterOpenXRExtensionModularFeature(); }
    virtual void ShutdownModule() override { UnregisterOpenXRExtensionModularFeature(); }
    virtual FString GetDisplayName() override { return TEXT("SunForge passthrough"); }

    // The standard broker path on A9210 exposes passthrough but can omit
    // PICO room extensions. Use the vendor's supported loader on PICO only.
    virtual bool GetCustomLoader(PFN_xrGetInstanceProcAddr* OutProc) override
    {
        // UE retries after a failed xrCreateInstance. Hand the retry back
        // to the built-in loader, with no room extensions for that instance.
        if (bAwaitingInstance)
        {
            bCompatibilityMode = true;
            __android_log_print(ANDROID_LOG_WARN,"SunForgeMR","retry with standard loader");
        }
        if (bCompatibilityMode) return false;
        if (!FPlatformMisc::GetDeviceMake().Contains(TEXT("pico"),ESearchCase::IgnoreCase) ||
            !GNativeAndroidApp || !GNativeAndroidApp->activity) return false;
        if (!PicoLoader) PicoLoader = FPlatformProcess::GetDllHandle(TEXT("libopenxr_loader_pico.so"));
        if (!PicoLoader) return false;
        const auto Lookup = reinterpret_cast<PFN_xrGetInstanceProcAddr>(
            FPlatformProcess::GetDllExport(PicoLoader,TEXT("xrGetInstanceProcAddr")));
        PFN_xrInitializeLoaderKHR Init = nullptr;
        PFN_xrEnumerateInstanceExtensionProperties List = nullptr;
        if (!Lookup || XR_FAILED(Lookup(XR_NULL_HANDLE,"xrInitializeLoaderKHR",
            reinterpret_cast<PFN_xrVoidFunction*>(&Init))) || !Init) return false;
        XrLoaderInitInfoAndroidKHR Context{XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR};
        Context.applicationVM = GNativeAndroidApp->activity->vm;
        Context.applicationContext = GNativeAndroidApp->activity->clazz;
        if (XR_FAILED(Init(reinterpret_cast<const XrLoaderInitInfoBaseHeaderKHR*>(&Context))) ||
            XR_FAILED(Lookup(XR_NULL_HANDLE,"xrEnumerateInstanceExtensionProperties",
                reinterpret_cast<PFN_xrVoidFunction*>(&List))) || !List) return false;
        uint32 Count = 0;
        if (XR_FAILED(List(nullptr,0,&Count,nullptr)) || !Count) return false;
        __android_log_print(ANDROID_LOG_INFO,"SunForgeMR","PICO loader extensions=%u",Count);
        *OutProc = Lookup;
        bAwaitingInstance = true;
        return true;
    }

    virtual bool GetOptionalExtensions(TArray<const ANSICHAR*>& Out) override
    {
        Out.Add(XR_FB_PASSTHROUGH_EXTENSION_NAME);
        bUseRoom = !bCompatibilityMode && IsMeshPreview();
        if (!bUseRoom) return true;
        // PICO's runtime can advertise both interfaces but rejects enabling
        // both spatial-sensing families on the same OpenXR instance.
        auto& Module = IOpenXRHMDModule::Get();
        const bool bPico = Module.IsExtensionAvailable(TEXT("XR_PICO_spatial_sensing")) &&
            (Module.IsExtensionAvailable(TEXT("XR_PICO_scene_capture")) ||
             Module.IsExtensionAvailable(TEXT("XR_PICO_spatial_plane")) ||
             Module.IsExtensionAvailable(TEXT("XR_PICO_spatial_mesh")));
        const bool bBD = Module.IsExtensionAvailable(TEXT("XR_BD_spatial_sensing")) &&
            (Module.IsExtensionAvailable(TEXT("XR_BD_spatial_scene")) ||
             Module.IsExtensionAvailable(TEXT("XR_BD_spatial_plane")));
        __android_log_print(ANDROID_LOG_INFO,"SunForgeMR","sensing candidates pico=%d bd=%d",int32(bPico),int32(bBD));
        if ((bPico || bBD) && Module.IsExtensionAvailable(TEXT("XR_EXT_future")))
        {
            Out.Add("XR_EXT_future");
            Out.Add(bPico ? "XR_PICO_spatial_sensing" : "XR_BD_spatial_sensing");
            Out.Add(bPico ? "XR_PICO_scene_capture" : "XR_BD_spatial_scene");
            Out.Add(bPico ? "XR_PICO_spatial_plane" : "XR_BD_spatial_plane");
            if (bPico) Out.Add("XR_PICO_spatial_mesh");
        }
        return true;
    }

    virtual void PostCreateInstance(XrInstance Instance) override
    {
        bAwaitingInstance = false;
        uint32 Count = 0;
        if (XR_SUCCEEDED(xrEnumerateInstanceExtensionProperties(nullptr,0,&Count,nullptr)) && Count && Count < 4096)
        {
            TArray<XrExtensionProperties> List;
            List.Init(XrExtensionProperties{XR_TYPE_EXTENSION_PROPERTIES},Count);
            if (XR_SUCCEEDED(xrEnumerateInstanceExtensionProperties(nullptr,Count,&Count,List.GetData())))
            {
                for (const auto& Property : List)
                {
                    const FString Name = UTF8_TO_TCHAR(Property.extensionName);
                    if (Name.Contains(TEXT("spatial")) || Name.Contains(TEXT("scene")) ||
                        Name.Contains(TEXT("plane")) || Name.Contains(TEXT("future")) || Name.Contains(TEXT("mesh")))
                        __android_log_print(ANDROID_LOG_INFO,"SunForgeMR","extension=%s rev=%u enabled=%d",
                            Property.extensionName,Property.extensionVersion,int32(IOpenXRHMDModule::Get().IsExtensionEnabled(*Name)));
                }
            }
        }
        if (bUseRoom) RoomInitialize(Instance);
        bSupported = IOpenXRHMDModule::Get().IsExtensionEnabled(TEXT("XR_FB_passthrough"))
            && Bind(Instance, "xrCreatePassthroughFB", CreatePass)
            && Bind(Instance, "xrDestroyPassthroughFB", DestroyPass)
            && Bind(Instance, "xrCreatePassthroughLayerFB", CreateLayer)
            && Bind(Instance, "xrDestroyPassthroughLayerFB", DestroyLayer)
            && Bind(Instance, "xrPassthroughStartFB", StartPass)
            && Bind(Instance, "xrPassthroughLayerResumeFB", ResumeLayer);
    }

    virtual void UpdateDeviceLocations(XrSession Session, XrTime DisplayTime, XrSpace TrackingSpace) override
    {
        if (bUseRoom) RoomUpdate(Session, DisplayTime, TrackingSpace);
    }

    virtual void PostGetSystem(XrInstance Instance, XrSystemId System) override
    {
        XrSystemProperties Properties{XR_TYPE_SYSTEM_PROPERTIES};
        if (XR_SUCCEEDED(xrGetSystemProperties(Instance, System, &Properties)))
        {
            MaxLayers = Properties.graphicsProperties.maxLayerCount;
            SupportsNativeQuads.Store(MaxLayers >= XR_MIN_COMPOSITION_LAYERS_SUPPORTED);
        }
    }

    virtual void PostCreateSession(XrSession Session) override
    {
        bFailed = false;
        bRestart.Store(false);
        bFatal.Store(false);
        Current.Store(MaxLayers >= 2 ? EStatus::Waiting : EStatus::Unavailable);
        __android_log_print(ANDROID_LOG_INFO, "SunForgeMR", "session layers=%u fb=%d", MaxLayers, int32(bSupported));
    }

    virtual void OnEvent(XrSession Session, const XrEventDataBaseHeader* Event) override
    {
        if (bUseRoom) RoomEvent(Event);
        if (Event->type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)
        {
            const auto* Change = reinterpret_cast<const XrEventDataSessionStateChanged*>(Event);
            if (Change->session == Session && Change->state == XR_SESSION_STATE_FOCUSED
                && Desired.Load() != ERequest::Off)
            {
                bRestart.Store(true);
            }
        }
        if (Event->type == XR_TYPE_EVENT_DATA_PASSTHROUGH_STATE_CHANGED_FB)
        {
            const auto Flags = reinterpret_cast<const XrEventDataPassthroughStateChangedFB*>(Event)->flags;
            if (Flags & XR_PASSTHROUGH_STATE_CHANGED_NON_RECOVERABLE_ERROR_BIT_FB) bFatal.Store(true);
            if (Flags & XR_PASSTHROUGH_STATE_CHANGED_REINIT_REQUIRED_BIT_FB) bRestart.Store(true);
        }
    }

    // Allocate, submit and release on the submission thread. No handle can be
    // destroyed by the game thread between this callback and xrEndFrame.
    virtual void UpdateCompositionLayers_RHIThread(XrSession Session,
        TArray<XrCompositionLayerBaseHeader*>& Headers) override
    {
        if (MaxLayers < 2) return;
        const ERequest Mode = Desired.Load();
        const bool bEnvironment = UseEnvironment.Load();
        if (Mode == ERequest::Off || (!bEnvironment && bFatal.Load()))
        {
            if (Pass) Release();
            bSawCover = false;
            bFailed = false;
            LastCount = -1;
            Current.Store(Mode == ERequest::Off ? EStatus::Waiting : EStatus::Unavailable);
            return;
        }
        if (bRestart.Exchange(false))
        {
            Release();
            bFailed = false;
        }
        if (bFailed) return;
        if (!bEnvironment && !Pass && (!bSupported || !Create(Session)))
        {
            Release();
            bFailed = true;
            Current.Store(EStatus::Unavailable);
            return;
        }
        if (Mode == ERequest::Warmup)
        {
            Current.Store(EStatus::Ready);
            return;
        }
        if (Headers.IsEmpty()) return;
        const int32 Background = Headers.IndexOfByPredicate([](const XrCompositionLayerBaseHeader* H)
        {
            return H->type == XR_TYPE_COMPOSITION_LAYER_PROJECTION;
        });
        if (Background == INDEX_NONE) return;

        if (Mode == ERequest::Projection)
        {
            // Both the gate and the optional scan visualizer need the per-eye
            // projection. Spatial data access is a separate opt-in.
            auto* Projection = Headers[Background];
            Projection->layerFlags |= XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
            if (!bEnvironment)
                Headers.Insert(reinterpret_cast<XrCompositionLayerBaseHeader*>(&Layer),Background);
            if (Headers.Num() != LastCount)
            {
                LastCount = Headers.Num();
                __android_log_print(ANDROID_LOG_INFO,"SunForgeMR",
                    "world projection alpha=%d environment=%d layers=%d",int32(Projection->layerFlags),
                    int32(bEnvironment),LastCount);
            }
            Current.Store(EStatus::Presenting);
            return;
        }

        // Don't reveal the room a frame early if this thread is still rendering
        // the end of the movie. The only overlay at this point is the opaque veil.
        // Later, the fully revealed room intentionally has no overlay at all.
        if (!bSawCover)
        {
            if (!Headers.IsValidIndex(Background + 1)) return;
            const XrStructureType Cover = Headers[Background + 1]->type;
            if (Cover != XR_TYPE_COMPOSITION_LAYER_QUAD && Cover != XR_TYPE_COMPOSITION_LAYER_PROJECTION) return;
            bSawCover = true;
        }

        // PICO composites the real environment behind the application. The
        // movie's opaque black projection must not be sent during this visit.
        // Keep the veil (even at zero alpha) and title as native or emulated
        // overlays. Never submit an empty layer list in the alpha path.
        if (bEnvironment)
        {
            if (Headers.Num() == 1) return;
            Headers.RemoveAt(Background, 1, EAllowShrinking::No);
        }
        else
        {
            // For runtimes without environment alpha, use the reconstruction
            // layer as the background itself, never behind a black projection.
            Headers[Background] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&Layer);
        }
        if (Headers.Num() != LastCount)
        {
            LastCount = Headers.Num();
            __android_log_print(ANDROID_LOG_INFO, "SunForgeMR", "submit path=%s layers=%d first=%d last=%d",
                bEnvironment ? "alpha" : "fb", LastCount, int32(Headers[0]->type), int32(Headers.Last()->type));
        }
        Current.Store(EStatus::Presenting);
    }

    virtual void OnDestroySession(XrSession Session) override
    {
        // UE flushes RHI submissions before destroying the session.
        if (bUseRoom) RoomShutdown();
        Release();
        Current.Store(EStatus::Waiting);
    }

private:
    // The OpenXR module retains function pointers until engine shutdown.
    void* PicoLoader = nullptr;
    bool bAwaitingInstance = false;
    bool bCompatibilityMode = false;
    bool bUseRoom = false;

    template<typename Proc>
    static bool Bind(XrInstance Instance, const char* Name, Proc& Function)
    {
        PFN_xrVoidFunction Address = nullptr;
        if (XR_FAILED(xrGetInstanceProcAddr(Instance, Name, &Address)) || !Address) return false;
        Function = reinterpret_cast<Proc>(Address);
        return true;
    }

    bool Create(XrSession Session)
    {
        XrPassthroughCreateInfoFB PassInfo{XR_TYPE_PASSTHROUGH_CREATE_INFO_FB};
        XrResult Result = CreatePass(Session, &PassInfo, &Pass);
        if (XR_SUCCEEDED(Result)) Result = StartPass(Pass);
        if (XR_SUCCEEDED(Result))
        {
            XrPassthroughLayerCreateInfoFB Info{XR_TYPE_PASSTHROUGH_LAYER_CREATE_INFO_FB};
            Info.passthrough = Pass;
            Info.purpose = XR_PASSTHROUGH_LAYER_PURPOSE_RECONSTRUCTION_FB;
            Result = CreateLayer(Session, &Info, &Layer.layerHandle);
        }
        if (XR_SUCCEEDED(Result)) Result = ResumeLayer(Layer.layerHandle);
        __android_log_print(ANDROID_LOG_INFO, "SunForgeMR", "fb start and resume result=%d", int32(Result));
        if (XR_FAILED(Result))
        {
            UE_LOG(LogSunForgeXR, Warning, TEXT("Cannot start passthrough (%d)"), int32(Result));
            return false;
        }
        Layer.flags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
        Layer.space = XR_NULL_HANDLE;
        Current.Store(EStatus::Ready);
        return true;
    }

    void Release()
    {
        if (Layer.layerHandle) DestroyLayer(Layer.layerHandle);
        Layer.layerHandle = XR_NULL_HANDLE;
        if (Pass) DestroyPass(Pass);
        Pass = XR_NULL_HANDLE;
    }

    PFN_xrCreatePassthroughFB CreatePass = nullptr;
    PFN_xrPassthroughStartFB StartPass = nullptr;
    PFN_xrPassthroughLayerResumeFB ResumeLayer = nullptr;
    PFN_xrDestroyPassthroughFB DestroyPass = nullptr;
    PFN_xrCreatePassthroughLayerFB CreateLayer = nullptr;
    PFN_xrDestroyPassthroughLayerFB DestroyLayer = nullptr;
    XrPassthroughFB Pass = XR_NULL_HANDLE;
    XrCompositionLayerPassthroughFB Layer{XR_TYPE_COMPOSITION_LAYER_PASSTHROUGH_FB};
    TAtomic<bool> bRestart{false};
    TAtomic<bool> bFatal{false};
    bool bSupported = false;
    bool bFailed = false;
    bool bSawCover = false;
    int32 LastCount = -1;
    uint32 MaxLayers = 2;
};

IMPLEMENT_MODULE(FSunForgeXRModule, SunForgeXR)
#else
// Desktop validation uses just the platform-independent mesh fitter.
IMPLEMENT_MODULE(FDefaultModuleImpl, SunForgeXR)
#endif

