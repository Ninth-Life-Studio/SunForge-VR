#pragma once

#include "CoreMinimal.h"

#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
// Optional desktop-only folding-surface demonstration. Never reads an XR device.
struct FGoldFixture
{
    void Begin(class UProceduralMeshComponent* Display);
    void Step(float Seconds);
    TWeakObjectPtr<class ASunForgeGoldFlow> Flow;
    TWeakObjectPtr<class UCameraComponent> Eye;
    float Elapsed = 0;
    int32 Frame = 0;
    bool bCapture = false;
    bool bPlumes = false;
};
#endif
