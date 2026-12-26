#include "SunForgeMeshPreview.h"

#include "HeadMountedDisplayFunctionLibrary.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "UObject/ConstructorHelpers.h"
#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
#include "GoldFlow/GoldFixture.h"
#endif
#if PLATFORM_WINDOWS || PLATFORM_ANDROID
#include "SunForgeRoom.h"
#endif
#if PLATFORM_ANDROID
#include "SunForgeXR.h"
#include "GoldFlow/GoldRoomTrial.h"
#include <android/log.h>
#endif

USunForgeMeshPreview::USunForgeMeshPreview(const FObjectInitializer& Initializer)
    : Super(Initializer)
{
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Surface(
        TEXT("/Game/SunForgeVR/Scenes/Reality/Art/Materials/M_SpatialMeshEdges.M_SpatialMeshEdges"));
    SetMaterial(0,Surface.Object);
    SetVisibility(false);
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetGenerateOverlapEvents(false);
    SetCastShadow(false);
    SetCanEverAffectNavigation(false);
    SetAbsolute(true,true,true);
}

bool USunForgeMeshPreview::Enabled()
{
#if PLATFORM_ANDROID
    return SunForgeXR::IsMeshPreview();
#elif PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
    return FParse::Param(FCommandLine::Get(),TEXT("MeshPreview"));
#else
    return false;
#endif
}

void USunForgeMeshPreview::BeginPreview(bool bHasAccess)
{
    if (bStarted) return;
    bStarted = true;
    bGranted = bHasAccess;
#if PLATFORM_ANDROID
    SunForgeXR::Request(SunForgeXR::ERequest::Warmup);
    bool bGold=false;
    GConfig->GetBool(TEXT("SunForge.Scan"),TEXT("GoldPreview"),bGold,GEngineIni);
    if (bGold && bGranted)
    {
        GoldTrial=MakeShared<FGoldRoomTrial>();
        GoldTrial->Begin(this);
    }
    __android_log_print(ANDROID_LOG_INFO,"SunForgeMR","mesh preview start access=%d material=%d",
        int32(bGranted),int32(GetMaterial(0)!=nullptr));
#elif PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("GoldFlowFixture")))
    {
        GoldFixture=MakeShared<FGoldFixture>();
        GoldFixture->Begin(this);
    }
    else RefreshGeometry();
#endif
}

void USunForgeMeshPreview::AdvancePreview(float DeltaSeconds)
{
#if PLATFORM_ANDROID
    if (!bStarted) return;
    const auto Status = SunForgeXR::Status();
    if (Status == SunForgeXR::EStatus::Ready)
        SunForgeXR::Request(SunForgeXR::ERequest::Projection);
    if (!bGranted || Status != SunForgeXR::EStatus::Presenting) return;
    if (!bRequested)
    {
        SunForgeXR::RequestMeshPreview(true);
        bRequested = true;
    }
    if (GoldTrial && GoldTrial->Playing(this,DeltaSeconds)) return;
    SinceUpdate += DeltaSeconds;
    if (SinceUpdate < .12f) return;
    SinceUpdate = 0.f;
    const uint64 Next = SunForgeXR::MeshRevision();
    if (Next != Revision)
    {
        Revision = Next;
        RefreshGeometry();
    }
#elif PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
    if (GoldFixture) GoldFixture->Step(DeltaSeconds);
#endif
}

void USunForgeMeshPreview::RefreshGeometry()
{
#if PLATFORM_WINDOWS || PLATFORM_ANDROID
    using namespace SunForgeXR;
    TArray<FRoomTriangle> Mesh;
#if PLATFORM_ANDROID
    Mesh = RoomTriangles();
#elif !UE_BUILD_SHIPPING
    // A tiny off-device test grid exercises the material with both windings.
    if (!FParse::Param(FCommandLine::Get(),TEXT("MeshFixture"))) return;
    for (int32 Y = -6; Y < 6; ++Y)
    for (int32 Z = -4; Z < 4; ++Z)
    {
        const FVector3f A(2.f,Y*.2f,Z*.2f);
        const FVector3f B(0,.2f,0), C(0,0,.2f);
        Mesh.Add({A,A+B,A+C});
        Mesh.Add({A+B+C,A+B,A+C});
    }
#endif
    if (Mesh.IsEmpty())
    {
        ClearAllMeshSections();
        SetVisibility(false);
        return;
    }
    const double Scale = UHeadMountedDisplayFunctionLibrary::GetWorldToMetersScale(this);
#if PLATFORM_ANDROID
    SetWorldTransform(UHeadMountedDisplayFunctionLibrary::GetTrackingToWorldTransform(this));
#else
    SetWorldTransform(GetOwner()->GetActorTransform());
#endif
    // Per-face UVs are barycentric coordinates. The material only shades the
    // three edges. Nothing is subdivided, snapped to a plane or closed over.
    FProcMeshSection Section;
    Section.ProcVertexBuffer.Reserve(Mesh.Num()*3);
    Section.ProcIndexBuffer.Reserve(Mesh.Num()*3);
    auto Corner = [&Section,Scale](FVector3f Position, FVector2D UV)
    {
        FProcMeshVertex& Vertex = Section.ProcVertexBuffer.AddDefaulted_GetRef();
        Vertex.Position = FVector(Position)*Scale;
        Vertex.UV0 = UV;
        Section.SectionLocalBox += Vertex.Position;
        Section.ProcIndexBuffer.Add(Section.ProcVertexBuffer.Num()-1);
    };
    for (const FRoomTriangle& Face : Mesh)
    {
        Corner(Face.A,FVector2D(1,0));
        Corner(Face.B,FVector2D(0,1));
        Corner(Face.C,FVector2D(0,0));
    }
    Section.bEnableCollision = false;
    Section.bSectionVisible = true;
    SetProcMeshSection(0,Section);
#if PLATFORM_ANDROID
    SetVisibility(!GoldTrial || !GoldTrial->HasInk());
    __android_log_print(ANDROID_LOG_INFO,"SunForgeMR","mesh drawn revision=%llu triangles=%d",
        static_cast<unsigned long long>(Revision),Mesh.Num());
#else
    SetVisibility(true);
    UE_LOG(LogTemp,Log,TEXT("SunForgeScan: fixture triangles=%d vertices=%d"),Mesh.Num(),Section.ProcVertexBuffer.Num());
    UE_LOG(LogTemp,Log,TEXT("SunForgeScan: fixture base=%s scale=%.1f mat=%s bounds=%s"),
        *GetComponentTransform().ToString(),Scale,*GetNameSafe(GetMaterial(0)),*Bounds.GetBox().ToString());
#endif
#endif
}

void USunForgeMeshPreview::EndPreview()
{
    if (!bStarted) return;
#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
    GoldFixture.Reset();
#endif
#if PLATFORM_ANDROID
    if (GoldTrial) { GoldTrial->End(); GoldTrial.Reset(); }
    SunForgeXR::RequestMeshPreview(false);
    SunForgeXR::Request(SunForgeXR::ERequest::Off);
#endif
    ClearAllMeshSections();
    bStarted = false;
}

