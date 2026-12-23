#include "SunForgeHandDisplay.h"

#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "HeadMountedDisplayTypes.h"
#include "IHandTracker.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    constexpr int32 Joint(EHandKeypoint Key) { return static_cast<int32>(Key); }
    constexpr int32 ThumbTipJoint = Joint(EHandKeypoint::ThumbTip);
    constexpr int32 IndexTipJoint = Joint(EHandKeypoint::IndexTip);
    constexpr float PinchStartMeters = 0.025f;
    constexpr float PinchEndMeters = 0.035f;
}

USunForgeHandDisplay::USunForgeHandDisplay()
{
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Shape(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    SetStaticMesh(Cube.Object);
    SetMaterial(0, Shape.Object);
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetGenerateOverlapEvents(false);
    SetCanEverAffectNavigation(false);
    SetCastShadow(false);
    SetVisibility(false);
}

bool USunForgeHandDisplay::BuildSkeleton(float UnitsPerMeter)
{
    if (Positions.Num() != EHandKeypointCount || UnitsPerMeter <= 0.f)
    {
        return false;
    }

    // The engine cube is 100 units wide. OpenXR already returns world-space positions.
    const double MeshScale = UnitsPerMeter / 100.0;
    Instances.Reset(2 * EHandKeypointCount - 1);
    for (int32 I = 0; I < Positions.Num(); ++I)
    {
        const FVector& Point = Positions[I];
        if (Point.ContainsNaN())
        {
            return false;
        }
        const bool bPinchTip = I == ThumbTipJoint || I == IndexTipJoint;
        const double JointSize = bPinchTip ? 0.013 : 0.009;
        Instances.Emplace(FQuat::Identity, Point, FVector(JointSize * MeshScale));
        if (I == Joint(EHandKeypoint::Palm))
        {
            continue;
        }

        // Each digit occupies a consecutive run of joints starting at its metacarpal.
        int32 Parent = I - 1;
        switch (static_cast<EHandKeypoint>(I))
        {
        case EHandKeypoint::ThumbMetacarpal:
        case EHandKeypoint::IndexMetacarpal:
        case EHandKeypoint::MiddleMetacarpal:
        case EHandKeypoint::RingMetacarpal:
        case EHandKeypoint::LittleMetacarpal:
            Parent = Joint(EHandKeypoint::Wrist);
            break;
        default:
            break;
        }
        const FVector Delta = Point - Positions[Parent];
        const double Length = Delta.Size();
        if (Length > 0.18 * UnitsPerMeter || (bPinchTip && Length < 0.0005 * UnitsPerMeter))
        {
            return false;
        }
        // Some providers co-locate palm joints. Keep their instance slot without a zero scale.
        if (Length < 0.0005 * UnitsPerMeter)
        {
            Instances.Emplace(FQuat::Identity, Point, FVector(0.001 * MeshScale));
            continue;
        }
        const double Width = 0.0055 * MeshScale;
        Instances.Emplace(FRotationMatrix::MakeFromX(Delta).ToQuat(), Point - Delta * 0.5,
                          FVector(Length / 100.0, Width, Width));
    }
    return true;
}

void USunForgeHandDisplay::UpdateHand(const IHandTracker* Tracker, EControllerHand Side,
                                     UTextRenderComponent& Status, float UnitsPerMeter)
{
    // GetAllKeypointStates can succeed with the last known pose after tracking is lost.
    bool bTracked = false;
    if (!Tracker || !Tracker->GetAllKeypointStates(Side, Positions, Rotations, Radii, bTracked)
        || !bTracked || !BuildSkeleton(UnitsPerMeter))
    {
        bPinchArmed = false;
        SetHandState(Tracker ? EState::Searching : EState::Unavailable, Side, Status);
        return;
    }

    const double Distance = FVector::Distance(Positions[ThumbTipJoint], Positions[IndexTipJoint]) / UnitsPerMeter;
    const bool bPinching = State == EState::Pinching ? Distance < PinchEndMeters : Distance <= PinchStartMeters;
    if (Distance >= PinchEndMeters)
    {
        bPinchArmed = true;
    }
    else if (bPinching && bPinchArmed)
    {
        ++PinchCount;
        bPinchArmed = false;
    }

    if (GetInstanceCount() == 0)
    {
        AddInstances(Instances, false, true, false);
    }
    else
    {
        BatchUpdateInstancesTransforms(0, Instances, true, true, true);
    }
    SetHandState(bPinching ? EState::Pinching : EState::Tracking, Side, Status);
}

void USunForgeHandDisplay::SetHandState(EState Next, EControllerHand Side, UTextRenderComponent& Status)
{
    if (State == Next)
    {
        return;
    }
    State = Next;
    const bool bLeft = Side == EControllerHand::Left;
    const FColor HandColor = bLeft ? FColor(48, 212, 255) : FColor(255, 144, 44);
    const FColor Color = State == EState::Pinching ? FColor(85, 255, 126) : HandColor;
    const bool bShowHand = State == EState::Tracking || State == EState::Pinching;
    SetVisibility(bShowHand);
    if (bShowHand)
    {
        SetColorParameterValueOnMaterials(TEXT("Color"), FLinearColor::FromSRGBColor(Color));
    }

    const TCHAR* Label = TEXT("NO XR HANDS");
    switch (State)
    {
    case EState::Searching: Label = TEXT("WAITING"); break;
    case EState::Tracking: Label = TEXT("TRACKED"); break;
    case EState::Pinching: Label = TEXT("PINCH"); break;
    default: break;
    }
    Status.SetTextRenderColor(Color);
    Status.SetText(FText::FromString(FString::Printf(TEXT("%s   /   %s   /   %02d"),
        bLeft ? TEXT("LEFT") : TEXT("RIGHT"), Label, PinchCount)));
}
