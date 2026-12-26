#pragma once

#include "SunForgeRoom.h"

namespace SunForgeXR
{
    // Worker-safe. Mesh vertices and Eye are in UE tracking metres. Aim is a unit vector.
    SUNFORGEXR_API TArray<FRoomPlane> MeshSurfaces(const TArray<FRoomTriangle>& Mesh,
        const FVector& Eye, const FVector& Aim);
}
