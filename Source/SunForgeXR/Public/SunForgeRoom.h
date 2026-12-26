#pragma once

#include "CoreMinimal.h"

namespace SunForgeXR
{
    enum class ERoomKind : uint8 { Wall, Ceiling, Table, Other };

    // Metres in UE tracking space. The surface is the local Y,Z plane about Pose.
    // Size is the full width and height. An empty boundary denotes a rectangle.
    struct FRoomPlane
    {
        FTransform Pose = FTransform::Identity;
        FVector2D Size = FVector2D::ZeroVector;
        TArray<FVector2D> Boundary;
        ERoomKind Kind = ERoomKind::Other;
        // Optional raster coverage of actually observed mesh cells, top row first.
        TArray<uint8> Coverage;
        FIntPoint MaskSize = FIntPoint::ZeroValue;
    };

    // One triangle in UE tracking space, in metres.
    struct FRoomTriangle
    {
        FVector3f A, B, C;
    };

    // Call only after the system grants SPATIAL_DATA. Disable on permission loss.
    SUNFORGEXR_API void RequestRoom(bool bEnabled);
    // Exclusive live PICO mesh, fine LOD, without scene or plane providers.
    // RequestRoom(false) also stops this request and releases its data.
    SUNFORGEXR_API void RequestMeshPreview(bool bEnabled);
    SUNFORGEXR_API bool SupportsRoom();
    SUNFORGEXR_API TArray<FRoomPlane> RoomPlanes();
    // Increments on geometry changes, removals and clearing a non-empty mesh.
    SUNFORGEXR_API uint64 MeshRevision();
    SUNFORGEXR_API TArray<FRoomTriangle> RoomTriangles();
}
