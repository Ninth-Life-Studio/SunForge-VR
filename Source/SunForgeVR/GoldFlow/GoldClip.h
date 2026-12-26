#pragma once

#include "CoreMinimal.h"
#include "GoldSurface.h"
#include "ProceduralMeshComponent.h"

namespace GoldFlow
{
    struct FInkVertex
    {
        FVector2D Point; // Centimetres in the unfolded surface chart.
        FVector2D UV0;
        FVector2D UV1;
        FVector2D UV2;
    };

    // Clips the indexed ribbon to the measured faces. Out is cleared on failure,
    // including when the chart and ribbon have no positive-area intersection.
    bool Clip(const TArray<FSurfaceFace>& Surface, const TArray<FInkVertex>& Ink,
        const TArray<int32>& InkIndices, FProcMeshSection& Out);
}
