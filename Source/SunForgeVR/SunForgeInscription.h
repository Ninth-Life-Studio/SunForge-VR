#pragma once

#include "CoreMinimal.h"

class AActor;
class UStereoLayerComponent;
struct FSunForgeInkState;

/** One short-lived visit. Only the game thread owns the world-locked layers. */
class FSunForgeInscription
{
public:
    void Begin(AActor* Owner);
    void Advance(AActor* Owner, float Seconds);
    void End();

private:
    TSharedPtr<FSunForgeInkState, ESPMode::ThreadSafe> State;
    TArray<TWeakObjectPtr<UStereoLayerComponent>> Layers;
    TWeakObjectPtr<UStereoLayerComponent> Eclipse;
    FTransform EclipsePose;
    double EclipseDistance = 0.;
};
