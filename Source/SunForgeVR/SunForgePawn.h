#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SunForgePawn.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class USunForgeHandDisplay;
class UTextRenderComponent;

UCLASS()
class SUNFORGEVR_API ASunForgePawn : public APawn
{
    GENERATED_BODY()

public:
    ASunForgePawn();
    virtual void Tick(float DeltaSeconds) override;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "VR")
    TObjectPtr<UCameraComponent> Camera;

private:
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Panel;

    UPROPERTY()
    TObjectPtr<USunForgeHandDisplay> LeftHand;

    UPROPERTY()
    TObjectPtr<USunForgeHandDisplay> RightHand;

    UPROPERTY()
    TObjectPtr<UTextRenderComponent> LeftStatus;

    UPROPERTY()
    TObjectPtr<UTextRenderComponent> RightStatus;
};
