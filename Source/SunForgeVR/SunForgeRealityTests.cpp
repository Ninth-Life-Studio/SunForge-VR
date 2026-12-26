#include "SunForgeRealityCue.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "SunForgeOpening.h"
#include "SunForgeMeshPreview.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Sound/SoundWave.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSunForgeRealityTitleTest, "SunForge.Reality.WorldTitle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSunForgeRealityTitleTest::RunTest(const FString& Parameters)
{
    const FName Name = MakeUniqueObjectName(GetTransientPackage(), UWorld::StaticClass(), TEXT("RealityTest"));
    UWorld* World = UWorld::CreateWorld(EWorldType::EditorPreview, false, Name, GetTransientPackage());
    if (!TestNotNull(TEXT("Preview world"), World)) return false;
    ON_SCOPE_EXIT { World->DestroyWorld(false); };

    const FVector Start(35., -40., 160.);
    auto* Pawn = World->SpawnActor<ASunForgeOpeningPawn>(Start, FRotator(0., 60., 0.));
    if (!TestNotNull(TEXT("Opening pawn"), Pawn)) return false;
    Pawn->DispatchBeginPlay();
    auto* Cue = Pawn->FindComponentByClass<USunForgeRealityCue>();
    auto* Camera = Pawn->FindComponentByClass<UCameraComponent>();
    if (!TestNotNull(TEXT("Cue"), Cue) || !TestNotNull(TEXT("Camera"), Camera)) return false;
    TestTrue(TEXT("New opening music"), Cue->GateMusic && Cue->GateMusic->GetName() == TEXT("SW_GateMusic"));
    Cue->EnableGate();
    TestFalse(TEXT("Do not enter during the film"), Cue->ReleaseToGate());
    TestNull(TEXT("No scan component in the game"), Pawn->FindComponentByClass<USunForgeMeshPreview>());

    // Turn and move before the overlay exists, then move again while it is visible.
    Camera->SetRelativeLocationAndRotation(FVector(7, 31, 8), FRotator(28, -105, 15));
    Pawn->SetActorLocation(FVector(-75, 10, 210));
    Cue->Prepare();
    ON_SCOPE_EXIT { Cue->Finish(); };
    if (!TestNotNull(TEXT("Location layer"), Cue->Title.Get())) return false;
    const FTransform Expected(Start + FVector(250., 0., 100. * 100. / 480.));
    TestTrue(TEXT("World layer"), Cue->Title->GetStereoLayerType() == SLT_WorldLocked);
    TestTrue(TEXT("Level, fixed along world X from spawn"), Cue->Title->GetComponentTransform().Equals(Expected));
    TestTrue(TEXT("Spatial audio shares the anchor"), Cue->TitleAnchor.Equals(Expected));
    if (!TestTrue(TEXT("Can start reveal"), Cue->BeginReveal())) return false;
    Cue->Advance(.01f);
    Cue->Advance(3.5f);
    Camera->SetRelativeRotation(FRotator(-12, 135, -20));
    Pawn->SetActorLocationAndRotation(FVector(120, -80, 145), FRotator(0, -90, 0));
    Cue->Advance(.5f);
    TestTrue(TEXT("Layer stays put after movement"), Cue->Title->GetComponentTransform().Equals(Expected));
    TestEqual(TEXT("Clear view during title"), Cue->VeilAlpha, 0);
    Cue->Advance(3.65f);
    TestFalse(TEXT("No room inscription"), Cue->Inscription.IsValid());
    TestFalse(TEXT("Title finished"), Cue->Title->IsVisible());
    TestFalse(TEXT("Let the spark tail finish"), Cue->ReleaseToGate());
    TestTrue(TEXT("No level travel after title"), Cue->Advance(.57f));
    TestEqual(TEXT("Passthrough remains clear"), Cue->VeilAlpha, 0);
    TestTrue(TEXT("Gate takes over"), Cue->ReleaseToGate());
    TestFalse(TEXT("Retire the overlay"), Cue->Veil->IsVisible());
    TestFalse(TEXT("One gate per opening"), Cue->ReleaseToGate());
    return true;
}
#endif
