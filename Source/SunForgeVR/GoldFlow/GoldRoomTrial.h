#pragma once
#include "CoreMinimal.h"

#if PLATFORM_ANDROID
#include "UObject/StrongObjectPtr.h"
#include "SunForgeGoldFlow.h"

// Runs only in the standalone spatial-mesh test app when GoldPreview is selected.
struct FGoldRoomTrial
{
    void Begin(UProceduralMeshComponent* Display);
    bool Playing(UProceduralMeshComponent* Display, float Delta);
    bool HasInk() const { return !Held.IsEmpty(); }
    void End();

private:
    TWeakObjectPtr<ASunForgeGoldFlow> Flow;
    TStrongObjectPtr<USunForgeGoldPattern> Plumes;
    TArray<TWeakObjectPtr<ASunForgeGoldFlow>> Held;
    FVector PreviousAim = FVector::ZeroVector;
    float Wait = 3.5f;
    float Still = 0.f;
    float SampleTime = 0.f;
    bool bCheckHold = false;
};
#endif
