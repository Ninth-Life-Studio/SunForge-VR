#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SunForgeGateBake.generated.h"

/** Editor utilities used by Tools/Reality/BakeGatePreview.py. */
UCLASS()
class SUNFORGEVR_API USunForgeGateBake : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
#if WITH_EDITOR
    /** Create missing source meshes only. Never replace an artist's saved asset. */
    UFUNCTION(BlueprintCallable, Category="SunForge|Editor")
    static bool BakeMeshes();

    /** Set up the initial perspective viewport in the authored level. */
    UFUNCTION(BlueprintCallable, Category="SunForge|Editor")
    static bool SetOpeningView(UWorld* World);
#endif
};
