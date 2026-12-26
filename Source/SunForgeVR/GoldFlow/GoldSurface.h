#pragma once

#include "CoreMinimal.h"

namespace GoldFlow
{
    // Actor-local positions and surface coordinates in cm. +UV.Y is up.
    struct FSurfaceFace
    {
        FVector P[3];
        FVector2D UV[3];
    };

    // Return whole connected triangles reached within Radius of the closest
    // surface point. The caller clips its artwork in the resulting UV chart.
    bool Unfold(const TArray<FVector>& Vertices, const TArray<int32>& Indices,
        const FVector& Origin, const FVector& Right, const FVector& Up,
        double Radius, TArray<FSurfaceFace>& Out);
}
