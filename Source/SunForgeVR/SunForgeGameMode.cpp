#include "SunForgeGameMode.h"

#include "SunForgePawn.h"

ASunForgeGameMode::ASunForgeGameMode()
{
    DefaultPawnClass = ASunForgePawn::StaticClass();
}
