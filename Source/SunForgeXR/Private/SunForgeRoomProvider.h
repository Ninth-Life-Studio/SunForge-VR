#pragma once

#include "OpenXRCore.h"

namespace SunForgeXR
{
    void RoomInitialize(XrInstance Instance);
    void RoomEvent(const XrEventDataBaseHeader* Event);
    void RoomUpdate(XrSession Session, XrTime DisplayTime, XrSpace TrackingSpace);
    void RoomShutdown();
}
