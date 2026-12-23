#include "SunForgePawn.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Features/IModularFeatures.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "IHandTracker.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInterface.h"
#include "SunForgeHandDisplay.h"
#include "UObject/ConstructorHelpers.h"

ASunForgePawn::ASunForgePawn()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("TrackingOrigin")));
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(GetRootComponent());
    Camera->bLockToHmd = true;
    Camera->bUsePawnControlRotation = false;

    LeftHand = CreateDefaultSubobject<USunForgeHandDisplay>(TEXT("LeftHand"));
    LeftHand->SetupAttachment(GetRootComponent());
    RightHand = CreateDefaultSubobject<USunForgeHandDisplay>(TEXT("RightHand"));
    RightHand->SetupAttachment(GetRootComponent());

    // Leave the panel fixed in the scene while the player moves their head.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Shape(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> UnlitText(TEXT("/Engine/EngineMaterials/UnlitText.UnlitText"));
    Panel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HandTestPanel"));
    Panel->SetupAttachment(GetRootComponent());
    Panel->SetRelativeLocation(FVector(145, 0, 12));
    Panel->SetRelativeScale3D(FVector(0.012, 1.40, 0.54));
    Panel->SetStaticMesh(Cube.Object);
    Panel->SetMaterial(0, Shape.Object);
    Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Panel->SetGenerateOverlapEvents(false);
    Panel->SetCanEverAffectNavigation(false);
    Panel->SetCastShadow(false);

    auto AddLabel = [this](FName Name, const TCHAR* Text, double Y, double Z, float Size, FColor Color)
    {
        UTextRenderComponent* Label = CreateDefaultSubobject<UTextRenderComponent>(Name);
        Label->SetupAttachment(GetRootComponent());
        Label->SetRelativeLocation(FVector(143.5, Y, Z));
        Label->SetRelativeRotation(FRotator(0, 180, 0));
        Label->SetHorizontalAlignment(EHTA_Center);
        Label->SetVerticalAlignment(EVRTA_TextCenter);
        Label->SetTextMaterial(UnlitText.Object);
        Label->SetWorldSize(Size);
        Label->SetTextRenderColor(Color);
        Label->SetText(FText::FromString(Text));
        Label->SetCastShadow(false);
        return Label;
    };
    AddLabel(TEXT("Title"), TEXT("SUNFORGE    /    HAND TEST"), 0, 29, 6.8f, FColor::White);
    LeftStatus = AddLabel(TEXT("LeftStatus"), TEXT("LEFT"), -33, 14, 5.3f, FColor::White);
    RightStatus = AddLabel(TEXT("RightStatus"), TEXT("RIGHT"), 33, 14, 5.3f, FColor::White);
    const FColor HintColor(200, 220, 240);
    AddLabel(TEXT("ShowHands"), TEXT("Set down your controllers and raise both hands."), 0, 1, 4.6f, HintColor);
    AddLabel(TEXT("Pinch"), TEXT("Touch thumb to index finger, then release."), 0, -7, 4.6f, HintColor);
}

void ASunForgePawn::BeginPlay()
{
    Super::BeginPlay();

    // The start marks eye level, so seated and standing players share the same starting view.
    if (UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled())
    {
        UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::Local);
    }
    Panel->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.009, 0.016, 0.030));
}

void ASunForgePawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    IModularFeatures& Features = IModularFeatures::Get();
    const FName Name = IHandTracker::GetModularFeatureName();
    const IHandTracker* Tracker = Features.IsModularFeatureAvailable(Name)
        ? &Features.GetModularFeature<IHandTracker>(Name) : nullptr;
    if (Tracker && !Tracker->IsHandTrackingStateValid())
    {
        Tracker = nullptr;
    }
    const float Scale = UHeadMountedDisplayFunctionLibrary::GetWorldToMetersScale(this);
    LeftHand->UpdateHand(Tracker, EControllerHand::Left, *LeftStatus, Scale);
    RightHand->UpdateHand(Tracker, EControllerHand::Right, *RightStatus, Scale);
}
