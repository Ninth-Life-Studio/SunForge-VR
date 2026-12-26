#include "SunForgeRealityCue.h"
#include "SunForgeInscription.h"

#include "Async/Async.h"
#include "Components/AudioComponent.h"
#include "Components/StereoLayerComponent.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHITypes.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"
#if PLATFORM_ANDROID
#include "SunForgeXR.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogSunForgeReality, Log, All);

namespace
{
    // 60 fps master. The final credit ends on frame 1314. Only the
    // remaining black frames may be covered by the full-eye MR veil.
    constexpr double MusicCue = 468. / 60.;
    constexpr double CreditsEnd = 1314. / 60.;
    constexpr float RevealLength = 2.60f;
    constexpr float TitleCue = RevealLength + 0.35f;
    constexpr float TitleDuration = 4.60f;
    constexpr float ExitCue = TitleCue + TitleDuration + .55f;
    constexpr float PreviewEnd = 18.20f;
    constexpr float PreviewCover = .42f;
    constexpr int32 W = 960, H = 480, Rate = 36, Frames = 166;
    constexpr int32 SfrDirectoryBytes = 20 + Frames * 8;
    constexpr int32 VeilSize = 32;

    FTransform MakeTitleAnchor(const FVector& Start, double Units)
    {
        // Local tracking puts the opening spawn at eye level. The 1 m high
        // title crop is centred 100 pixels above the source frame's horizon.
        const FVector Offset(2.5, 0., 100. / H);
        return FTransform(Start + Offset * Units);
    }

    uint32 ReadWord(const TArray<uint8>& Bytes, int32 Index)
    {
        uint32 Value;
        FMemory::Memcpy(&Value, Bytes.GetData() + Index, sizeof(Value));
        return INTEL_ORDER32(Value);
    }

    bool LoadSequence(TArray<uint8>& Bytes)
    {
        const FString File = FPaths::ProjectContentDir() / TEXT("SunForgeVR/Scenes/Reality/UI/Location.sfr");
        if (!FFileHelper::LoadFileToArray(Bytes, *File) || Bytes.Num() < SfrDirectoryBytes
            || ReadWord(Bytes, 0) != 0x31524653 || ReadWord(Bytes, 4) != W || ReadWord(Bytes, 8) != H
            || ReadWord(Bytes, 12) != Rate || ReadWord(Bytes, 16) != Frames)
        {
            return false;
        }
        for (int32 Index = 20; Index < SfrDirectoryBytes; Index += 8)
        {
            const uint32 Offset = ReadWord(Bytes, Index);
            const uint32 Size = ReadWord(Bytes, Index + 4);
            if (Size && (Offset < SfrDirectoryBytes || uint64(Offset) + Size > uint64(Bytes.Num()))) return false;
        }
        return true;
    }

    UTexture2D* MakeSurface(int32 Width, int32 Height, uint8 Alpha)
    {
        TArray<uint8> Data;
        Data.SetNumZeroed(Width * Height * 4);
        if (Alpha) for (int32 i = 3; i < Data.Num(); i += 4) Data[i] = Alpha;
        return UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8, NAME_None, Data);
    }

    void Upload(UTexture2D* Target, int32 Width, int32 Height, TArray<uint8>&& Pixels)
    {
        // Regions and pixels must both survive until the render thread consumes them.
        struct FUpload
        {
            FUpdateTextureRegion2D Region;
            TArray<uint8> Data;
        };
        auto Copy = MakeShared<FUpload, ESPMode::ThreadSafe>();
        Copy->Region = FUpdateTextureRegion2D(0, 0, 0, 0, Width, Height);
        Copy->Data = MoveTemp(Pixels);
        Target->UpdateTextureRegions(0, 1, &Copy->Region, Width * 4, 4, Copy->Data.GetData(),
            [Copy](uint8*, const FUpdateTextureRegion2D*) {});
    }
}

USunForgeLocationLayer::USunForgeLocationLayer(const FObjectInitializer& Initializer)
    : Super(Initializer)
{
    StereoLayerType = SLT_WorldLocked;
}

USunForgeRealityCue::USunForgeRealityCue()
{
    static ConstructorHelpers::FObjectFinder<USoundWave> Track(
        TEXT("/Game/SunForgeVR/Scenes/Reality/Audio/SW_GateMusic.SW_GateMusic"));
    GateMusic = Track.Object;
    static ConstructorHelpers::FObjectFinder<USoundWave> Enter(
        TEXT("/Game/SunForgeVR/Scenes/Reality/Audio/SW_UI_Glow.SW_UI_Glow"));
    static ConstructorHelpers::FObjectFinder<USoundWave> Leave(
        TEXT("/Game/SunForgeVR/Scenes/Reality/Audio/SW_UI_Cinders.SW_UI_Cinders"));
    Glow = Enter.Object;
    Cinders = Leave.Object;
}

void USunForgeRealityCue::BeginPlay()
{
    Super::BeginPlay();
    // Capture the map's starting point before the movie. World +X stays
    // forward even if the viewer moves or turns before the title appears.
    TitleAnchor = MakeTitleAnchor(GetOwner()->GetActorLocation(),
        UHeadMountedDisplayFunctionLibrary::GetWorldToMetersScale(this));
}

bool USunForgeRealityCue::IsPreview() const
{
#if PLATFORM_ANDROID
    return UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
#elif !UE_BUILD_SHIPPING
    return FParse::Param(FCommandLine::Get(), TEXT("PreviewReality"));
#else
    return false;
#endif
}

bool USunForgeRealityCue::WantsGate() const
{
#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("PreviewRoom"))) return false;
#endif
    return IsPreview();
}

void USunForgeRealityCue::FollowMovie(double MovieSeconds, double Duration)
{
    if (!IsPreview()) return;
    // Use the actual movie clock, so decoder startup doesn't move the musical cue.
    if (MovieSeconds >= MusicCue && !bPlayedMusic && GateMusic)
    {
        bPlayedMusic = true;
        Music = UGameplayStatics::SpawnSound2D(this, GateMusic, .34f);
        UE_LOG(LogSunForgeReality, Log, TEXT("SW_GateMusic at %.3f s, playing=%d"), MovieSeconds, IsValid(Music));
    }
    // Warm up during the 1.5 s black interval before the first name.
    if (MovieSeconds >= MusicCue + .25 && !bPrepared) Prepare();
    if (Veil && !Veil->IsVisible() && MovieSeconds >= CreditsEnd
        && Duration > 0. && MovieSeconds >= Duration - .35)
    {
        Veil->SetVisibility(true);
        UE_LOG(LogSunForgeReality, Log, TEXT("Credits clear, covering movie at %.3f s"), MovieSeconds);
    }
}

void USunForgeRealityCue::Prepare()
{
    bPrepared = true;
    Sequence = MakeShared<TArray<uint8>, ESPMode::ThreadSafe>();
    if (!LoadSequence(*Sequence))
    {
        UE_LOG(LogSunForgeReality, Warning, TEXT("Missing or invalid location cue."));
        Sequence.Reset();
    }

    const double Units = UHeadMountedDisplayFunctionLibrary::GetWorldToMetersScale(this);
    auto AddOverlay = [this, Units](UTexture2D* Texture, FVector Location, FVector2D Size, int32 Priority, bool bWorld)
    {
        UStereoLayerComponent* Overlay = bWorld ? NewObject<USunForgeLocationLayer>(GetOwner())
                                               : NewObject<UStereoLayerComponent>(GetOwner());
        Overlay->SetupAttachment(GetOwner()->GetRootComponent());
        if (bWorld) Overlay->SetAbsolute(true, true, true);
        Overlay->SetVisibility(false);
        Overlay->SetRelativeLocation(Location * Units);
        Overlay->SetQuadSize(Size * Units);
        Overlay->SetPriority(Priority);
        Overlay->bLiveTexture = true;
        Overlay->SetTexture(Texture);
        Overlay->RegisterComponent();
        return Overlay;
    };

    // A head-locked black veil covers both eyes. Its alpha controls the fade
    // independently of the runtime's optional passthrough styling support.
    VeilTexture = MakeSurface(VeilSize, VeilSize, 255);
    Veil = AddOverlay(VeilTexture, FVector(1.5, 0, 0), FVector2D(12, 12), 20, false);
    if (Sequence)
    {
        TitleTexture = MakeSurface(W, H, 0);
#if PLATFORM_ANDROID
        const bool bNative = SunForgeXR::HasNativeQuads();
#else
        const bool bNative = true;
#endif
        Title = AddOverlay(TitleTexture, FVector::ZeroVector, FVector2D(2, 1), 10, bNative);
        if (bNative) Title->SetWorldTransform(TitleAnchor);
        TitleAttenuation = NewObject<USoundAttenuation>(this);
        TitleAttenuation->Attenuation.bSpatialize = true;
        TitleAttenuation->Attenuation.bAttenuate = false;
    }
#if PLATFORM_ANDROID
    SunForgeXR::Request(SunForgeXR::ERequest::Warmup);
#elif PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
    // The original room transition is now only a desktop test fixture.
    if (FParse::Param(FCommandLine::Get(), TEXT("PreviewRoom")))
        Inscription = MakeShared<FSunForgeInscription>();
#endif
    UE_LOG(LogSunForgeReality, Log, TEXT("Warming up, title bytes=%d"), Sequence ? Sequence->Num() : 0);
}

bool USunForgeRealityCue::BeginReveal()
{
    if (!bPrepared || !VeilTexture) return false;
#if PLATFORM_ANDROID
    if (SunForgeXR::Status() == SunForgeXR::EStatus::Unavailable) return false;
#endif
    Veil->SetVisibility(true);
    return true;
}

void USunForgeRealityCue::SetVeil(uint8 Alpha)
{
    if (VeilAlpha == Alpha) return;
    VeilAlpha = Alpha;
    TArray<uint8> Pixels;
    Pixels.SetNumZeroed(VeilSize * VeilSize * 4);
    for (int32 i = 3; i < Pixels.Num(); i += 4) Pixels[i] = Alpha;
    Upload(VeilTexture, VeilSize, VeilSize, MoveTemp(Pixels));
    // Keep a transparent quad alive when the title has dissolved. During MR
    // there is no opaque game projection and OpenXR still needs a layer.
}

void USunForgeRealityCue::PlayTitleSound(USoundWave* Sound, float Gain)
{
    if (!Sound || !TitleAttenuation) return;
    UGameplayStatics::PlaySoundAtLocation(this, Sound, TitleAnchor.GetLocation(), Gain, 1.f, 0.f, TitleAttenuation);
    UE_LOG(LogSunForgeReality, Log, TEXT("Spatial cue %s at %.3f s"), *Sound->GetName(), Elapsed);
}

void USunForgeRealityCue::ShowFrame(float Seconds)
{
    if (!Title || !TitleTexture || !Sequence || Seconds < 0) return;
    if (Seconds >= TitleDuration)
    {
        Title->SetVisibility(false);
        Sequence.Reset();
        UE_LOG(LogSunForgeReality, Log, TEXT("Location complete at %.3f s"), Elapsed);
        return;
    }

    if (Title->GetStereoLayerType() != SLT_WorldLocked)
    {
        // Emulated world layers would be discarded with the game projection.
        // Only the conversion to eye space depends on the current head pose.
        FRotator Orientation = FRotator::ZeroRotator;
        FVector Position = FVector::ZeroVector;
        UHeadMountedDisplayFunctionLibrary::GetOrientationAndPosition(Orientation, Position);
        const FTransform Head = FTransform(Orientation, Position) *
            UHeadMountedDisplayFunctionLibrary::GetTrackingToWorldTransform(this);
        Title->SetRelativeTransform(TitleAnchor.GetRelativeTransform(Head));
    }
    if (PreviousOffset && !bGlowPlayed && Seconds >= 0.19f && Seconds < 1.15f)
    {
        bGlowPlayed = true;
        PlayTitleSound(Glow, 0.72f);
    }
    if (PreviousOffset && !bCindersPlayed && Seconds >= 2.57f && Seconds < 3.56f)
    {
        bCindersPlayed = true;
        PlayTitleSound(Cinders, 1.15f);
    }

    // One pending decode at a time. If rendering stalls, skip to the current
    // frame rather than replaying a backlog of particles over the room.
    if (PendingPixels.IsValid())
    {
        if (!PendingPixels.IsReady()) return;
        TArray<uint8> Pixels = PendingPixels.Consume();
        if (Pixels.Num() != W * H * 4)
        {
            Title->SetVisibility(false);
            Sequence.Reset();
            UE_LOG(LogSunForgeReality, Warning, TEXT("Location frame decompression failed."));
            return;
        }
        Upload(TitleTexture, W, H, MoveTemp(Pixels));
        Title->SetVisibility(true);
        PreviousOffset = PendingOffset;
    }

    const int32 Index = FMath::Clamp(FMath::FloorToInt(Seconds * Rate), 0, Frames - 1);
    const uint32 Offset = ReadWord(*Sequence, 20 + 8 * Index);
    const uint32 Size = ReadWord(*Sequence, 24 + 8 * Index);
    if (!Size)
    {
        Title->SetVisibility(false);
        return;
    }
    if (PreviousOffset == Offset) return;
    PendingOffset = Offset;
    PendingPixels = Async(EAsyncExecution::ThreadPool, [Data = Sequence, Offset, Size]()
    {
        TArray<uint8> Bytes;
        Bytes.SetNumUninitialized(W * H * 4);
        if (!FCompression::UncompressMemory(NAME_Zlib, Bytes.GetData(), Bytes.Num(), Data->GetData() + Offset, Size))
        {
            Bytes.Reset();
        }
        return Bytes;
    });
}

bool USunForgeRealityCue::Advance(float DeltaSeconds)
{
    if (!bRevealing)
    {
        Waiting += DeltaSeconds;
#if PLATFORM_ANDROID
        const auto Status = SunForgeXR::Status();
        if (Status == SunForgeXR::EStatus::Unavailable || Waiting > 2.f) return false;
        if (Status == SunForgeXR::EStatus::Ready)
        {
            SunForgeXR::Request(SunForgeXR::ERequest::Visible);
        }
        if (Status != SunForgeXR::EStatus::Presenting) return true;
#endif
        bRevealing = true;
        UE_LOG(LogSunForgeReality, Log, TEXT("Reveal started."));
        return true;
    }
#if PLATFORM_ANDROID
    if (SunForgeXR::Status() == SunForgeXR::EStatus::Unavailable) return false;
#endif
    const float EndOfVisit = Inscription ? PreviewEnd : ExitCue + RevealLength;
    const float FadeStart = Inscription ? PreviewEnd - PreviewCover : ExitCue;
    const float Previous = Elapsed;
    Elapsed += DeltaSeconds;
    const float Brightness = FMath::SmoothStep(0.f, RevealLength, Elapsed)
        * (bGateEnabled ? 1.f : 1.f - FMath::SmoothStep(FadeStart, EndOfVisit, Elapsed));
    SetVeil(static_cast<uint8>(FMath::RoundToInt(255.f * (1.f - FMath::Pow(Brightness, 1.7f)))));
    ShowFrame(Elapsed - TitleCue);
    if (bGateEnabled) return true;
    if (Previous < ExitCue && Elapsed >= ExitCue)
    {
        if (Inscription) Inscription->Begin(GetOwner());
        else if (IsValid(Music)) Music->FadeOut(RevealLength, 0.f);
    }
    if (Inscription && Elapsed >= ExitCue) Inscription->Advance(GetOwner(), Elapsed - ExitCue);
    return Elapsed < EndOfVisit + 0.12f;
}

bool USunForgeRealityCue::ReleaseToGate()
{
    if (!bGateEnabled || !bRevealing || Elapsed < ExitCue) return false;
    // Only retire title layers. The song continues to its natural end and
    // the gate takes over the very same passthrough session this frame.
    bGateEnabled = false;
    if (IsValid(Title)) Title->SetVisibility(false);
    if (IsValid(Veil)) Veil->SetVisibility(false);
    Sequence.Reset();
    UE_LOG(LogSunForgeReality, Log, TEXT("Gate handoff at %.3f s, veil alpha=%d"), Elapsed, VeilAlpha);
    return true;
}

void USunForgeRealityCue::Finish()
{
    if (Inscription) Inscription->End();
    Inscription.Reset();
#if PLATFORM_ANDROID
    SunForgeXR::Request(SunForgeXR::ERequest::Off);
#endif
    if (IsValid(Music)) Music->Stop();
    Music = nullptr;
    if (IsValid(Title)) Title->SetVisibility(false);
    if (IsValid(Veil)) Veil->SetVisibility(false);
    Sequence.Reset();
}

