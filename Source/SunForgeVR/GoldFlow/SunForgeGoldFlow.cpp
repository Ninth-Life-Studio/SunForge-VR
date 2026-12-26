#include "SunForgeGoldFlow.h"

#include "GoldClip.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "KismetProceduralMeshLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#if PLATFORM_ANDROID
#include "HeadMountedDisplayFunctionLibrary.h"
#include "SunForgeRoom.h"
#endif

namespace GoldFlow
{
    // The shader uses sin(... - FlowSeconds * 5.2). Wrap only the highlight
    // after growth, keeping the clock small on half-precision mobile GPUs.
    constexpr float LightPeriod = UE_TWO_PI / 5.2f;
    // The two outside vertices bound a shader stroke, including its travelling
    // highlight. The same UV fields are interpolated through every clipped seam.
    static void Ribbons(const USunForgeGoldPattern& Pattern, double Scale, bool bHold,
        TArray<FInkVertex>& Ink, TArray<int32>& Indices)
    {
        for (const FGoldStroke& S : Pattern.Strokes)
        {
            const int32 N = S.Knots.Num();
            if (N < 2) continue;
            auto XY = [&](int32 I) { const auto& V = S.Knots[I]; return FVector2D(V.X,-V.Y); };
            for (int32 I=0; I<N; ++I)
            {
                const FVector4 K = S.Knots[I];
                const FVector2D Tangent = (XY(FMath::Min(N-1,I+1))-XY(FMath::Max(0,I-1))).GetSafeNormal();
                const FVector2D Normal(-Tangent.Y,Tangent.X);
                const double Half = FMath::Max(2.35,K.W*2.6+.65);
                const double D = FMath::Clamp(K.Z,0.,1.);
                // Inverse of the review player's eased arc-length clock.
                double U = D;
                for (int J=0; J<4; ++J) U = D - .036*FMath::Sin(UE_DOUBLE_TWO_PI*U);
                const double End=bHold ? Pattern.Duration+LightPeriod+1. : S.Retreat+S.RetreatDuration*D;
                const FVector2D Time(S.Start+S.Duration*U,End);
                const int32 Offset = Ink.Num();
                for (double Sign : {-1.,1.})
                    Ink.Add({(XY(I)+Sign*Normal*Half)*Scale,{Sign,D},Time,{K.W/Half,S.Light}});
                if (I>0) Indices.Append({Offset-2,Offset-1,Offset,Offset,Offset-1,Offset+1});
            }
        }
    }

    // Lift shared vertices together so that adjacent pieces remain joined along folds.
    static void OffsetSurface(TArray<FSurfaceFace>& Chart, double Lift)
    {
        if (Lift<=0) return;
        TMap<FVector,FVector> Totals; // Unfold already welded the shared vertices.
        for (const auto& Face : Chart)
        {
            const FVector2D A=Face.UV[1]-Face.UV[0], B=Face.UV[2]-Face.UV[0];
            const FVector Front = FVector::CrossProduct(Face.P[1]-Face.P[0],Face.P[2]-Face.P[0]).GetSafeNormal()
                * (FVector2D::CrossProduct(A,B)>0 ? -1. : 1.);
            for (auto& P : Face.P) Totals.FindOrAdd(P,FVector::ZeroVector) += Front;
        }
        for (auto& Face : Chart)
            for (auto& P : Face.P) P += Totals.FindChecked(P).GetSafeNormal()*Lift;
    }
}

ASunForgeGoldFlow::ASunForgeGoldFlow()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    Strands=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("GoldStrands"));
    SetRootComponent(Strands);
    Strands->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Strands->SetGenerateOverlapEvents(false);
    Strands->SetCanEverAffectNavigation(false);
    Strands->SetCastShadow(false);
}

void ASunForgeGoldFlow::ClearFlow()
{
    StopFollowingRoom();
    ResetMesh();
}

void ASunForgeGoldFlow::ResetMesh()
{
    SetActorTickEnabled(false);
    Strands->SetVisibility(false);
    Strands->ClearAllMeshSections();
    Strands->SetMaterial(0,nullptr);
    Instance=nullptr;
    Elapsed=0;
    bWantsPlayback=false;
}

bool ASunForgeGoldFlow::Build(const TArray<FVector>& Local, const TArray<int32>& Faces, bool bFree)
{
    bBound=!bFree;
    auto Failed=[this](){ ResetMesh(); return false; };
    if (!Pattern || !FlowMaterial || Pattern->Strokes.IsEmpty()) return Failed();
    TArray<GoldFlow::FInkVertex> Ink;
    TArray<int32> Indices;
    GoldFlow::Ribbons(*Pattern, FMath::Clamp(Span,5.f,1500.f)/1600., bHoldAfterGrowth, Ink, Indices);
    if (Indices.IsEmpty()) return Failed();
    FProcMeshSection Section;
    if (!bFree)
    {
        TArray<GoldFlow::FSurfaceFace> Chart;
        if (!GoldFlow::Unfold(Local,Faces,FVector::ZeroVector,FVector::RightVector,FVector::UpVector,Span*.72,Chart))
            return Failed();
        GoldFlow::OffsetSurface(Chart,FMath::Clamp(SurfaceOffset,0.f,1.f));
        if (!GoldFlow::Clip(Chart,Ink,Indices,Section)) return Failed();
    }
    else
    {
        // Standalone preview is the curved ribbons themselves, no carrier quad.
        Section.ProcVertexBuffer.Reserve(Ink.Num());
        for (const auto& P : Ink)
        {
            auto& V=Section.ProcVertexBuffer.AddDefaulted_GetRef();
            V.Position=FVector(0,P.Point.X,P.Point.Y);
            V.UV0=P.UV0; V.UV1=P.UV1; V.UV2=P.UV2;
            Section.SectionLocalBox+=V.Position;
        }
        for (int32 I : Indices) Section.ProcIndexBuffer.Add(I);
    }
    Section.bSectionVisible=true;
    Section.bEnableCollision=false;
    if (!Instance || Instance->Parent!=FlowMaterial)
    {
        Instance=UMaterialInstanceDynamic::Create(FlowMaterial,this);
        if (!Instance) return Failed();
        Instance->SetFlags(RF_Transient);
        Strands->SetMaterial(0,Instance);
    }
    Strands->SetProcMeshSection(0,Section);
    SetStyle(Gold,Thickness);
    const bool bRunning=HasActorBegunPlay() && bAutoPlay;
    Seek(bRunning?0:PreviewTime,bRunning);
    return true;
}

bool ASunForgeGoldFlow::ConformToTriangles(const TArray<FVector>& WorldVertices, const TArray<int32>& Indices)
{
    StopFollowingRoom();
    return FitWorld(WorldVertices,Indices);
}

bool ASunForgeGoldFlow::FitWorld(const TArray<FVector>& WorldVertices, const TArray<int32>& Indices)
{
    if (WorldVertices.IsEmpty() || Indices.Num()<3) { ResetMesh(); bBound=true; return false; }
    TArray<FVector> Local;
    Local.Reserve(WorldVertices.Num());
    const FTransform Frame=GetActorTransform();
    for (const auto& V : WorldVertices) Local.Add(Frame.InverseTransformPosition(V));
    return Build(Local,Indices,false);
}

bool ASunForgeGoldFlow::ConformToComponent(UProceduralMeshComponent* Component)
{
    TArray<FVector> Points;
    TArray<int32> Faces;
    if (IsValid(Component) && Component!=Strands)
    {
        const FTransform X=Component->GetComponentTransform();
        for (int32 I=0;I<Component->GetNumSections();++I)
        {
            const auto* S=Component->GetProcMeshSection(I);
            if (!S) continue;
            const int32 Base=Points.Num();
            for (const auto& V : S->ProcVertexBuffer) Points.Add(X.TransformPosition(V.Position));
            for (uint32 J : S->ProcIndexBuffer) Faces.Add(Base+int32(J));
        }
    }
    return ConformToTriangles(Points,Faces);
}

bool ASunForgeGoldFlow::ConformToRoom()
{
    StopFollowingRoom();
    return FitRoom();
}

bool ASunForgeGoldFlow::FitRoom()
{
    TArray<FVector> Points;
    TArray<int32> Faces;
#if PLATFORM_ANDROID
    const auto Mesh=SunForgeXR::RoomTriangles();
    const FTransform X=UHeadMountedDisplayFunctionLibrary::GetTrackingToWorldTransform(this);
    const double Scale=UHeadMountedDisplayFunctionLibrary::GetWorldToMetersScale(this);
    Points.Reserve(3*Mesh.Num()); Faces.Reserve(3*Mesh.Num());
    for (const auto& Face : Mesh)
        for (const auto& P : {Face.A,Face.B,Face.C})
            Faces.Add(Points.Add(X.TransformPosition(FVector(P)*Scale)));
#endif
    return FitWorld(Points,Faces);
}

void ASunForgeGoldFlow::FollowRoom(float UpdateInterval)
{
    ClearFlow();
    bBound=true;
#if PLATFORM_ANDROID
    if (!GetWorld()) return;
    LastRevision=MAX_uint64;
    Elapsed=bAutoPlay?0.f:PreviewTime;
    bWantsPlayback=bAutoPlay;
    GetWorld()->GetTimerManager().SetTimer(RoomTimer,this,&ASunForgeGoldFlow::RefreshRoom,
        FMath::Clamp(UpdateInterval,.25f,10.f),true);
    RefreshRoom();
#endif
}

void ASunForgeGoldFlow::RefreshRoom()
{
#if PLATFORM_ANDROID
    const uint64 Next=SunForgeXR::MeshRevision();
    if (LastRevision==Next && LastPose.Equals(GetActorTransform())) return;
    LastRevision=Next;
    LastPose=GetActorTransform();
    const float Time=Elapsed;
    const bool bResume=bWantsPlayback;
    FitRoom();
    // A lost surface stays hidden. Reacquisition resumes at the same position.
    Seek(Time,bResume);
#endif
}

void ASunForgeGoldFlow::StopFollowingRoom()
{
    if (RoomTimer.IsValid() && GetWorld()) GetWorld()->GetTimerManager().ClearTimer(RoomTimer);
}

void ASunForgeGoldFlow::EndPlay(const EEndPlayReason::Type Reason)
{
    StopFollowingRoom();
    Super::EndPlay(Reason);
}

bool ASunForgeGoldFlow::Rebuild()
{
    StopFollowingRoom();
    if (!SurfaceActor) return Build({},{},true);
    if (IsValid(SurfaceActor) && SurfaceActor!=this)
    {
        if (auto* Mesh=SurfaceActor->FindComponentByClass<UProceduralMeshComponent>())
            return ConformToComponent(Mesh);
        if (auto* Static=SurfaceActor->FindComponentByClass<UStaticMeshComponent>())
        {
            UStaticMesh* Asset=Static->GetStaticMesh();
            if (Asset && Asset->bAllowCPUAccess && Asset->GetNumLODs()>0)
            {
                TArray<FVector> Points;
                TArray<int32> Faces;
                for (int32 I=0;I<Asset->GetNumSections(0);++I)
                {
                    TArray<FVector> P,N;
                    TArray<int32> F;
                    TArray<FVector2D> UV;
                    TArray<FProcMeshTangent> T;
                    UKismetProceduralMeshLibrary::GetSectionFromStaticMesh(Asset,0,I,P,F,N,UV,T);
                    const int32 Base=Points.Num();
                    for (const auto& V : P) Points.Add(Static->GetComponentTransform().TransformPosition(V));
                    for (int32 J : F) Faces.Add(J+Base);
                }
                return ConformToTriangles(Points,Faces);
            }
        }
    }
    ClearFlow();
    return false;
}

void ASunForgeGoldFlow::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (Pattern && FlowMaterial) Rebuild();
    else ClearFlow();
}

void ASunForgeGoldFlow::BeginPlay()
{
    Super::BeginPlay();
    if (!Instance && !bBound) Rebuild();
    if (bAutoPlay) PlayFromStart();
}

void ASunForgeGoldFlow::PlayFromStart() { Seek(0,true); }

void ASunForgeGoldFlow::Seek(float Seconds, bool bPlay)
{
    bWantsPlayback=bPlay;
    if (!Pattern) {SetActorTickEnabled(false);return;}
    Elapsed=FMath::Clamp(Seconds,0.f,Pattern->Duration);
    if (!Instance) {SetActorTickEnabled(false);return;}
    Instance->SetScalarParameterValue(TEXT("FlowSeconds"),Elapsed);
    Strands->SetVisibility(bHoldAfterGrowth || Elapsed<Pattern->Duration);
    SetActorTickEnabled(bPlay);
}

void ASunForgeGoldFlow::SetStyle(FLinearColor Tint, float LineScale)
{
    Gold=Tint;
    Thickness=FMath::Clamp(LineScale,.4f,2.f);
    if (Instance)
    {
        Instance->SetVectorParameterValue(TEXT("GoldTint"),Gold);
        Instance->SetScalarParameterValue(TEXT("Thickness"),Thickness);
    }
}

void ASunForgeGoldFlow::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Instance || !Pattern || Pattern->Duration<=0.f) {ClearFlow();return;}
    Elapsed+=DeltaSeconds*FMath::Clamp(Speed,.05f,4.f);
    if (Elapsed>=Pattern->Duration)
    {
        if (bHoldAfterGrowth)
            Elapsed=Pattern->Duration+FMath::Fmod(Elapsed-Pattern->Duration,GoldFlow::LightPeriod);
        else if (bLoop) Elapsed=FMath::Fmod(Elapsed,Pattern->Duration);
        else {Seek(Pattern->Duration,false);return;}
    }
    Instance->SetScalarParameterValue(TEXT("FlowSeconds"),Elapsed);
}

