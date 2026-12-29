#include "SunForgeGateBake.h"

#if WITH_EDITOR
#include "SunForgeGateSteps.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/StaticMeshComponent.h"
#include "Editor/UnrealEdTypes.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Level.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Misc/PackageName.h"
#include "PhysicsEngine/BodySetup.h"
#include "ProceduralMeshComponent.h"
#include "ProceduralMeshConversion.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace GatePassage
{
    void MakeSky(UProceduralMeshComponent* Mesh);
    void MakeMist(UProceduralMeshComponent* Mesh);
}

namespace
{
    bool BakePart(const TCHAR* Name, const TCHAR* MaterialName,
                  TFunctionRef<void(UProceduralMeshComponent*)> Generate)
    {
        const FString Root = TEXT("/Game/SunForgeVR/Scenes/Reality/Art/");
        const FString AssetPath = Root + TEXT("Meshes/") + Name;
        if (FPackageName::DoesPackageExist(AssetPath))
        {
            return LoadObject<UStaticMesh>(nullptr, *(AssetPath + TEXT(".") + Name)) != nullptr;
        }
        const FString MaterialPath = Root + TEXT("Materials/") + MaterialName + TEXT(".") + MaterialName;
        UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *MaterialPath);
        if (!Material) return false;

        UProceduralMeshComponent* Source = NewObject<UProceduralMeshComponent>();
        Source->SetMaterial(0, Material);
        Generate(Source);
        FProcMeshSection* Section = Source->GetProcMeshSection(0);
        if (!Section || Section->ProcIndexBuffer.IsEmpty()) return false;

        // The unlit shaders use the geometric normal. Provide an orthogonal
        // tangent for vertical faces and constant-UV cloud entry surfaces.
        for (FProcMeshVertex& V : Section->ProcVertexBuffer)
        {
            if (!V.Normal.Normalize()) V.Normal = FVector::UpVector;
            FVector Other;
            V.Normal.FindBestAxisVectors(V.Tangent.TangentX, Other);
        }
        FMeshDescription Description = BuildMeshDescription(Source);
        FStaticMeshAttributes(Description).GetVertexInstanceUVs().SetNumChannels(3);

        UPackage* Package = CreatePackage(*AssetPath);
        UStaticMesh* Asset = NewObject<UStaticMesh>(Package, FName(Name), RF_Public | RF_Standalone | RF_Transactional);
        Asset->InitResources();
        Asset->SetLightingGuid();
        Asset->GetNaniteSettings().bEnabled = false;
        Asset->GetStaticMaterials().Add(FStaticMaterial(Material, Material->GetFName(), Material->GetFName()));
        FMeshBuildSettings& Settings = Asset->AddSourceModel().BuildSettings;
        Settings.bRecomputeNormals = false;
        Settings.bRecomputeTangents = false;
        Settings.bGenerateLightmapUVs = false; // UV1 is finish/AO, UV2 is the sun blocker or sky blend.
        Settings.bRemoveDegenerates = true;
        Settings.bUseFullPrecisionUVs = true;
        Asset->CreateMeshDescription(0, MoveTemp(Description));
        Asset->CommitMeshDescription(0);
        FMeshSectionInfo Info(0);
        Info.bEnableCollision = false;
        Info.bCastShadow = false;
        Asset->GetSectionInfoMap().Set(0, 0, Info);
        Asset->GetOriginalSectionInfoMap().Set(0, 0, Info);
        Asset->CreateBodySetup();
        Asset->GetBodySetup()->DefaultInstance.SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
        Asset->SetImportVersion(EImportStaticMeshVersion::LastVersion);
        Asset->Build(true);
        FStaticMeshCompilingManager::Get().FinishCompilation({Asset});
        FAssetRegistryModule::AssetCreated(Asset);

        FSavePackageArgs Args;
        Args.TopLevelFlags = RF_Public | RF_Standalone;
        Args.SaveFlags = SAVE_NoError;
        const FString Filename = FPackageName::LongPackageNameToFilename(AssetPath, FPackageName::GetAssetPackageExtension());
        UE_LOG(LogTemp, Display, TEXT("Baking %s (%d triangles)"), Name, Section->ProcIndexBuffer.Num()/3);
        return UPackage::SavePackage(Package, Asset, *Filename, Args);
    }
}

bool USunForgeGateBake::BakeMeshes()
{
    using namespace SunForgeGate;
    auto Stone = [](const TCHAR* Name, EStonePart Part)
    {
        return BakePart(Name, TEXT("M_GateStone"), [Part](UProceduralMeshComponent* Mesh) { BuildStone(Mesh, Part); });
    };
    return BakePart(TEXT("SM_GateFrame"), TEXT("M_GateFrame"), BuildFrame)
        && Stone(TEXT("SM_GateSteps"), EStonePart::Steps)
        && Stone(TEXT("SM_GateLanding"), EStonePart::Landing)
        && Stone(TEXT("SM_GateTerrace"), EStonePart::Terrace)
        && Stone(TEXT("SM_GatePlinth"), EStonePart::Plinth)
        && BakePart(TEXT("SM_GateSky"), TEXT("M_GateDawn"), GatePassage::MakeSky)
        && BakePart(TEXT("SM_GateCloud"), TEXT("M_GateCloud"), GatePassage::MakeMist);
}

bool USunForgeGateBake::SetOpeningView(UWorld* World)
{
    if (!World || !World->PersistentLevel || World->IsGameWorld()) return false;
    if (!World->EditorViews.IsValidIndex(LVT_Perspective))
        World->EditorViews.SetNum(LVT_Perspective + 1);
    FLevelViewportInfo& View = World->EditorViews[LVT_Perspective];
    View.CamPosition = FVector(-125., 0., 153.);
    View.CamRotation = FRotator(3., 0., 0.);
    View.CamUpdated = true;
    // Prevent the atmospheric volumes from intercepting viewport clicks.
    for (AActor* Actor : World->PersistentLevel->Actors)
    {
        if (Actor && (Actor->ActorHasTag(TEXT("GateSky")) || Actor->ActorHasTag(TEXT("GateCloud"))))
        {
            if (UStaticMeshComponent* Surface = Actor->FindComponentByClass<UStaticMeshComponent>())
                Surface->bSelectable = false;
        }
    }
    World->MarkPackageDirty();
    return true;
}
#endif
