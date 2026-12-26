#pragma once

#include "CoreMinimal.h"
#include "Async/Future.h"
#include "Components/ActorComponent.h"
#include "Components/StereoLayerComponent.h"
#include "SunForgeRealityCue.generated.h"

class UAudioComponent;
class USoundAttenuation;
class USoundWave;
class UTexture2D;

/** Unlike the full-eye fade, the location title has a fixed pose in the room. */
UCLASS()
class USunForgeLocationLayer final : public UStereoLayerComponent
{
    GENERATED_BODY()

public:
    USunForgeLocationLayer(const FObjectInitializer& Initializer);
};

/** Extends the opening in its own world so the music and headset pose survive the cut. */
UCLASS()
class USunForgeRealityCue final : public UActorComponent
{
    GENERATED_BODY()

public:
    USunForgeRealityCue();
    void FollowMovie(double MovieSeconds, double Duration);
    bool BeginReveal();
    bool WantsGate() const;
    void EnableGate() { bGateEnabled = true; }
    bool ReleaseToGate();
    bool Advance(float DeltaSeconds);
    void Finish();

protected:
    virtual void BeginPlay() override;

private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FSunForgeRealityTitleTest;
#endif
    void Prepare();
    void ShowFrame(float Seconds);
    void PlayTitleSound(USoundWave* Sound, float Gain);
    void SetVeil(uint8 Alpha);
    bool IsPreview() const;

    UPROPERTY()
    TObjectPtr<USoundWave> GateMusic;

    UPROPERTY()
    TObjectPtr<USoundWave> Glow;

    UPROPERTY()
    TObjectPtr<USoundWave> Cinders;

    UPROPERTY(Transient)
    TObjectPtr<USoundAttenuation> TitleAttenuation;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> Music;

    UPROPERTY(Transient)
    TObjectPtr<UStereoLayerComponent> Veil;

    UPROPERTY(Transient)
    TObjectPtr<UStereoLayerComponent> Title;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> VeilTexture;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> TitleTexture;

    TSharedPtr<TArray<uint8>, ESPMode::ThreadSafe> Sequence;
    TSharedPtr<class FSunForgeInscription> Inscription;
    TFuture<TArray<uint8>> PendingPixels;
    uint32 PendingOffset = 0;
    uint32 PreviousOffset = 0;
    int32 VeilAlpha = 255;
    float Elapsed = 0.f;
    float Waiting = 0.f;
    FTransform TitleAnchor = FTransform::Identity;
    bool bGlowPlayed = false;
    bool bCindersPlayed = false;
    bool bGateEnabled = false;
    bool bPrepared = false;
    bool bPlayedMusic = false;
    bool bRevealing = false;
};

