#include "GoldFixture.h"

#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
#include "SunForgeGoldFlow.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

void FGoldFixture::Begin(UProceduralMeshComponent* Display)
{
    const auto Base=Display->GetOwner()->GetActorTransform();
    Eye=Display->GetOwner()->FindComponentByClass<UCameraComponent>();
    bCapture=FParse::Param(FCommandLine::Get(),TEXT("GoldFlowCapture"));
    bPlumes=FParse::Param(FCommandLine::Get(),TEXT("SolarPlumes"));
    UClass* BP=LoadClass<ASunForgeGoldFlow>(nullptr,
        TEXT("/Game/SunForgeVR/Shared/VFX/GoldFlow/BP_GoldFlow.BP_GoldFlow_C"));
    if (!BP) return;
    // Connect two gridded walls along a vertical corner. Each triangle has
    // its own vertices, matching the actual scan preview's triangle soup.
    FProcMeshSection Section;
    Section.bEnableCollision=false;
    auto Vertex=[&](int32 I,int32 J,int32 Shade)
    {
        auto& V=Section.ProcVertexBuffer.AddDefaulted_GetRef();
        const double D=I*12.;
        V.Position=FVector(180.-FMath::Max(0.,D),60.+FMath::Min(0.,D),J*12.);
        V.Color=FColor(Shade,Shade*2,Shade*3);
        Section.SectionLocalBox+=V.Position;
        Section.ProcIndexBuffer.Add(Section.ProcVertexBuffer.Num()-1);
    };
    for (int32 I=-24;I<12;++I)
    for (int32 J=-10;J<10;++J)
    {
        const int32 Shade=I<0 ? 4 : 2;
        Vertex(I,J,Shade);Vertex(I+1,J,Shade);Vertex(I,J+1,Shade);
        Vertex(I+1,J+1,Shade+1);Vertex(I,J+1,Shade+1);Vertex(I+1,J,Shade+1);
    }
    Display->SetWorldTransform(Base);
    Display->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/EngineDebugMaterials/VertexColorViewMode_ColorOnly.VertexColorViewMode_ColorOnly")));
    Display->SetProcMeshSection(0,Section);
    Display->SetVisibility(true);

    auto* Actor=Display->GetWorld()->SpawnActor<ASunForgeGoldFlow>(BP,Base.TransformPosition({180,-4,0}),Base.Rotator());
    if (!Actor) return;
    if (bPlumes) Actor->Pattern=LoadObject<USunForgeGoldPattern>(nullptr,
        TEXT("/Game/SunForgeVR/Shared/VFX/GoldFlow/DA_SolarPlumes.DA_SolarPlumes"));
    Actor->Span=bPlumes ? 310.f : 378.f;
    Actor->SurfaceOffset=.32f;
    const double Start=FPlatformTime::Seconds();
    if (!Actor->ConformToComponent(Display)) { UE_LOG(LogTemp,Error,TEXT("GoldFixture fit failed")); return; }
    Actor->Seek(0);
    Flow=Actor;
    UE_LOG(LogTemp,Display,TEXT("GoldFixture: input=%d triangles, output=%d triangles, bind=%.2fms"),
        Section.ProcIndexBuffer.Num()/3,Actor->Strands->GetProcMeshSection(0)->ProcIndexBuffer.Num()/3,
        (FPlatformTime::Seconds()-Start)*1000.);
}

void FGoldFixture::Step(float Seconds)
{
    if (!Flow.IsValid()) return;
    Elapsed+=Seconds;
    if (Elapsed<1.f) return;
    if (bCapture && (FScreenshotRequest::IsScreenshotRequested() || Frame>=228)) return;
    const float T=bCapture ? Frame/30.f : FMath::Fmod(Elapsed-1.f,7.6f);
    Flow->Seek(T);
    if (Eye.IsValid())
    {
        const double Offset=18.*FMath::Sin(T*UE_DOUBLE_TWO_PI/7.6);
        Eye->SetRelativeLocation(FVector(0,Offset,0));
        Eye->SetRelativeRotation(FRotator(0,-FMath::RadiansToDegrees(FMath::Atan(Offset/180.)),0));
    }
    if (bCapture)
    {
        FScreenshotRequest::RequestScreenshot(
            FString::Printf(TEXT("Gold%s%03d"), bPlumes?TEXT("B"):TEXT("A"),Frame),false,false);
        ++Frame;
    }
}
#endif
