#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "SunForgeHandDisplay.generated.h"

class IHandTracker;
class UTextRenderComponent;
enum class EControllerHand : uint8;

// The diagnostic scene uses one instanced mesh per hand, including the joints.
UCLASS()
class USunForgeHandDisplay : public UInstancedStaticMeshComponent
{
    GENERATED_BODY()

public:
    USunForgeHandDisplay();
    void UpdateHand(const IHandTracker* Tracker, EControllerHand Side, UTextRenderComponent& Status, float UnitsPerMeter);

private:
    enum class EState : uint8 { Initial, Unavailable, Searching, Tracking, Pinching };
    EState State = EState::Initial;
    int32 PinchCount = 0;
    bool bPinchArmed = false;

    TArray<FVector> Positions;
    TArray<FQuat> Rotations;
    TArray<float> Radii;
    TArray<FTransform> Instances;

    bool BuildSkeleton(float UnitsPerMeter);
    void SetHandState(EState Next, EControllerHand Side, UTextRenderComponent& Status);
};
