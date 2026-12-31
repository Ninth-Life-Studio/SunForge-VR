#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "SunForgeGatePreview.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class USoundWave;
class USoundAttenuation;

/** The standalone gate maps share this mode. No video, room capture or pose visualizer. */
UCLASS()
class SUNFORGEVR_API ASunForgeGatePreviewMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ASunForgeGatePreviewMode();
};

/** Shared gate sequence. The opening holds it dormant while the film and title play. */
UCLASS(Abstract)
class SUNFORGEVR_API ASunForgeGatePawn : public APawn
{
    GENERATED_BODY()
public:
    ASunForgeGatePawn();
    virtual void Tick(float DeltaSeconds) override;
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool PrepareGate(bool bPreview);
    void StartGate();
    bool IsGateRunning() const { return bGateRunning; }
private:
    bool BindGateScene();
    void PlaceScenery(const FVector& Eye);
    void SetSceneryVisible(bool bVisible, bool bThroughPortal);
    void MoveGate(const FVector& Position);
    void UpdateColumnVisibility();

    // Only translate top-level actors. Child transforms, including the stone
    // sockets below each column, stay exactly as authored across replays.
    struct FScenePiece
    {
        TWeakObjectPtr<AActor> Actor;
        bool bPortalMaterial;
    };
    TArray<FScenePiece> Scenery;
    TArray<TWeakObjectPtr<AActor>> SolidColumns;
    TMap<TWeakObjectPtr<UMaterialInstanceDynamic>,float> ColumnHighlights;
    TMap<TWeakObjectPtr<AActor>, FVector> SceneryRoots;
    FVector AuthoredEye = FVector::ZeroVector;
    FVector AuthoredGate = FVector::ZeroVector;
    FVector FrameOffset = FVector::ZeroVector;
    FTransform LeftRest, RightRest;
    FQuat RingRest = FQuat::Identity;
    UPROPERTY(Transient) TObjectPtr<class ULevelStreamingDynamic> GateLevel;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> PassageMaterials;
    UPROPERTY(Transient) TObjectPtr<AActor> GateFrame;
    enum class EStage : uint8 { Calibrate, Establish, Approach, Offer, Lift, Drop, Resonance, Open, Threshold, Cross, Heaven };
    struct FGrip
    {
        FVector Point = FVector::ZeroVector;
        bool bValid = false;
        bool bArmed = false;
        bool bClosed = false;
        bool bReleased = false;
        void Track(FVector Centre,double Gap)
        {
            Point=Centre;
            bValid=true;
            bReleased=Gap>4.5;
            if (bReleased) { bClosed=false; bArmed=true; }
            if (bArmed && Gap<2.9) { bClosed=true; bArmed=false; }
        }
    };
    void Enter(EStage Next);
    void SetArrival(float Form);
    void PoseDoors(float Angle);
    void ReadHands();
    void UpdateHands(float Dt, bool bKeyboard);
    void ShowPassage(float Spread, float Gleam);
    void UpdateSparks();
    void Sound(USoundWave* Cue, float Gain, const FVector& At);
    FVector RingPoint() const;
    FTransform HeadPose() const;
    UPROPERTY() TObjectPtr<AActor> Gate;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Left;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Right;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Ring;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Sparks;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> DoorMist;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Dust;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Veil;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> VeilMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> FrameMat;
    UPROPERTY() TObjectPtr<USoundWave> Music;
    UPROPERTY() TObjectPtr<USoundWave> Visitor;
    UPROPERTY() TObjectPtr<class USunForgeGuide> Guide;
    UPROPERTY() TObjectPtr<class UAudioComponent> ScorePlaying;
    bool bVisitorPlayed = false;
    bool bGuidePlayed = false;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SpillMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SkyMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> RingMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> DoorMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> RightMat;
    UPROPERTY() TObjectPtr<USoundWave> Slide;
    UPROPERTY() TObjectPtr<USoundWave> Strike;
    UPROPERTY() TObjectPtr<USoundWave> Swing;
    UPROPERTY() TObjectPtr<USoundAttenuation> Attenuation;
    TArray<FVector> Positions;
    TArray<FQuat> Rotations;
    TArray<float> Radii;
    FGrip Hands[2];
    FVector Anchor = FVector::ZeroVector;
    FVector NearGate = FVector::ZeroVector;
    FVector FarGate = FVector::ZeroVector;
    FVector GripStart = FVector::ZeroVector;
    EStage Stage = EStage::Calibrate;
    int32 Holding = INDEX_NONE;
    float LostTime = 0.f;
    float ReplayHold = 0.f;
    float Clock = 0.f;
    float Age = 0.f;
    float LiftAngle = 0.f;
    float DropFrom = 0.f;
    float Hover = 0.f;
    float ApproachTime = 0.f;
    float DoorAngle = 0.f;
    float OpenTime = 0.f;
    int32 SolarSeed = 0;
    TArray<float> SolarAngles;
    bool bHeadset = false;
    bool bAuto = false;
    bool bStandalone = false;
    bool bGateRunning = false;
#if WITH_EDITOR
    float ProofTime = 0.f;
    bool bProof = false;
    int32 ReelFrame = INDEX_NONE;
    bool bInspect = false;
    bool bDetails = false;
    bool bSunStudy = false;
    bool bDialogue = false;
    bool bRecordMix = false;
    bool bExitReview = false;
    int32 ReelLift = INDEX_NONE;
#endif
    float SampleTime = 0.f;
    int32 Samples = 0;
};

UCLASS()
class SUNFORGEVR_API ASunForgeGatePreviewPawn : public ASunForgeGatePawn
{
    GENERATED_BODY()
protected:
    virtual void BeginPlay() override;
};
