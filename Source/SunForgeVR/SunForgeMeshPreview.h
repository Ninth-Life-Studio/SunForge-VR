#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "SunForgeMeshPreview.generated.h"

/** Diagnostic view of the device mesh. No plane fitting or authored room surfaces. */
UCLASS()
class USunForgeMeshPreview final : public UProceduralMeshComponent
{
    GENERATED_BODY()

public:
    USunForgeMeshPreview(const FObjectInitializer& Initializer);
    static bool Enabled();
    void BeginPreview(bool bHasAccess);
    void AdvancePreview(float DeltaSeconds);
    void EndPreview();

private:
#if PLATFORM_ANDROID
    TSharedPtr<struct FGoldRoomTrial> GoldTrial;
#endif
#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
    TSharedPtr<struct FGoldFixture> GoldFixture;
#endif
    void RefreshGeometry();
    uint64 Revision = 0;
    float SinceUpdate = 0.f;
    bool bStarted = false;
    bool bGranted = false;
    bool bRequested = false;
};

