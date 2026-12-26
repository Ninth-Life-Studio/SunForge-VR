#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/Actor.h"
#include "SunForgeGoldFlow.generated.h"

class UMaterialInterface;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

USTRUCT()
struct FGoldStroke
{
    GENERATED_BODY()

    // X,Y in design units, Z = distance along centre-line (0..1), W = half width.
    UPROPERTY(EditAnywhere, Category="Path") TArray<FVector4> Knots;
    UPROPERTY(EditAnywhere, Category="Path") float Start = 0;
    UPROPERTY(EditAnywhere, Category="Path") float Duration = 1;
    UPROPERTY(EditAnywhere, Category="Path") float Light = 1;
    UPROPERTY(EditAnywhere, Category="Path") float Retreat = 5;
    UPROPERTY(EditAnywhere, Category="Path") float RetreatDuration = 1;
};

UCLASS(BlueprintType)
class SUNFORGEVR_API USunForgeGoldPattern : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="Gold") TArray<FGoldStroke> Strokes;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Gold") float Duration = 7.6f;
};

// One instance owns one ribbon mesh and one material clock, regardless of face count.
// The source scan is never retained. Multiple instances can share a pattern.
UCLASS(Blueprintable)
class SUNFORGEVR_API ASunForgeGoldFlow : public AActor
{
    GENERATED_BODY()
public:
    ASunForgeGoldFlow();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gold|Shape")
    TObjectPtr<USunForgeGoldPattern> Pattern;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gold|Shape")
    TObjectPtr<UMaterialInterface> FlowMaterial;
    // Width of the original 1600-unit design in cm. Local +Y is right, +Z is up.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gold|Shape", meta=(ClampMin="5",ClampMax="1500",Units="cm"))
    float Span = 300.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gold|Shape", meta=(ClampMin="0",ClampMax="1",Units="cm"))
    float SurfaceOffset = .15f;
    // Optional existing procedural or CPU-readable static mesh, not a floor plane.
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Gold|Shape")
    TObjectPtr<AActor> SurfaceActor;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gold|Style")
    FLinearColor Gold = FLinearColor(1.f,.53f,.105f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gold|Style", meta=(ClampMin="0.4",ClampMax="2"))
    float Thickness = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gold|Playback", meta=(ClampMin="0.05",ClampMax="4"))
    float Speed = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gold|Playback")
    bool bLoop = false;
    // Keep all lines after the last tip arrives. Takes priority over Loop.
    // Select before binding: the retention times are baked into the ribbon UVs.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Gold|Playback")
    bool bHoldAfterGrowth = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gold|Playback")
    bool bAutoPlay = true;
    UPROPERTY(EditAnywhere, Category="Gold|Playback", meta=(ClampMin="0",ClampMax="7.6",Units="s"))
    float PreviewTime = 4.35f;

    // World-space cm. Seed at this actor's origin. A failed fit clears the effect.
    UFUNCTION(BlueprintCallable, Category="Gold")
    bool ConformToTriangles(const TArray<FVector>& WorldVertices, const TArray<int32>& Indices);
    UFUNCTION(BlueprintCallable, Category="Gold")
    bool ConformToComponent(UProceduralMeshComponent* Component);
    // Read one authorised snapshot from an already running SunForgeXR scan.
    // No permission request, sensor start or camera read occurs in this actor.
    UFUNCTION(BlueprintCallable, Category="Gold")
    bool ConformToRoom();
    // Follow an already active PICO scan. Does not acquire permissions or start sensors.
    UFUNCTION(BlueprintCallable, Category="Gold")
    void FollowRoom(float UpdateInterval = .75f);
    // Freeze the current surface without interrupting the stroke clock.
    UFUNCTION(BlueprintCallable, Category="Gold")
    void StopFollowingRoom();
    UFUNCTION(BlueprintCallable, CallInEditor, Category="Gold")
    bool Rebuild();
    UFUNCTION(BlueprintCallable, Category="Gold")
    void PlayFromStart();
    UFUNCTION(BlueprintCallable, Category="Gold")
    void Seek(float Seconds, bool bPlay = false);
    UFUNCTION(BlueprintCallable, Category="Gold")
    void SetStyle(FLinearColor Tint, float LineScale);
    UFUNCTION(BlueprintCallable, Category="Gold")
    void ClearFlow();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Gold")
    TObjectPtr<UProceduralMeshComponent> Strands;

    virtual void Tick(float DeltaSeconds) override;
    virtual void OnConstruction(const FTransform& Transform) override;
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Instance;
    float Elapsed = 0;
    bool bBound = false;
    bool bWantsPlayback = false;
    FTimerHandle RoomTimer;
    uint64 LastRevision = MAX_uint64;
    FTransform LastPose = FTransform::Identity;
    void RefreshRoom();
    void ResetMesh();
    bool FitWorld(const TArray<FVector>& Vertices,const TArray<int32>& Indices);
    bool FitRoom();
    bool Build(const TArray<FVector>& LocalVertices, const TArray<int32>& Indices, bool bFree);
};

