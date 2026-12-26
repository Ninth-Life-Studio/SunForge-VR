#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Reality/SunForgeGatePreview.h"
#include "SunForgeOpening.generated.h"

class UMediaPlayer;
class UMediaSoundComponent;
class UMediaTexture;
class UStaticMeshComponent;
class USunForgeRealityCue;

/** L_Opening keeps the same camera through the film, passthrough and gate. */
UCLASS()
class SUNFORGEVR_API ASunForgeOpeningGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ASunForgeOpeningGameMode();
};

UCLASS()
class SUNFORGEVR_API ASunForgeOpeningPawn : public ASunForgeGatePawn
{
    GENERATED_BODY()

public:
    ASunForgeOpeningPawn();
    virtual void Tick(float DeltaSeconds) override;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Screen;

    UPROPERTY()
    TObjectPtr<UMediaSoundComponent> Sound;

    UPROPERTY()
    TObjectPtr<USunForgeRealityCue> Reality;

    UPROPERTY(Transient)
    TObjectPtr<class USunForgeMeshPreview> MeshPreview;

    UPROPERTY(Transient)
    TObjectPtr<UMediaPlayer> Player;

    UPROPERTY(Transient)
    TObjectPtr<UMediaTexture> Video;

    UFUNCTION()
    void PlaybackEnded();

    UFUNCTION()
    void OpenFailed(FString Url);

    void StartOpening();
    bool AwaitRoomAccess(float DeltaSeconds);
    void ContinueToGame();

    FTimespan LastPosition = FTimespan::Zero();
    float SecondsWithoutProgress = 0.0f;
    float AccessWait = 0.f;
    bool bAskedForRoom = false;
    bool bAccessAnswered = false;
    bool bScanStarted = false;
    bool bAccessGranted = false;
    bool bFinished = false;
    bool bInReality = false;
};
