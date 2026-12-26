#include "GoldRoomTrial.h"

#if PLATFORM_ANDROID || WITH_DEV_AUTOMATION_TESTS
#include "ProceduralMeshComponent.h"

namespace GoldFlow::Trial
{
    struct FTarget
    {
        FVector Point, Inward;
        double Range = 0.;
    };

    // Double-sided, nearest positive hit. The real mesh has no collision body.
    static bool Pick(const FProcMeshSection& Mesh,const FVector& Eye,const FVector& Direction,
        double Units, FTarget& Target)
    {
        const auto& Index=Mesh.ProcIndexBuffer;
        const auto& Vert=Mesh.ProcVertexBuffer;
        double Closest = 8.*Units;
        bool bFound = false;
        for (int32 I=0;I+2<Index.Num();I+=3)
        {
            const FVector A=Vert[Index[I]].Position;
            const FVector AB=Vert[Index[I+1]].Position-A, AC=Vert[Index[I+2]].Position-A;
            const FVector P=Direction^AC;
            const double Det=AB|P;
            if (FMath::Abs(Det)<1.e-7) continue;
            const FVector E=Eye-A;
            const double U=(E|P)/Det;
            if (U<0. || U>1.) continue;
            const FVector Q=E^AB;
            const double V=(Direction|Q)/Det;
            if (V<0. || U+V>1.) continue;
            const double T=(AC|Q)/Det;
            if (T<.24*Units || T>=Closest) continue;
            FVector N=(AB^AC).GetSafeNormal();
            if ((Direction|N)<0.) N=-N;
            Closest=T;
            Target={Eye+Direction*T,N,T};
            bFound=true;
        }
        return bFound;
    }

    static bool Aim(const FProcMeshSection& Mesh, const FVector& Eye,const FQuat& Head,
        double Units, FTarget& Target, bool& bDirect)
    {
        const FVector D=Head.GetForwardVector();
        bDirect=Pick(Mesh,Eye,D,Units,Target);
        if (bDirect) return true;
        // Permit a small tracking hole at the exact centre, but every seed
        // must lie on a real scanned triangle within the central five degrees.
        for (const double R : {.04366,.08748})
            for (const FVector Axis : {Head.GetRightVector(),-Head.GetRightVector(),Head.GetUpVector(),-Head.GetUpVector()})
                if (Pick(Mesh,Eye,(D+Axis*R).GetSafeNormal(),Units,Target)) return true;
        return false;
    }
}
#endif

#if PLATFORM_ANDROID
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "IXRTrackingSystem.h"
#include <android/log.h>

void FGoldRoomTrial::Begin(UProceduralMeshComponent* Display)
{
    UClass* BP=LoadClass<ASunForgeGoldFlow>(nullptr,
        TEXT("/Game/SunForgeVR/Shared/VFX/GoldFlow/BP_GoldFlow.BP_GoldFlow_C"));
    if (BP)
    {
        auto* Actor=Display->GetWorld()->SpawnActor<ASunForgeGoldFlow>(BP);
        if (Actor)
        {
            Actor->ClearFlow();
            Flow=Actor;
            Plumes.Reset(LoadObject<USunForgeGoldPattern>(nullptr,
                TEXT("/Game/SunForgeVR/Shared/VFX/GoldFlow/DA_SolarPlumes.DA_SolarPlumes")));
        }
    }
    __android_log_print(ANDROID_LOG_INFO,"SunForgeMR","gold ready actor=%d hold=1 plumes=%d material=%d",
        int32(Flow.IsValid()),int32(Plumes.IsValid()),
        int32(Flow.IsValid() && Flow->FlowMaterial!=nullptr));
}

bool FGoldRoomTrial::Playing(UProceduralMeshComponent* Display, float Delta)
{
    if (!Plumes.IsValid()) return false;
    if (HasInk())
    {
        Wait-=Delta;
        if (Wait>0.f) return true;
        if (bCheckHold)
        {
            int32 Visible=0;
            for (const auto& A : Held) if (A.IsValid() && A->Strands->IsVisible()) ++Visible;
            __android_log_print(ANDROID_LOG_INFO,"SunForgeMR","gold retained after growth visible=%d total=%d",Visible,Held.Num());
            bCheckHold=false;
        }
        // Bound the draw cost. Never evict an old design to make room.
        if (Held.Num()>=6) return true;
    }
    const auto* Section=Display->GetProcMeshSection(0);
    if (!Section || Section->ProcIndexBuffer.IsEmpty()) return false;
    if (!HasInk()) Wait-=Delta;
    if (Wait>0.f) return false;
    SampleTime+=Delta;
    if (SampleTime<.15f) return false;
    const float Sample=FMath::Min(SampleTime,.2f);
    SampleTime=0.f;
    FVector Eye;
    FQuat Head;
    if (!GEngine || !GEngine->XRSystem.IsValid() || !GEngine->XRSystem->IsHeadTrackingAllowed()
        || !GEngine->XRSystem->GetCurrentPose(IXRTrackingSystem::HMDDeviceId,Head,Eye)) return false;
    const FVector D=Head.GetForwardVector();
    if ((PreviousAim|D)<.9925) { PreviousAim=D; Still=0.f; return false; }
    Still+=Sample;
    if (Still<(HasInk()?.85f:.45f)) return false;
    const double Units=UHeadMountedDisplayFunctionLibrary::GetWorldToMetersScale(Display);
    GoldFlow::Trial::FTarget Hit;
    bool bDirect=false;
    if (!GoldFlow::Trial::Aim(*Section,Eye,Head,Units,Hit,bDirect))
    {
        if (Still>1.2f)
        {
            __android_log_print(ANDROID_LOG_INFO,"SunForgeMR","gold waiting for scanned surface");
            Still=0.f;
        }
        return false;
    }
    const FTransform Tracking=UHeadMountedDisplayFunctionLibrary::GetTrackingToWorldTransform(Display);
    Display->SetWorldTransform(Tracking);
    const FVector Axis=Hit.Inward;
    const FVector WorldPoint=Tracking.TransformPosition(Hit.Point);
    const double Width=FMath::Clamp(Hit.Range*1.25,.60*Units,3.7*Units);
    // Do not stack multiple permanent designs while looking at the same patch.
    for (const auto& Existing : Held)
    {
        if (!Existing.IsValid()) continue;
        const bool bSameSide=(Existing->GetActorForwardVector()|Tracking.TransformVectorNoScale(Axis))>.65;
        const double Gap=bSameSide?.36*(Width+Existing->Span):.26*FMath::Min(Width,double(Existing->Span));
        if (FVector::DistSquared(WorldPoint,Existing->GetActorLocation())<FMath::Square(Gap))
        {
            Still=0.f;
            return false;
        }
    }
    if (!Flow.IsValid() && HasInk() && Held[0].IsValid())
        Flow=Display->GetWorld()->SpawnActor<ASunForgeGoldFlow>(Held[0]->GetClass());
    auto* Actor=Flow.Get();
    if (!Actor) return false;
    const bool bHorizontal=FMath::Abs(Axis.Z)>.72;
    const FQuat Orientation=bHorizontal ? FRotationMatrix::MakeFromXY(Axis,Head.GetRightVector()).ToQuat()
                                        : FRotationMatrix::MakeFromXZ(Axis,FVector::UpVector).ToQuat();
    Actor->SetActorLocationAndRotation(WorldPoint,Tracking.TransformRotation(Orientation));
    Actor->Pattern=Plumes.Get();
    Actor->bHoldAfterGrowth=true;
    Actor->Span=Width;
    Actor->Thickness=1.12f;
    const double Start=FPlatformTime::Seconds();
    // Use exactly the same snapshot that the viewer saw during acquisition.
    // New mesh data continues to arrive but does not move a stroke in progress.
    const bool bFit=Actor->ConformToComponent(Display);
    const auto* Result=bFit?Actor->Strands->GetProcMeshSection(0):nullptr;
    const int32 Count=Result?Result->ProcIndexBuffer.Num()/3:0;
    __android_log_print(ANDROID_LOG_INFO,"SunForgeMR",
        "gold bind pattern=%c direct=%d facing=%s scan=%d drawn=%d bindMs=%.1f",
        'B',int32(bDirect),bHorizontal?(Axis.Z>0?"up":"down"):"side",
        Section->ProcIndexBuffer.Num()/3,Count,(FPlatformTime::Seconds()-Start)*1000.);
    if (!bFit || Count<48)
    {
        Actor->ClearFlow();
        Wait=.6f;
        return false;
    }
    Actor->PlayFromStart();
    Display->SetVisibility(false);
    Held.Add(Actor);
    Flow.Reset();
    bCheckHold=true;
    Wait=Actor->Pattern->Duration+.4f;
    Still=SampleTime=0.f;
    PreviousAim=FVector::ZeroVector;
    return true;
}

void FGoldRoomTrial::End()
{
    if (Flow.IsValid()) Flow->Destroy();
    Flow.Reset();
    for (const auto& Actor : Held) if (Actor.IsValid()) Actor->Destroy();
    Held.Reset();
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSunForgeGoldAim,"SunForge.GoldFlow.Aim",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSunForgeGoldAim::RunTest(const FString&)
{
    using namespace GoldFlow::Trial;
    FProcMeshSection S;
    auto Place=[&](double X, double Y){
        const int32 Offset=S.ProcVertexBuffer.Num();
        for (FVector Point : {FVector(X,Y-3,-10),FVector(X,Y+3,-10),FVector(X,Y,10)})
            S.ProcVertexBuffer.AddDefaulted_GetRef().Position=Point;
        S.ProcIndexBuffer.Append({uint32(Offset),uint32(Offset+1),uint32(Offset+2)});
    };
    FTarget Hit;
    bool Direct=false;
    const auto Probe=[&](){return Aim(S,FVector::ZeroVector,FQuat::Identity,100.,Hit,Direct);};
    Place(-70,0); Place(10,0); Place(200,50);
    TestFalse(TEXT("No fake hit behind, outside aim or too near"),Probe());
    Place(100,4.4);
    TestTrue(TEXT("Small centre hole"),Probe() && !Direct && Hit.Point.Y>3.);
    Place(235,0); Place(125,0);
    Swap(S.ProcIndexBuffer.Last(),S.ProcIndexBuffer.Last(1));
    TestTrue(TEXT("Centre takes priority, either winding"),Probe() && Direct
        && Hit.Point.Equals(FVector(125,0,0),.001) && Hit.Inward.X>.99);
    return !HasAnyErrors();
}
#endif
