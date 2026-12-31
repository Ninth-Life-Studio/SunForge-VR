#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "SunForgeGuide.generated.h"

class UAudioComponent;
class USoundAttenuation;
class USoundWave;
class UTexture2D;
struct FGuideFrame;

/** One world-space subtitle surface and a voice anchored in the gate opening. */
UCLASS()
class USunForgeGuide final : public UProceduralMeshComponent
{
    GENERATED_BODY()
public:
    USunForgeGuide(const FObjectInitializer& Init);
    void Prepare();
    void Introduce(FVector Eye, USoundAttenuation* Settings);
    void KeepClearOfRing(const FVector& RingPoint);
    void Open(FVector Eye, USoundAttenuation* Settings);
    void Advance(float Delta);
    void PauseVoice(bool bPause);
    void ResetGuide();

private:
    void PlayLine(int32 Index);
    void Present(int32 Layout, TArray<uint8>& Pixels);
    UPROPERTY(Transient) TArray<TObjectPtr<USoundWave>> Lines;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Playing;
    UPROPERTY(Transient) TObjectPtr<USoundAttenuation> Attenuation;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Surface;
    TArray<TSharedPtr<TArray<uint8>>> Clips;
    TFuture<TSharedPtr<FGuideFrame>> Pending;
    TSharedPtr<FGuideFrame> Frame;
    FVector Anchor = FVector::ZeroVector;
    float DawnTime = -1.f;
    float LineTime = 0.f;
    int32 NextLine = 1;
    int32 Current = INDEX_NONE;
    int32 Panel = INDEX_NONE;
    bool bPaused = false;
};