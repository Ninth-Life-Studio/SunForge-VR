#pragma once

#include "CoreMinimal.h"

namespace SunForgeXR
{
    enum class ERequest : uint8 { Off, Warmup, Visible, Projection };
    enum class EStatus : uint8 { Waiting, Ready, Presenting, Unavailable };

    // Only the compositor ever sees camera imagery. No camera frames enter the game.
    SUNFORGEXR_API void Request(ERequest Mode);
    SUNFORGEXR_API EStatus Status();
    SUNFORGEXR_API bool HasNativeQuads();
    SUNFORGEXR_API bool IsMeshPreview();
}

