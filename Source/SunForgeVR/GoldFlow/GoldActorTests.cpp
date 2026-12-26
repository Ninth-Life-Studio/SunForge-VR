#include "SunForgeGoldFlow.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "ProceduralMeshComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSunForgeGoldActorTest, "SunForge.GoldFlow.Actor",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSunForgeGoldActorTest::RunTest(const FString& Parameters)
{
    UClass* FlowClass = LoadClass<ASunForgeGoldFlow>(nullptr,
        TEXT("/Game/SunForgeVR/Shared/VFX/GoldFlow/BP_GoldFlow.BP_GoldFlow_C"));
    auto* Plumes = LoadObject<USunForgeGoldPattern>(nullptr,
        TEXT("/Game/SunForgeVR/Shared/VFX/GoldFlow/DA_SolarPlumes.DA_SolarPlumes"));
    if (!TestNotNull(TEXT("Gold flow Blueprint"), FlowClass) || !TestNotNull(TEXT("Solar plumes"), Plumes))
        return false;

    // The preview world has no editor world context and never enters play.
    const FName Name = MakeUniqueObjectName(GetTransientPackage(), UWorld::StaticClass(), TEXT("GoldFlowTest"));
    UWorld* World = UWorld::CreateWorld(EWorldType::EditorPreview, false, Name, GetTransientPackage());
    if (!TestNotNull(TEXT("Transient world"), World)) return false;
    ON_SCOPE_EXIT { World->DestroyWorld(false); };

    FActorSpawnParameters Spawn;
    Spawn.ObjectFlags = RF_Transient;
    auto* A = World->SpawnActor<ASunForgeGoldFlow>(FlowClass, FVector(100,30,-15), FRotator::ZeroRotator, Spawn);
    auto* B = World->SpawnActor<ASunForgeGoldFlow>(FlowClass, Spawn);
    if (!TestTrue(TEXT("Two independent actors"), A && B && A != B && A->Strands && B->Strands)) return false;
    if (!TestTrue(TEXT("Cloud scroll default"), A->Pattern && A->Pattern->GetFName() == TEXT("DA_CloudScroll"))
        || !TestTrue(TEXT("Flow material default"), A->FlowMaterial && A->FlowMaterial->GetFName() == TEXT("M_GoldFlow")))
        return false;
    B->Pattern = Plumes;
    B->bHoldAfterGrowth = true;
    if (!TestTrue(TEXT("Standalone second motif"), B->Rebuild() && B->Strands->GetNumSections() == 1))
        return false;

    // A translated procedural wall should land at local X=9, not at the free preview plane.
    auto* Wall = NewObject<UProceduralMeshComponent>(A, NAME_None, RF_Transient);
    Wall->SetWorldLocation(A->GetActorLocation() + FVector(9,0,0));
    FProcMeshSection Quad;
    Quad.bEnableCollision = false;
    for (const FVector& P : {FVector(0,-250,-250), FVector(0,250,-250), FVector(0,250,250), FVector(0,-250,250)})
    {
        Quad.ProcVertexBuffer.AddDefaulted_GetRef().Position = P;
        Quad.SectionLocalBox += P;
    }
    Quad.ProcIndexBuffer = {0,1,2,0,2,3};
    Wall->SetProcMeshSection(0, Quad);
    A->SurfaceOffset = 0.f;
    if (!TestTrue(TEXT("Conform to procedural wall"), A->ConformToComponent(Wall))) return false;
    const auto* Mesh = A->Strands->GetProcMeshSection(0);
    if (!TestTrue(TEXT("Fitted triangles"), Mesh && !Mesh->ProcIndexBuffer.IsEmpty() &&
        !Mesh->ProcVertexBuffer.IsEmpty())) return false;
    TestFalse(TEXT("All vertices lie on the translated wall"), Mesh->ProcVertexBuffer.ContainsByPredicate(
        [](const FProcMeshVertex& V) { return !FMath::IsNearlyEqual(V.Position.X, 9., .001); }));
    const auto* VertexData = Mesh->ProcVertexBuffer.GetData();
    const auto* IndexData = Mesh->ProcIndexBuffer.GetData();

    auto* First = Cast<UMaterialInstanceDynamic>(A->Strands->GetMaterial(0));
    auto* Second = Cast<UMaterialInstanceDynamic>(B->Strands->GetMaterial(0));
    if (!TestTrue(TEXT("Independent material instances"), First && Second && First != Second)) return false;
    B->Seek(1.5f);
    B->SetStyle(FLinearColor::Blue, .75f);
    A->SetStyle(FLinearColor::Red, 1.25f);
    A->Speed = 2.f;
    A->bLoop = false;
    A->PlayFromStart();
    A->Tick(.25f);
    TestEqual(TEXT("Scaled clock"), First->K2_GetScalarParameterValue(TEXT("FlowSeconds")), .5f);
    TestEqual(TEXT("Second clock unaffected"), Second->K2_GetScalarParameterValue(TEXT("FlowSeconds")), 1.5f);
    TestEqual(TEXT("Independent tint"), Second->K2_GetVectorParameterValue(TEXT("GoldTint")), FLinearColor::Blue);
    TestEqual(TEXT("Independent width"), First->K2_GetScalarParameterValue(TEXT("Thickness")), 1.25f);

    A->Tick(A->Pattern->Duration);
    TestFalse(TEXT("Non-looping effect hides at end"), A->Strands->IsVisible());
    A->PlayFromStart();
    TestTrue(TEXT("Replay unhides the effect"), A->Strands->IsVisible());
    TestEqual(TEXT("Replay resets time"), First->K2_GetScalarParameterValue(TEXT("FlowSeconds")), 0.f);
    Mesh = A->Strands->GetProcMeshSection(0);
    TestTrue(TEXT("Playback keeps geometry and material"), Mesh && Mesh->ProcVertexBuffer.GetData() == VertexData
        && Mesh->ProcIndexBuffer.GetData() == IndexData && A->Strands->GetMaterial(0) == First);

    // Hold must keep every strand past growth and before retreat, even after the tail clock wraps.
    const auto* Held = B->Strands->GetProcMeshSection(0);
    if (!TestTrue(TEXT("Held motif has geometry"), Held && !Held->ProcVertexBuffer.IsEmpty())) return false;
    const auto* HeldVertices = Held->ProcVertexBuffer.GetData();
    const auto* HeldIndices = Held->ProcIndexBuffer.GetData();
    double LastGrowth = 0., FirstRetreat = TNumericLimits<double>::Max();
    for (const FProcMeshVertex& V : Held->ProcVertexBuffer)
    {
        LastGrowth = FMath::Max(LastGrowth, V.UV1.X);
        FirstRetreat = FMath::Min(FirstRetreat, V.UV1.Y);
    }
    B->PlayFromStart();
    for (int32 I = 0; I < 8; ++I)
    {
        B->Tick(Plumes->Duration + .37f);
        const float Clock = Second->K2_GetScalarParameterValue(TEXT("FlowSeconds"));
        TestTrue(TEXT("Held motif stays visible without restarting or retreating"),
            B->Strands->IsVisible() && Clock >= LastGrowth && Clock < FirstRetreat);
    }
    B->Seek(Plumes->Duration, false);
    TestTrue(TEXT("Pause at end preserves the motif"), !B->IsActorTickEnabled() && B->Strands->IsVisible());
    B->PlayFromStart();
    TestEqual(TEXT("Explicit replay resets held clock"), Second->K2_GetScalarParameterValue(TEXT("FlowSeconds")), 0.f);
    B->Tick(.25f);
    TestEqual(TEXT("Held clock advances after replay"), Second->K2_GetScalarParameterValue(TEXT("FlowSeconds")), .25f);
    Held = B->Strands->GetProcMeshSection(0);
    TestTrue(TEXT("Hold and replay reuse mesh and material"), Held && Held->ProcVertexBuffer.GetData() == HeldVertices
        && Held->ProcIndexBuffer.GetData() == HeldIndices && B->Strands->GetMaterial(0) == Second);

    TestFalse(TEXT("Invalid input fails"), A->ConformToComponent(nullptr));
    TestTrue(TEXT("Failed fit clears the effect"), !A->Strands->IsVisible() && A->Strands->GetNumSections() == 0
        && !A->IsActorTickEnabled() && A->Strands->GetMaterial(0) == nullptr);
    TestTrue(TEXT("Other actor remains active"), B->Strands->IsVisible() && B->Strands->GetMaterial(0) == Second);
    return !HasAnyErrors();
}

#endif
