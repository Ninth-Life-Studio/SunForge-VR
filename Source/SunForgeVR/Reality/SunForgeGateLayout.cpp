#include "SunForgeGatePreview.h"

#include "Components/LocalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "Materials/MaterialInstanceDynamic.h"

bool ASunForgeGatePawn::BindGateScene()
{
    UWorld* World=GetWorld();
    ULevel* Layout=World->PersistentLevel;
    if (!bStandalone)
    {
        // Preload before playback. Streaming keeps the opening pawn, media
        // clock, XR tracking origin and passthrough session alive.
        bool bLoaded=false;
        GateLevel=ULevelStreamingDynamic::LoadLevelInstance(this,
            TEXT("/Game/SunForgeVR/Scenes/Reality/Maps/L_GatePreview_WarmDawn"),
            FVector::ZeroVector,FRotator::ZeroRotator,bLoaded);
        if (!bLoaded || !GateLevel) return false;
        World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
        Layout=GateLevel->GetLoadedLevel();
        if (!Layout || !GateLevel->IsLevelVisible()) return false;
    }

    APlayerStart* Eye=nullptr;
    int32 Columns=0;
    TMap<UMaterialInterface*,UMaterialInstanceDynamic*> Instances;
    for (AActor* Actor : Layout->Actors)
    {
        if (!IsValid(Actor) || Actor->IsA<APawn>()) continue;
        if (auto* Start=Cast<APlayerStart>(Actor))
        {
            Eye=Start;
            continue;
        }
        if (Actor->ActorHasTag(TEXT("SunForgeGate")))
        {
            Gate=Actor;
            Gate->SetActorHiddenInGame(true);
            continue;
        }
        TInlineComponentArray<UStaticMeshComponent*> Meshes(Actor);
        if (Actor->ActorHasTag(TEXT("GateFrame")))
        {
            GateFrame=Actor;
            Actor->SetActorHiddenInGame(true);
            if (Meshes.Num()) FrameMat=Meshes[0]->CreateDynamicMaterialInstance(0);
            continue;
        }
        if (!Meshes.Num() && !Actor->FindComponentByClass<ULocalLightComponent>()) continue;
        if (Actor->IsHidden()) continue;
        Actor->SetActorHiddenInGame(true);
        bool bMasked=!Meshes.IsEmpty();
        for (auto* Mesh : Meshes)
        {
            if (!Mesh->GetStaticMesh()) continue;
            // Share one dynamic instance for each distinct artist material.
            // Keep every slot's textures, tint and other authored parameters.
            for (int32 Slot=0; Slot<Mesh->GetNumMaterials(); ++Slot)
            {
                UMaterialInterface* Source=Mesh->GetMaterial(Slot);
                FLinearColor Value;
                if (!Source || !Source->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Passage")),Value))
                {
                    bMasked=false;
                    continue;
                }
                auto*& MID=Instances.FindOrAdd(Source);
                if (!MID)
                {
                    MID=UMaterialInstanceDynamic::Create(Source,this);
                    PassageMaterials.Add(MID);
                }
                Mesh->SetMaterial(Slot,MID);
                if (Actor->ActorHasTag(TEXT("GateSky"))) SkyMat=MID;
            }
        }
        if (Actor->ActorHasTag(TEXT("GateColumn")))
        {
            ++Columns;
            if (!bMasked) SolidColumns.Add(Actor);
            // Preserve the artist's original peak reflection on opaque gilding.
            for (auto* Mesh : Meshes)
            {
                for (int32 Slot=0; Slot<Mesh->GetNumMaterials(); ++Slot)
                {
                    auto* Source=Mesh->GetMaterial(Slot);
                    float Gold=0.f;
                    if (!Source || bMasked || !Source->GetScalarParameterValue(FMaterialParameterInfo(TEXT("GoldFill")),Gold))
                        continue;
                    auto*& MID=Instances.FindOrAdd(Source);
                    if (!MID)
                    {
                        MID=UMaterialInstanceDynamic::Create(Source,this);
                        ColumnHighlights.Add(MID,Gold);
                    }
                    Mesh->SetMaterial(Slot,MID);
                }
            }
        }
        Scenery.Add({Actor,bMasked});
        AActor* Root=Actor->GetRootComponent()->GetAttachmentRootActor();
        if (Root && Root->GetLevel()==Layout && !Root->ActorHasTag(TEXT("SunForgeGate")) &&
            !Root->ActorHasTag(TEXT("GateFrame")))
        {
            SceneryRoots.FindOrAdd(Root,Root->GetActorLocation());
            if (Root->GetRootComponent()->Mobility!=EComponentMobility::Movable)
                Root->GetRootComponent()->SetMobility(EComponentMobility::Movable);
        }
    }
    if (!Gate || !Eye || !GateFrame || !FrameMat || !SkyMat) return false;
    AuthoredEye=Eye->GetActorLocation();
    AuthoredGate=Gate->GetActorLocation();
    FrameOffset=GateFrame->GetActorLocation()-AuthoredGate;
    TInlineComponentArray<UStaticMeshComponent*> Parts(Gate.Get());
    for (auto* Part : Parts)
    {
        if (Part->GetFName()==TEXT("GateRing")) Ring=Part;
        if (Part->GetFName()==TEXT("GateLeft")) Left=Part;
        if (Part->GetFName()==TEXT("GateRight")) Right=Part;
    }
    if (!Ring || !Left || !Right || Ring->GetAttachParent()!=Left.Get()) return false;
    DoorMat=Left->CreateDynamicMaterialInstance(0);
    RightMat=Right->CreateDynamicMaterialInstance(0);
    RingMat=Ring->CreateDynamicMaterialInstance(0);
    UE_LOG(LogTemp,Display,TEXT("Gate layout source=%s actors=%d columns=%d materials=%d"),
        bStandalone ? TEXT("preview") : TEXT("opening"),Scenery.Num(),Columns,PassageMaterials.Num());
    return DoorMat && RightMat && RingMat;
}

void ASunForgeGatePawn::PlaceScenery(const FVector& Eye)
{
    // Keep the art map in centimetres. PICO uses a slightly shorter reach
    // than desktop. Apply one translation to everything, never a per-prop pose.
    const FVector Offset=Eye-AuthoredEye-FVector(bHeadset ? 7. : 0.,0.,0.);
    NearGate=AuthoredGate+Offset;
    for (const auto& Pair : SceneryRoots)
        if (AActor* Root=Pair.Key.Get()) Root->SetActorLocation(Pair.Value+Offset);
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("GateCheckLayout")))
    {
        for (const auto& Piece : Scenery)
            if (AActor* Actor=Piece.Actor.Get())
                UE_LOG(LogTemp,Display,TEXT("GateCheck %s local=%s yaw=%.2f scale=%s portal=%d"),
                    *Actor->GetName(),*(Actor->GetActorLocation()-Offset).ToString(),Actor->GetActorRotation().Yaw,
                    *Actor->GetActorScale3D().ToString(),int32(Piece.bPortalMaterial));
    }
#endif
}

void ASunForgeGatePawn::MoveGate(const FVector& Position)
{
    Gate->SetActorLocation(Position);
    GateFrame->SetActorLocation(Position+FrameOffset);
}

void ASunForgeGatePawn::SetSceneryVisible(bool bVisible,bool bThroughPortal)
{
    // The solid pillars have their own conservative aperture test below.
    // Other unmasked props stay hidden until the threshold is crossed.
    for (const auto& Piece : Scenery)
        if (AActor* Actor=Piece.Actor.Get())
            Actor->SetActorHiddenInGame(!bVisible || (bThroughPortal && !Piece.bPortalMaterial));
}

void ASunForgeGatePawn::UpdateColumnVisibility()
{
    // The art pillars have an opaque material. Let the leaves occlude them
    // normally if their entire bounds fit through the opening for both eyes.
    // Retain the old fallback for extreme leans and columns moved out of view.
    if (SolidColumns.IsEmpty()) return;
    const FVector Eye=HeadPose().GetLocation();
    const FVector Portal=NearGate+FVector(-6.5,0.,172.);
    const double Distance=Portal.X-Eye.X;
    for (const auto& Weak : SolidColumns)
    {
        AActor* Column=Weak.Get();
        if (!Column) continue;
        FVector Centre, Extent;
        Column->GetActorBounds(false,Centre,Extent);
        const FVector Delta=Centre-Eye;
        bool bInside=Distance>0. && Delta.X-Extent.X>Distance;
        // The projected extrema on either axis occur on the near or far face.
        // Leave 7 cm for stereo separation and small late head-pose updates.
        for (double X : {Delta.X-Extent.X,Delta.X+Extent.X})
        {
            if (!bInside) break;
            const double T=Distance/X;
            const FVector Hit=Eye+T*Delta-Portal;
            bInside=FMath::Abs(Hit.Y)+T*Extent.Y<111.6 && FMath::Abs(Hit.Z)+T*Extent.Z<164.6;
        }
        if (Column->IsHidden()==bInside) Column->SetActorHiddenInGame(!bInside);
    }
}
