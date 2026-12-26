#include "SunForgeOpening.h"
#include "SunForgeRealityCue.h"
#include "SunForgeMeshPreview.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MediaPlayer.h"
#include "MediaSoundComponent.h"
#include "MediaTexture.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"
#if PLATFORM_ANDROID
#include "AndroidPermissionCallbackProxy.h"
#include "AndroidPermissionFunctionLibrary.h"
#include "SunForgeRoom.h"
#include "SunForgeXR.h"
#include <android/log.h>
#endif

DEFINE_LOG_CATEGORY_STATIC(LogSunForgeOpening, Log, All);

ASunForgeOpeningGameMode::ASunForgeOpeningGameMode()
{
    DefaultPawnClass = ASunForgeOpeningPawn::StaticClass();
}

ASunForgeOpeningPawn::ASunForgeOpeningPawn()
{
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(
        TEXT("/Game/SunForgeVR/Shared/UI/Opening/M_OpeningScreen.M_OpeningScreen"));
    Screen = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OpeningScreen"));
    Screen->SetupAttachment(GetRootComponent());
    Screen->SetStaticMesh(Plane.Object);
    Screen->SetMaterial(0, Material.Object);
    Screen->SetVisibility(false);
    Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Screen->SetGenerateOverlapEvents(false);
    Screen->SetCanEverAffectNavigation(false);
    Screen->SetCastShadow(false);

    Sound = CreateDefaultSubobject<UMediaSoundComponent>(TEXT("OpeningAudio"));
    Sound->SetupAttachment(GetRootComponent());
    Sound->bAllowSpatialization = false;
    Sound->bAutoActivate = false;
    Reality = CreateDefaultSubobject<USunForgeRealityCue>(TEXT("Reality"));
}

void ASunForgeOpeningPawn::BeginPlay()
{
    Super::BeginPlay();
    if (USunForgeMeshPreview::Enabled())
    {
        MeshPreview = NewObject<USunForgeMeshPreview>(this, TEXT("RawScan"));
        MeshPreview->SetupAttachment(GetRootComponent());
        MeshPreview->RegisterComponent();
        return;
    }
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("SkipOpening")))
    {
        bFinished = true;
        return;
    }
#endif
    // Build the hidden passage before starting the movie, outside the
    // time-sensitive handoff. Keep the existing fallback if assets are absent.
    if (Reality->WantsGate() && PrepareGate(false))
        Reality->EnableGate();
}

bool ASunForgeOpeningPawn::AwaitRoomAccess(float DeltaSeconds)
{
#if PLATFORM_ANDROID
    if (!SunForgeXR::HasNativeQuads() || !SunForgeXR::SupportsRoom()) return false;
    const FString Permission(TEXT("com.picovr.permission.SPATIAL_DATA"));
    if (!bAskedForRoom)
    {
        bAskedForRoom = true;
        if (!UAndroidPermissionFunctionLibrary::CheckPermission(Permission))
        {
            UAndroidPermissionCallbackProxy::GetInstance()->OnPermissionsGrantedDelegate.AddWeakLambda(this,
                [this, Permission](const TArray<FString>& Names, const TArray<bool>&)
                {
                    if (Names.Contains(Permission)) bAccessAnswered = true;
                });
            UAndroidPermissionFunctionLibrary::AcquirePermissions({Permission});
        }
        else bAccessAnswered = true;
    }
    AccessWait += DeltaSeconds;
    if (!bAccessAnswered && AccessWait < 30.f) return true;
    const bool bGranted = UAndroidPermissionFunctionLibrary::CheckPermission(Permission);
    __android_log_print(ANDROID_LOG_INFO, "SunForgeMR", "spatial access=%d", int32(bGranted));
    bAccessGranted = bGranted;
#endif
    return false;
}

void ASunForgeOpeningPawn::StartOpening()
{
    // Anchor once at eye level, so the image stays in the world when the viewer looks away.
    FRotator Orientation = FRotator::ZeroRotator;
    FVector Eyes = FVector::ZeroVector;
    if (UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled())
    {
        UHeadMountedDisplayFunctionLibrary::GetOrientationAndPosition(Orientation, Eyes);
    }
    const FRotator Yaw(0, Orientation.Yaw, 0);
    const float Units = UHeadMountedDisplayFunctionLibrary::GetWorldToMetersScale(this);
    Screen->SetRelativeLocation(Eyes + Yaw.Vector() * (2.5f * Units));
    Screen->SetRelativeRotation(Yaw.Quaternion() *
        FRotationMatrix::MakeFromXY(FVector::RightVector, -FVector::UpVector).ToQuat());
    Screen->SetRelativeScale3D(FVector(4.0, 2.25, 1.0) * (Units / 100.f));

    UMaterialInstanceDynamic* Surface = Screen->CreateDynamicMaterialInstance(0);
    if (!Surface || !Screen->GetStaticMesh())
    {
        UE_LOG(LogSunForgeOpening, Warning, TEXT("Missing opening screen, continuing."));
        bFinished = true;
        return;
    }

    Player = NewObject<UMediaPlayer>(this);
    Player->PlayOnOpen = true;
    Player->SetLooping(false);
    Player->OnEndReached.AddDynamic(this, &ASunForgeOpeningPawn::PlaybackEnded);
    Player->OnMediaOpenFailed.AddDynamic(this, &ASunForgeOpeningPawn::OpenFailed);
    Video = NewObject<UMediaTexture>(this);
    Video->NewStyleOutput = true;
    Video->AutoClear = true;
    Video->ClearColor = FLinearColor::Black;
    Video->SetMediaPlayer(Player);
    Video->UpdateResource();
    Surface->SetTextureParameterValue(TEXT("Movie"), Video);
    Screen->SetVisibility(true);

#if PLATFORM_ANDROID
    // AndroidMedia decodes the MP4 and plays its embedded stereo track natively.
    Player->SetDesiredPlayerName(TEXT("AndroidMedia"));
#else
    Sound->SetMediaPlayer(Player);
    Sound->Start();
#endif
    const FString Movie = FPaths::ProjectContentDir() / TEXT("Movies/SunForgeVR/Opening.mp4");
    UE_LOG(LogSunForgeOpening, Log, TEXT("Opening %s"), *Movie);
    if (!Player->OpenFile(Movie))
    {
        OpenFailed(Movie);
    }
}

void ASunForgeOpeningPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (IsGateRunning()) return;
    if (MeshPreview)
    {
        if (!bScanStarted)
        {
            if (AwaitRoomAccess(DeltaSeconds)) return;
            bScanStarted = true;
            MeshPreview->BeginPreview(bAccessGranted);
        }
        MeshPreview->AdvancePreview(DeltaSeconds);
        return;
    }
    if (bInReality)
    {
        if (!Reality->Advance(DeltaSeconds))
        {
            ContinueToGame();
        }
        else if (Reality->ReleaseToGate())
        {
            bInReality=false;
            StartGate();
        }
        return;
    }
    if (bFinished)
    {
        if (Player && !Player->HasError() && Reality->BeginReveal())
        {
            Screen->SetVisibility(false);
            Sound->Stop();
            Player->Close();
            bInReality = true;
        }
        else
        {
            ContinueToGame();
        }
        return;
    }

    SecondsWithoutProgress += DeltaSeconds;
    if (!Player)
    {
        // Give OpenXR a chance to supply its initial pose before positioning the screen.
        if (UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()
            && !UHeadMountedDisplayFunctionLibrary::HasValidTrackingPosition() && SecondsWithoutProgress < 2.f)
        {
            return;
        }
        SecondsWithoutProgress = 0.f;
        StartOpening();
        return;
    }

    const FTimespan Now = Player->GetTime();
    Reality->FollowMovie(Now.GetTotalSeconds(), Player->GetDuration().GetTotalSeconds());
    if (Now > LastPosition)
    {
        LastPosition = Now;
        SecondsWithoutProgress = 0.f;
    }
    if (Player->HasError() || SecondsWithoutProgress > 6.f)
    {
        UE_LOG(LogSunForgeOpening, Warning, TEXT("Playback failed or stalled at %.2fs. Continuing."), Now.GetTotalSeconds());
        ContinueToGame();
    }
}

void ASunForgeOpeningPawn::PlaybackEnded()
{
    UE_LOG(LogSunForgeOpening, Log, TEXT("Finished %s, %.2fs, %d x %d"), *Player->GetPlayerName().ToString(),
        Player->GetDuration().GetTotalSeconds(), Video->GetWidth(), Video->GetHeight());
    bFinished = true;
}

void ASunForgeOpeningPawn::OpenFailed(FString Url)
{
    UE_LOG(LogSunForgeOpening, Warning, TEXT("Could not open %s. Continuing."), *Url);
    bFinished = true;
}

void ASunForgeOpeningPawn::ContinueToGame()
{
    SetActorTickEnabled(false);
    Reality->Finish();
    UGameplayStatics::OpenLevel(this, TEXT("/Game/SunForgeVR/Maps/L_Startup"));
}

void ASunForgeOpeningPawn::EndPlay(const EEndPlayReason::Type Reason)
{
    if (MeshPreview) MeshPreview->EndPreview();
    Reality->Finish();
    if (Player)
    {
        Player->OnEndReached.RemoveAll(this);
        Player->OnMediaOpenFailed.RemoveAll(this);
        Sound->Stop();
        Sound->SetMediaPlayer(nullptr);
        Video->SetMediaPlayer(nullptr);
        Player->Close();
    }
    Super::EndPlay(Reason);
}
