#include "SunForgeGatePreview.h"
#include "SunForgeGateSteps.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureCube.h"
#include "Engine/World.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Features/IModularFeatures.h"
#include "GameFramework/PlayerController.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "HeadMountedDisplayTypes.h"
#include "IHandTracker.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"
#include "Misc/CommandLine.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#if WITH_EDITOR
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#endif
#if PLATFORM_ANDROID
#include "SunForgeXR.h"
#include <android/log.h>
#endif

namespace GatePassage
{
    // The three attacks in SW_GateVisitor are at 0, .67 and 1.55 seconds.
    constexpr float FirstKnock = 2.15f;
    constexpr float FoldStart = FirstKnock+1.55f+3.f;
    constexpr float FoldDuration = 4.5f;
    constexpr float GuideStart = FoldStart+FoldDuration+.45f;
    constexpr float TravelSeconds = 5.f;
    constexpr float OpeningSeconds = 6.f;
    constexpr float CrossingSeconds = 4.8f;
    // The sky and the light on the bridge share one clock, including
    // the part of the ascent that continues after passthrough closes.
    constexpr float SunriseDelay = 1.6f;
    constexpr float SunriseSeconds = 17.f;
    constexpr float SunsetStart = SunriseDelay+SunriseSeconds+3.f;
    constexpr float ExtinguishSeconds = 1.8f;
    constexpr float SkyEnd = SunsetStart+ExtinguishSeconds;
    // Resting grip: centre of the burnished lower arc, measured in ring space (cm).
    const FVector GripOffset(0.,-7.134,-23.334);

    float Ease(float T)
    {
        T = FMath::Clamp(T,0.f,1.f);
        return T*T*T*(10.f+T*(6.f*T-15.f));
    }

    // Build the whole short cue once per knock. Keep successive eruptions
    // apart, but allow either side to ignite next, with irregular timing.
    constexpr float ArcInterval=1.75f;
    void PlanProminences(TArray<float>& Angles, int32 Seed)
    {
        FRandomStream Layout{Seed};
        Angles.Reset();
        float Azimuth=Layout.FRandRange(-UE_PI,UE_PI);
        const int32 Count=4+FMath::FloorToInt(SkyEnd/ArcInterval);
        for (int32 I=0; I<Count; ++I)
        {
            if (I>0)
                Azimuth=FMath::UnwindRadians(Azimuth+Layout.FRandRange(1.68f,2.f*UE_PI-1.68f));
            if (I>1)
            {
                // A fading loop can still be visible two beats later.
                const float Gap=FMath::UnwindRadians(Azimuth-Angles[I-2]);
                if (FMath::Abs(Gap)<.83f)
                    Azimuth=FMath::UnwindRadians(Angles[I-2]+(Gap<0.f ? -.83f : .83f));
            }
            Angles.Add(Azimuth);
        }
    }

    // Three parallel RGB lanes shared by both eyes. The latest possible end
    // (.70 + 4.50 s) precedes lane reuse (3 * 1.75 s), even at low FPS.
    void UpdateProminences(UMaterialInstanceDynamic& Sky, int32 Seed, float Seconds, const TArray<float>& Angles)
    {
        const int32 Tick=FMath::FloorToInt(Seconds/ArcInterval);
        FLinearColor AxisX{}, AxisY{}, Phase{}, Breadth{}, Lean{};
        for (int32 I=0; I<3; ++I)
        {
            const int32 Event=Tick+3-I;
            const int32 Lane=Event%3;
            FRandomStream Shape{int32(HashCombineFast(uint32(Seed),uint32(Event)))};
            const float Delay=Shape.FRandRange(0.f,.70f);
            const float Lifetime=Shape.FRandRange(3.26f,4.50f);
            const float T=FMath::Clamp((Seconds-(Event-3)*ArcInterval-Delay)/Lifetime,0.f,1.f);
            const float Tilt=Shape.FRandRange(-.86f,.86f);
            const float Angle=Angles[Event]+Tilt*.21f*Ease(T);
            FMath::SinCos(&AxisY.Component(Lane),&AxisX.Component(Lane),Angle);
            Phase.Component(Lane)=T;
            Breadth.Component(Lane)=Shape.FRandRange(.106f,.237f);
            Lean.Component(Lane)=Tilt;
        }
        Sky.SetVectorParameterValue(TEXT("ArcX"),AxisX);
        Sky.SetVectorParameterValue(TEXT("ArcY"),AxisY);
        Sky.SetVectorParameterValue(TEXT("ArcLife"),Phase);
        Sky.SetVectorParameterValue(TEXT("ArcWidth"),Breadth);
        Sky.SetVectorParameterValue(TEXT("ArcLean"),Lean);
    }

    void MakeSky(UProceduralMeshComponent* Mesh)
    {
        // The apron terminates at 34.5 m. Place the hall immediately behind
        // it, the ridges farther back, and the lower clouds below the path.
        constexpr int32 Lon = 216, Lat = 120;
        TArray<FVector> P;
        TArray<FVector2D> A,B,Mix;
        TArray<int32> Indices;
        for (int32 Y=0; Y<=Lat; ++Y)
        {
            const double Pitch = 180.*Y/Lat-90.;
            for (int32 X=0; X<=Lon; ++X)
            {
                const double Yaw = 360.*X/Lon-180.;
                const double BackYaw = Yaw >= 0 ? Yaw-180. : Yaw+180.;
                const FVector Dir=FRotator(Pitch,Yaw,0.).Vector();
                const double Hall=(1.-Ease((FMath::Abs(Yaw)-13.)/11.))
                    *(1.-Ease((Pitch-8.)/8.)) * Ease((Pitch+11.)/8.);
                double Range=FMath::Lerp(10500.,21500.,double(Ease((Pitch-6.)/24.)));
                Range=FMath::Lerp(Range,3790./FMath::Max(.4,Dir.X),Hall);
                const double Below=Ease((-Pitch-4.)/13.);
                const double CloudDeck=(506.+48.*FMath::Sin(7.*Dir.X+3.*Dir.Y)
                    +32.*FMath::Sin(11.*Dir.Y-4.*Dir.X))/FMath::Max(.065,-Dir.Z);
                P.Add(Dir*FMath::Lerp(Range,CloudDeck,Below));
                // Only the distant ridge and palace use these coordinates.
                // The sun and both atmospheric strata are evaluated in world rays.
                A.Emplace(.496+Yaw/147.,.576-Pitch/98.);
                B.Emplace(.5+BackYaw/244.,.535-Pitch/122.);
                Mix.Emplace(1.f-Ease((FMath::Abs(Yaw)-60.)/13.), Ease((FMath::Abs(Pitch)-38.)/22.));
                if (X>0 && Y>0)
                {
                    const int32 I=P.Num()-1;
                    Indices.Append({I-Lon-2,I-Lon-1,I-1,I-1,I-Lon-1,I});
                }
            }
        }
        Mesh->CreateMeshSection_LinearColor(0,P,Indices,{},A,B,Mix,{},{},{},false,false);
    }

    void MakeMist(UProceduralMeshComponent* Bank)
    {
        // Only the entry faces of these volumes are needed. The eye is in the
        // centre aisle, so no ray goes through more than one entry per bank.
        // The actual cloud shape, lighting and opacity live in T_GateCumulus.
        TArray<FVector> V;
        TArray<FVector2D> UV;
        TArray<int32> T;
        // One continuous volume per side. Its sloping roof is always below
        // the walkway, and its closest side is outboard of the stone coping.
        constexpr double A=178., B=2580., Lo=-400.;
        constexpr double NearTop=.05*A-9., FarTop=.05*B-9.;
        for (const double Side : {-1.,1.})
        {
            const double Inside=148.*Side, Outside=2370.*Side;
            auto Boundary=[&](FVector P,FVector Q,FVector R,FVector S)
            {
                const int32 J=V.Num();
                V.Append({P,Q,R,S});
                for (int32 K=0;K<4;++K)
                    UV.Emplace(0.,Side>0. ? 1. : 0.);
                T.Append({J,J+1,J+2,J,J+2,J+3});
            };
            Boundary({A,Inside,Lo},{A,Outside,Lo},{A,Outside,NearTop},{A,Inside,NearTop});
            Boundary({A,Inside,Lo},{B,Inside,Lo},{B,Inside,FarTop},{A,Inside,NearTop});
            Boundary({A,Inside,NearTop},{A,Outside,NearTop},{B,Outside,FarTop},{B,Inside,FarTop});
        }
        Bank->CreateMeshSection_LinearColor(0,V,T,{},UV,{},{},false,false);
        Bank->SetTranslucentSortPriority(1);
    }

    void MakeSpill(UProceduralMeshComponent* Mist)
    {
        // Entry face for a shallow, separate bank over the landing. Both eyes
        // integrate through 3D density down to the actual sill and first riser.
        const TArray<FVector> Top={{-173,-155,95},{206,-155,95},{206,155,95},{-173,155,95}};
        Mist->CreateMeshSection_LinearColor(0,Top,{0,2,1,0,3,2},{},{},{},{},false,false);
        Mist->SetTranslucentSortPriority(3);
    }

    #include "GateDust.inl"

    void MakeVeil(UProceduralMeshComponent* Mesh)
    {
        // Concave shell, world-locked. No access to the room's colour buffer.
        constexpr int32 N=20;
        TArray<FVector> V;
        TArray<FVector2D> UV;
        TArray<int32> I;
        for (int32 B=0;B<=N;++B) for (int32 A=0;A<=N;++A)
        {
            const double U=double(A)/N, W=double(B)/N;
            const double Y=2.*U-1., Z=2.*W-1.;
            // The crowned medallion reaches 47.3 cm in front of the gate.
            // Keep the whole veil on the room side of the relief, preserving
            // its original angular extent from the 3 m reveal position.
            const double Bend=FMath::Min(1.,Y*Y+Z*Z);
            const double Depth=53.+7.*Bend;
            const double Scale=(300.-Depth)/(300.-29.-16.*Bend);
            V.Emplace(-Depth,Y*227.*Scale,Z*281.*Scale);
            UV.Emplace(U,W);
            if (A<N && B<N)
            {
                const int32 K=B*(N+1)+A;
                I.Append({K,K+1,K+N+1,K+1,K+N+2,K+N+1});
            }
        }
        Mesh->CreateMeshSection_LinearColor(0,V,I,{},UV,{},{},false,false);
    }

    // Open about the two *outer* jambs. The imported meshes share a centre-seam origin.
    FTransform Hinge(float Sign, float Angle)
    {
        const FVector Axis(118.8*Sign,6.5,0);
        const FQuat Q=FRotator(0.,Sign*Angle,0.).Quaternion();
        return FTransform(Q,Axis-Q.RotateVector(Axis));
    }

    FLinearColor XYZ(const FVector& P) {return FLinearColor(P.X,P.Y,P.Z,1.f);}

    void Log(const char* Name)
    {
#if PLATFORM_ANDROID
        __android_log_print(ANDROID_LOG_INFO,"SunForgeGate","stage=%s",Name);
#else
        UE_LOG(LogTemp,Display,TEXT("SunForgeGate stage=%s"),ANSI_TO_TCHAR(Name));
#endif
    }
}

ASunForgeGatePreviewMode::ASunForgeGatePreviewMode()
{
    DefaultPawnClass = ASunForgeGatePreviewPawn::StaticClass();
}

ASunForgeGatePawn::ASunForgeGatePawn()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("TrackingOrigin")));
    UCameraComponent* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("View"));
    Camera->SetupAttachment(GetRootComponent());
    Camera->bLockToHmd = true;
    Camera->bUsePawnControlRotation = false;
    Camera->FieldOfView = 98.f;
    Sky=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Heaven"));
    Stairs=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("PilgrimPath"));
    Sparks=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Embers"));
    CloudSea=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("CloudSea"));
    GateFrame=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("BronzeFrame"));
    DoorMist=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("SillMist"));
    Dust=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("LintelDust"));
    Veil=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ArrivalFold"));
    Dust->SetTranslucentSortPriority(4);
    for (auto* Mesh : {Dust.Get(),Veil.Get(),Sky.Get(),Stairs.Get(),Sparks.Get(),CloudSea.Get(),GateFrame.Get(),DoorMist.Get()})
    {
        Mesh->SetupAttachment(GetRootComponent());
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCastShadow(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetVisibility(false);
    }
}

void ASunForgeGatePawn::BeginPlay()
{
    Super::BeginPlay();
    bHeadset=UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
    if (bHeadset)
        UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::Local);
}

void ASunForgeGatePreviewPawn::BeginPlay()
{
    Super::BeginPlay();
    if (PrepareGate(true)) StartGate();
}

void ASunForgeGatePawn::SpawnOpeningGate()
{
    // Match the inspection map without loading a second map or replacing the XR pawn.
    UClass* GateClass=LoadClass<AActor>(nullptr,TEXT("/Game/SunForgeVR/Scenes/Reality/Art/BP_Reality_Gate_01.BP_Reality_Gate_01_C"));
    UTextureCube* Fill=LoadObject<UTextureCube>(nullptr,TEXT("/Engine/MapTemplates/Sky/DaylightAmbientCubemap.DaylightAmbientCubemap"));
    if (!GateClass || !Fill) return;
    FActorSpawnParameters Params;
    Params.Owner=this;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Gate=GetWorld()->SpawnActor<AActor>(GateClass,GetActorLocation()+FVector(300.,0.,-196.),FRotator(0.,90.,0.),Params);
    if (!Gate) return;
    Gate->SetActorHiddenInGame(true);
    Gate->Tags.AddUnique(TEXT("SunForgeGate"));

    auto* Key=NewObject<UDirectionalLightComponent>(this);
    Key->SetMobility(EComponentMobility::Movable);
    Key->SetWorldRotation(FRotator(-28.,22.,0.));
    Key->SetCastShadows(false);
    Key->SetLightColor(FLinearColor(1.f,.82f,.60f));
    Key->SetIntensity(4.2f);
    Key->RegisterComponent();

    auto* SkyFill=NewObject<USkyLightComponent>(this);
    SkyFill->SetMobility(EComponentMobility::Movable);
    SkyFill->SourceType=SLS_SpecifiedCubemap;
    SkyFill->CubemapResolution=64;
    SkyFill->bLowerHemisphereIsBlack=false;
    SkyFill->SetRealTimeCapture(false);
    SkyFill->SetCubemap(Fill);
    SkyFill->SetIntensity(.72f);
    SkyFill->SetCastShadows(false);
    SkyFill->RegisterComponent();
}

bool ASunForgeGatePawn::PrepareGate(bool bPreview)
{
    bStandalone=bPreview;
#if !UE_BUILD_SHIPPING
#if WITH_EDITOR
    bProof = !bHeadset && FParse::Param(FCommandLine::Get(),TEXT("GateProof"));
    // Only the explicitly requested desktop viewport. No XR images are read.
    if (!bHeadset && FParse::Param(FCommandLine::Get(),TEXT("NoHMD")) &&
        FParse::Param(FCommandLine::Get(),TEXT("GateReel")))
    {
        ReelFrame=0;
        bInspect=FParse::Param(FCommandLine::Get(),TEXT("GateInspect"));
        bDetails=bInspect && FParse::Param(FCommandLine::Get(),TEXT("GateDetails"));
        bSunStudy=bInspect && !bDetails && FParse::Param(FCommandLine::Get(),TEXT("GateSunStudy"));
        IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/
            (bDetails ? TEXT("GateDetails") : bSunStudy ? TEXT("GateSunStudy") : TEXT("GateReel"))),true);
    }
#endif
    bAuto = !bHeadset && FParse::Param(FCommandLine::Get(),TEXT("GateAuto"));
#endif
    if (bStandalone)
    {
        for (TActorIterator<AActor> It(GetWorld()); It; ++It)
            if (It->ActorHasTag(TEXT("SunForgeGate"))) { Gate=*It; break; }
    }
    else SpawnOpeningGate();
    if (!Gate) {GatePassage::Log("no-gate"); return false;}
    Gate->SetActorHiddenInGame(true);
    TInlineComponentArray<UStaticMeshComponent*> Parts(Gate.Get());
    for (UStaticMeshComponent* Part : Parts)
    {
        if (Part->GetFName()==TEXT("GateRing")) Ring=Part;
        if (Part->GetFName()==TEXT("GateLeft")) Left=Part;
        if (Part->GetFName()==TEXT("GateRight")) Right=Part;
    }
    if (!Ring || !Left || !Right || Ring->GetAttachParent()!=Left.Get())
    {
        GatePassage::Log("invalid-assembly");
        return false;
    }
    // Build-Pico lists the dynamically loaded assets for each entry point.
    auto Material = [](const TCHAR* Name)
    {
        return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(
            TEXT("/Game/SunForgeVR/Scenes/Reality/Art/Materials/%s.%s"),Name,Name));
    };
    auto Audio = [](const TCHAR* Name)
    {
        return LoadObject<USoundWave>(nullptr,*FString::Printf(
            TEXT("/Game/SunForgeVR/Scenes/Reality/Audio/%s.%s"),Name,Name));
    };
    Slide=Audio(TEXT("SW_GateApproach"));
    Strike=Audio(TEXT("SW_GateKnock"));
    Swing=Audio(TEXT("SW_GateRumble"));
    Visitor=Audio(TEXT("SW_GateVisitor"));
    if (bStandalone)
    {
        Music=Audio(TEXT("SW_GateMusic"));
        Guide=Audio(TEXT("SW_GateGuide"));
    }
    Attenuation=NewObject<USoundAttenuation>(this);
    auto& Style=Attenuation->Attenuation;
    Style.bSpatialize=true;
    Style.bAttenuate=true;
    Style.AttenuationShapeExtents=FVector(245.,0.,0.);
    Style.FalloffDistance=1400.f;
    UMaterialInterface* Response = Material(TEXT("M_GateResponse"));
    UMaterialInterface* SkySource = Material(TEXT("M_GateDawn"));
    UMaterialInterface* StepsSource = Material(TEXT("M_GateStone"));
    UMaterialInterface* FrameSource = Material(TEXT("M_GateFrame"));
    UMaterialInterface* Light = Material(TEXT("M_GateEmber"));
    UMaterialInterface* CloudSource = Material(TEXT("M_GateCloud"));
    UMaterialInterface* SpillSource = Material(TEXT("M_GateSpill"));
    UMaterialInterface* DustSource = Material(TEXT("M_GateDust"));
    UMaterialInterface* VeilSource = Material(TEXT("M_GateVeil"));
    if (!DustSource || !VeilSource || !CloudSource || !SpillSource || !Response || !SkySource || !StepsSource || !FrameSource || !Light) {GatePassage::Log("missing-asset"); return false;}
    DoorMat=UMaterialInstanceDynamic::Create(Response,this);
    RingMat=UMaterialInstanceDynamic::Create(Response,this);
    Ring->SetMaterial(0,RingMat);
    Left->SetMaterial(0,DoorMat);
    Right->SetMaterial(0,DoorMat);
    SkyMat=UMaterialInstanceDynamic::Create(SkySource,this);
    StepMat=UMaterialInstanceDynamic::Create(StepsSource,this);
    Sky->SetMaterial(0,SkyMat);
    Stairs->SetMaterial(0,StepMat);
    Sparks->SetMaterial(0,Light);
    CloudMat=UMaterialInstanceDynamic::Create(CloudSource,this);
    CloudSea->SetMaterial(0,CloudMat);
    GatePassage::MakeMist(CloudSea);
    // The frame must remain visible outside the aperture even during MR.
    FrameMat=UMaterialInstanceDynamic::Create(FrameSource,this);
    GateFrame->SetMaterial(0,FrameMat);
    Dust->SetMaterial(0,DustSource);
    VeilMat=UMaterialInstanceDynamic::Create(VeilSource,this);
    Veil->SetMaterial(0,VeilMat);
    GatePassage::MakeVeil(Veil);
    SunForgeGate::BuildFrame(GateFrame);
    SpillMat=UMaterialInstanceDynamic::Create(SpillSource,this);
    DoorMist->SetMaterial(0,SpillMat);
    GatePassage::MakeSpill(DoorMist);
    GatePassage::MakeSky(Sky);
    auto Sculpture=[](const TCHAR* Name)
    {
        return LoadObject<UStaticMesh>(nullptr,*FString::Printf(
            TEXT("/Game/SunForgeVR/Scenes/Reality/Art/Meshes/%s.%s"),Name,Name));
    };
    // Select a complete set. The older separate dragons require the stone
    // shader and procedural shafts, whereas the new columns own their UVs.
    UStaticMesh* NearMesh=Sculpture(TEXT("SM_GateDragonColumn"));
    UStaticMesh* FarMesh=Sculpture(TEXT("SM_GateDragonColumn_Far"));
    UMaterialInterface* ColumnSource=Material(TEXT("M_GateDragonColumn"));
    ColumnMat=NearMesh && FarMesh && ColumnSource
        ? UMaterialInstanceDynamic::Create(ColumnSource,this) : nullptr;
    if (!ColumnMat)
    {
        GatePassage::Log("column-fallback");
        NearMesh=Sculpture(TEXT("SM_GateDragon"));
        FarMesh=Sculpture(TEXT("SM_GateDragon_Far"));
        if (!NearMesh || !FarMesh) GatePassage::Log("missing-dragon");
    }
    else
    {
        GatePassage::Log("dragon-columns");
    }
    SunForgeGate::BuildSteps(Stairs,NearMesh,FarMesh,ColumnMat.Get());
    return true;
}

void ASunForgeGatePawn::StartGate()
{
    bGateRunning=true;
    if (bStandalone)
    {
        Enter(EStage::Calibrate);
        return;
    }
    // Passthrough is already presenting. Keep the same tracking space and
    // restore the two eye projections without warming up or clearing the room.
#if PLATFORM_ANDROID
    SunForgeXR::Request(SunForgeXR::ERequest::Projection);
#endif
    PoseDoors(0.f);
    Enter(EStage::Establish);
}

FTransform ASunForgeGatePawn::HeadPose() const
{
    if (!bHeadset) return GetActorTransform();
    FRotator Look;
    FVector Eyes;
    UHeadMountedDisplayFunctionLibrary::GetOrientationAndPosition(Look,Eyes);
    return FTransform(Look,Eyes)*UHeadMountedDisplayFunctionLibrary::GetTrackingToWorldTransform(GetWorld());
}

FVector ASunForgeGatePawn::RingPoint() const
{
    return Ring->GetComponentTransform().TransformPosition(GatePassage::GripOffset);
}

void ASunForgeGatePawn::PoseDoors(float Angle)
{
    DoorAngle=Angle;
    Left->SetRelativeTransform(GatePassage::Hinge(-1.f,Angle));
    Right->SetRelativeTransform(GatePassage::Hinge(1.f,Angle));
}

void ASunForgeGatePawn::Sound(USoundWave* Cue, float Gain,const FVector& At)
{
    if (Cue) UGameplayStatics::PlaySoundAtLocation(this,Cue,At,Gain,1.f,0.f,Attenuation);
}

void ASunForgeGatePawn::SetArrival(float Form)
{
    for (UMaterialInstanceDynamic* Part : {DoorMat.Get(),RingMat.Get(),FrameMat.Get(),VeilMat.Get()})
        Part->SetScalarParameterValue(TEXT("Form"),Form);
    const bool bBronze=Form>.088f;
    GateFrame->SetVisibility(bBronze);
    Gate->SetActorHiddenInGame(!bBronze);
    Veil->SetVisibility(Form>0.f && Form<.94f);
}

void ASunForgeGatePawn::ShowPassage(float Spread,float Gleam)
{
    using namespace GatePassage;
    const FLinearColor Dawn(FMath::Clamp((OpenTime-SunriseDelay)/SunriseSeconds,0.f,1.f),
        FMath::Clamp((OpenTime-SunsetStart)/ExtinguishSeconds,0.f,1.f),
        OpenTime+float(SolarSeed & 65535)*(64.f/65536.f),1.f);
    if (OpenTime < SunsetStart+ExtinguishSeconds*.56f)
        UpdateProminences(*SkyMat.Get(),SolarSeed,OpenTime,SolarAngles);
    for (UMaterialInstanceDynamic* Part : {SkyMat.Get(),StepMat.Get(),CloudMat.Get(),SpillMat.Get(),
                                             FrameMat.Get(),DoorMat.Get(),RingMat.Get()})
        Part->SetVectorParameterValue(TEXT("Dawn"),Dawn);
    const FLinearColor Params(Spread,Gleam,Clock,1.f);
    SkyMat->SetVectorParameterValue(TEXT("Passage"),Params);
    StepMat->SetVectorParameterValue(TEXT("Passage"),Params);
    if (ColumnMat)
    {
        ColumnMat->SetVectorParameterValue(TEXT("Dawn"),Dawn);
        ColumnMat->SetVectorParameterValue(TEXT("Passage"),Params);
    }
    CloudMat->SetVectorParameterValue(TEXT("Passage"),Params);
    const bool bSpilling=OpenTime>1.74f && OpenTime<10.f;
    if (DoorMist->IsVisible()!=bSpilling) DoorMist->SetVisibility(bSpilling);
    if (bSpilling)
    {
        const float R=FMath::DegreesToRadians(DoorAngle);
        SpillMat->SetVectorParameterValue(TEXT("Passage"),FLinearColor(FMath::Sin(R),FMath::Cos(R),OpenTime,1.f));
    }
}

void ASunForgeGatePawn::Enter(EStage Next)
{
    using namespace GatePassage;
    Stage=Next;
    Age=0.f;
    switch (Stage)
    {
    case EStage::Calibrate:
        Log("calibrate");
#if WITH_EDITOR
        ProofTime=0.f;
#endif
        Holding=INDEX_NONE;
        Hover=LiftAngle=LostTime=ReplayHold=ApproachTime=0.f;
        OpenTime=0.f;
        if (IsValid(ScorePlaying)) ScorePlaying->Stop();
        if (IsValid(GuidePlaying)) GuidePlaying->Stop();
        bVisitorPlayed=bGuidePlayed=false;
        Veil->SetVisibility(false);
        Dust->SetVisibility(false);
        DoorMist->SetVisibility(false);
        Hands[0]=Hands[1]=FGrip();
        Gate->SetActorHiddenInGame(true);
        Ring->SetRelativeRotation(FRotator::ZeroRotator);
        PoseDoors(0.f);
        CloudSea->SetVisibility(false);
        GateFrame->SetVisibility(false);
        Sky->SetVisibility(false);
        Stairs->SetVisibility(false,true);
        Sparks->SetVisibility(false);
#if PLATFORM_ANDROID
        SunForgeXR::Request(SunForgeXR::ERequest::Warmup);
#endif
        break;
    case EStage::Establish:
        Log("establish");
        // A replay starts in the same room light as the first closed door.
        for (UMaterialInstanceDynamic* Part : {FrameMat.Get(),DoorMat.Get(),RingMat.Get()})
            Part->SetVectorParameterValue(TEXT("Dawn"),FLinearColor::Black);
        Anchor=HeadPose().GetLocation();
        FarGate=Anchor+FVector(300.,0.,-196.);
        NearGate=Anchor+FVector(bHeadset ? 70. : 77.,12.,-137.);
        Gate->SetActorLocation(FarGate);
        GateFrame->SetWorldLocation(FarGate);
        Veil->SetWorldLocation(FarGate+FVector(0.,0.,195.));
        for (UMaterialInstanceDynamic* Part : {DoorMat.Get(),RingMat.Get(),FrameMat.Get()})
            Part->SetVectorParameterValue(TEXT("Arrival"),XYZ(Veil->GetComponentLocation()));
        SetArrival(0.f);
        if (Music) ScorePlaying=UGameplayStatics::SpawnSound2D(this,Music,.34f);
        break;
    case EStage::Approach:
        Log("approach");
        SetArrival(1.f);
        Sound(Slide,.27f,FarGate+FVector(0.,0.,136.));
        break;
    case EStage::Offer:
        Log("reach");
        Gate->SetActorLocation(NearGate);
        GateFrame->SetWorldLocation(NearGate);
        LiftAngle=0.f;
        Holding=INDEX_NONE;
        LostTime=0.f;
        Hands[0].bArmed=Hands[1].bArmed=false;
        break;
    case EStage::Lift:
        Log("lift");
        LostTime=0.f;
        break;
    case EStage::Drop:
        Log("drop");
        DropFrom=FMath::Max(10.f,LiftAngle);
        break;
    case EStage::Resonance:
    {
        Log("knock");
        SolarSeed=int32(FPlatformTime::Cycles() & 0x7fffffffu);
#if WITH_EDITOR
        FParse::Value(FCommandLine::Get(),TEXT("GateSunSeed="),SolarSeed);
        UE_LOG(LogTemp,Display,TEXT("Gate sunrise seed=%d"),SolarSeed);
#endif
        GatePassage::PlanProminences(SolarAngles,SolarSeed);
        Sound(Strike,.86f,RingPoint());
        // Keep the sky far away, but use the real position of each eye for the aperture.
        Sky->SetWorldLocation(Anchor);
        Stairs->SetWorldLocation(NearGate);
        CloudSea->SetWorldLocation(NearGate);
        DoorMist->SetWorldLocation(NearGate);
        Dust->SetWorldLocation(NearGate);
        const FLinearColor Centre=XYZ(NearGate+FVector(-6.5,0.,172.));
        for (UMaterialInstanceDynamic* Part : {SkyMat.Get(),StepMat.Get(),CloudMat.Get(),SpillMat.Get(),
                                             FrameMat.Get(),DoorMat.Get(),RingMat.Get()})
            Part->SetVectorParameterValue(TEXT("PortalCentre"),Centre);
        if (ColumnMat) ColumnMat->SetVectorParameterValue(TEXT("PortalCentre"),Centre);
        // Pre-position behind closed leaves, but don't rasterise the portal
        // during the close-up. Even occluded masked surfaces cost on mobile.
        ShowPassage(0.f,.95f);
        break;
    }
    case EStage::Open:
        Log("open");
        Sky->SetVisibility(true);
        Stairs->SetVisibility(true,true);
        CloudSea->SetVisibility(true);
        Sound(Swing,.74f,NearGate+FVector(0.,0.,143.));
        break;
    case EStage::Threshold:
        PoseDoors(86.f);
        Log("threshold");
        break;
    case EStage::Cross:
        Log("cross");
        break;
    case EStage::Heaven:
        ShowPassage(1.f,0.f);
        Dust->SetVisibility(false);
        Log("heaven");
        break;
    }
}

void ASunForgeGatePawn::ReadHands()
{
    IModularFeatures& Features=IModularFeatures::Get();
    const FName Key=IHandTracker::GetModularFeatureName();
    const IHandTracker* Tracker=Features.IsModularFeatureAvailable(Key)
        ? &Features.GetModularFeature<IHandTracker>(Key) : nullptr;
    constexpr int32 Thumb=int32(EHandKeypoint::ThumbTip);
    constexpr int32 Finger=int32(EHandKeypoint::IndexTip);
    for (int32 I=0; I<2; ++I)
    {
        FGrip& Hand=Hands[I];
        bool bTracked=false;
        const EControllerHand Side=I==0 ? EControllerHand::Left : EControllerHand::Right;
        auto TipOK = [&](int32 K)
        {
            if (!Positions.IsValidIndex(K) || Positions[K].ContainsNaN() || Positions[K-1].ContainsNaN()) return false;
            const double Bone=FVector::Distance(Positions[K],Positions[K-1]);
            return Bone>.05 && Bone<12.;
        };
        if (!Tracker || !Tracker->IsHandTrackingStateValid() ||
            !Tracker->GetAllKeypointStates(Side,Positions,Rotations,Radii,bTracked) ||
            !bTracked || !TipOK(Thumb) || !TipOK(Finger))
        {
            // An optical dropout is not a release.
            Hand=FGrip();
            continue;
        }
        Hand.Track((Positions[Thumb]+Positions[Finger])*.5,FVector::Distance(Positions[Thumb],Positions[Finger]));
    }
}

void ASunForgeGatePawn::UpdateHands(float Dt,bool bKeyboard)
{
    if (bHeadset) ReadHands();
#if WITH_EDITOR
    // Run with -GateProof in the editor game window. In order: miss, grip,
    // lost tracking, a fresh open hand, deliberate grip, then release.
    if (bProof)
    {
        ProofTime+=Dt;
        FGrip& Test=Hands[0];
        if (ProofTime<.5f)
            Test.Track(RingPoint()+FVector(0.,49.,0.), ProofTime<.22f ? 6. : 2.);
        else if (ProofTime<1.12f)
            Test.Track(RingPoint(),ProofTime<.74f ? 5. : 1.8);
        else if (ProofTime<1.95f)
            Test=FGrip();
        else
            Test.Track(RingPoint(),ProofTime<2.4f || ProofTime>3.1f ? 6. : 1.8);
    }
#endif
    if (Stage==EStage::Offer)
    {
        float Proximity=0.f;
        for (int32 I=0; I<2; ++I)
        {
            const FGrip& G=Hands[I];
            if (!G.bValid) continue;
            // Depth tolerance includes a shorter seated reach. Pinches elsewhere do nothing.
            const FVector Delta=G.Point-RingPoint();
            const double D=(FVector(Delta.X+6.,Delta.Y,Delta.Z-6.) / FVector(23.,18.5,20.)).Size();
            Proximity=FMath::Max(Proximity,FMath::Clamp(float(1.6-D),0.f,1.f));
            if (G.bClosed && D<1.)
            {
                Holding=I;
                GripStart=G.Point;
                Enter(EStage::Lift);
                break;
            }
        }
        Hover=FMath::FInterpTo(Hover,Proximity,Dt,11.f);
        if (!bHeadset && Stage==EStage::Offer && (bKeyboard || (bAuto && Age>=1.55f))) Enter(EStage::Lift);
    }
    if (Stage!=EStage::Lift) return;
    float Pull=0.f;
    if (Holding!=INDEX_NONE)
    {
        const FGrip& Hand=Hands[Holding];
        if (!Hand.bValid)
        {
            LostTime+=Dt;
            if (LostTime>.55f) Enter(EStage::Offer);
            return;
        }
        LostTime=0.f;
        Pull=FMath::Clamp(float((GripStart.X-Hand.Point.X)*1.35+(Hand.Point.Z-GripStart.Z)*.8),0.f,21.f);
    }
    const float Target=15.f*GatePassage::Ease(Age/.26f)+Pull;
    LiftAngle=FMath::FInterpTo(LiftAngle,Target,Dt,16.f);
    if (Holding==INDEX_NONE ? Age>.62f : (Hands[Holding].bReleased && Age>.14f)) Enter(EStage::Drop);
}

void ASunForgeGatePawn::UpdateSparks()
{
    // A single small world-space mesh. The two closest motes indicate the tracked
    // pinch centres over opaque bronze; no skeleton, camera overlay or room scan.
    using namespace GatePassage;
    const bool bActive=Stage>=EStage::Approach && Stage<EStage::Heaven && OpenTime<1.36f;
    Sparks->SetVisibility(bActive);
    if (!bActive) return;
    constexpr int32 Count=76;
    TArray<FVector> V;
    TArray<FLinearColor> Colours;
    TArray<int32> Faces;
    const bool bCreate=Sparks->GetNumSections()==0;
    V.Reserve(4*Count);
    Colours.Reserve(4*Count);
    const FVector Mid=Gate->GetActorLocation();
    const FVector Origin=Sparks->GetComponentLocation();
    const FVector Grip=RingPoint();
    for (int32 I=0; I<Count; ++I)
    {
        FVector P=Grip;
        double R=0.;
        FLinearColor Hue(1.f,.62f,.14f);
        const double Fraction=FMath::Frac(I*.61803398875);
        const double Phase=FMath::Frac(I*.11369+Clock*(.125+Fraction*.22));
        const double Intensity=FMath::Square(FMath::Sin(Phase*PI));
        if (I<2)
        {
            const FGrip& Hand=Hands[I];
            if ((Stage==EStage::Offer || Stage==EStage::Lift) && Hand.bValid &&
                FVector::Dist(Hand.Point,Grip)<39.)
            {
                P=Hand.Point;
                P.X=FMath::Min(P.X,Grip.X-3.);
                R=Hand.bClosed ? .82 : .63;
                Hue=FLinearColor(1.f,.91f,.53f);
            }
        }
        else if (Stage==EStage::Approach)
        {
            const double Side=I%2 ? 1. : -1.;
            const double Ripple=FMath::Sin(Phase*10.+Clock*2.);
            P=Mid+FVector(-8.-8.*Ripple,Side*(120.+11.*Fraction+6.*Ripple),Phase*344.);
            R=.44*Intensity*FMath::Sin(PI*ApproachTime/TravelSeconds);
        }
        else if (Stage==EStage::Offer || Stage==EStage::Lift || Stage==EStage::Drop)
        {
            if (I<19)
            {
                const double Theta=Fraction*6.283185+Clock*.6;
                P=Grip+FVector(-4.-3.*Fraction,FMath::Sin(Theta)*(14.+Phase*3.),12.+FMath::Cos(Theta)*(14.+Phase*3.));
                R=(.085+.115*Hover)*Intensity;
            }
        }
        else
        {
            const double Lift=FMath::Sin(Phase*5.+I);
            const double Side=I%2 ? 1. : -1.;
            const float Spread=Stage==EStage::Resonance ? Ease(Age/1.15f)*8.f :
                Stage==EStage::Open ? 8.f+Ease(Age/OpeningSeconds)*89.f : 97.f;
            P=Mid+FVector(-10.+36.*Fraction,Side*(Fraction*Spread+Lift*4.),20.+Phase*250.);
            R=(.06+.112*Fraction)*Intensity;
            if (Stage>=EStage::Open) R*=1.-Ease(OpenTime/1.36f);
            if (Stage==EStage::Cross) R*=1.-Ease(Age/CrossingSeconds);
            Hue=FLinearColor(1.f,.87f,.42f);
        }
        P-=Origin;
        V.Append({P+FVector(0,0,1.48*R),P+FVector(0,R,0),P-FVector(0,0,1.48*R),P-FVector(0,R,0)});
        Colours.Append({Hue,Hue,Hue,Hue});
        const int32 J=4*I;
        if (bCreate) Faces.Append({J,J+1,J+2,J,J+2,J+3});
    }
    if (bCreate) Sparks->CreateMeshSection_LinearColor(0,V,Faces,{},{},Colours,{},false,false);
    else Sparks->UpdateMeshSection_LinearColor(0,V,{},{},Colours,{},false);
}

void ASunForgeGatePawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bGateRunning) return;
    using namespace GatePassage;
    float Dt=FMath::Min(DeltaSeconds,.05f);
#if WITH_EDITOR
    if (bExitReview)
    {
        bExitReview=false;
        UKismetSystemLibrary::QuitGame(this,Cast<APlayerController>(GetController()),EQuitPreference::Quit,false);
        return;
    }
    if (ReelFrame>=0 && Stage>=(bInspect ? EStage::Establish : EStage::Lift) && (Stage<=EStage::Cross || bInspect))
    {
        Dt=1.f/24.f;
        bool bCapture=!bDetails;
        // Desktop review only. Move the camera component independently of the
        // world anchor, so leaning exercises exactly the same aperture as in XR.
        if (bInspect)
        {
            if (Stage==EStage::Lift && ReelLift<0) ReelLift=ReelFrame;
            const int32 Offset=ReelLift<0 ? -1 : ReelFrame-ReelLift;
            const auto Pan=[&](float Start,float End) { return Ease((Offset-Start)/(End-Start)); };
            const float TravelStart=Guide ? GuideStart+13.9f : FoldStart+FoldDuration+.75f;
            const double Wide=1.-Ease((ReelFrame-TravelStart*24.f)/102.f);
            const double Dip=Pan(-1,14)-Pan(41,79);
            const double Lean=Pan(81,110)-Pan(113,145);
            if (UCameraComponent* Review=FindComponentByClass<UCameraComponent>())
            {
                // Opt-in desktop check for off-axis light. Look away and back
                // while the sun clears the hall. Never move the XR camera.
                static const bool bCheckGlare=FParse::Param(FCommandLine::Get(),TEXT("GateLook"));
                const double LookAside=bCheckGlare ? 10.*(Pan(163,221)-Pan(236,311)) : 0.;
                Review->SetRelativeLocationAndRotation(
                    FVector(6.+Dip*6.-6.*Wide,6.*Lean,-4.*Dip),
                    FRotator(-2.5*Wide-13.*Dip+7.*Pan(90,170),-6.*Dip+4.*Lean+LookAside,0.));
                if (bDetails)
                {
                    // Fixed optics for inspecting the casting and sightlines.
                    // Nothing here changes the pawn or an XR view.
                    auto Detail=[&](int32 First,FVector Eye,FRotator Look,float Fov)
                    {
                        const int32 Frame=ReelLift<0 ? ReelFrame : Offset;
                        if (Frame>=First && Frame<First+6)
                        {
                            Review->SetRelativeLocationAndRotation(Eye,Look);
                            Review->SetFieldOfView(Fov);
                            bCapture=Frame==First+4;
                        }
                    };
                    if (ReelLift<0)
                    {
                        Detail(310,FVector(0,0,134),FRotator(9.,0.,0.),76.f);
                        Detail(320,FVector(84,-76,158),FRotator(6.,23.,0.),39.f);
                        Detail(330,FVector(96,65,0),FRotator(0.,27.,0.),42.f);
                        Detail(340,FVector(0,0,0),FRotator(1.6,0.,0.),98.f);
                        Detail(350,FVector(60,104,-117),FRotator(-9.,14.,0.),46.f);
                    }
                    else
                    {
                        Detail(217,FVector(0.,17.,0.),FRotator(-4.,61.,0.),67.f);
                        Detail(458,FVector(0.,0.,0.),FRotator(5.,26.,0.),39.f);
                        Detail(468,FVector(0.,0.,0.),FRotator(-4.,-18.,0.),32.f);
                        Detail(478,FVector(0.,0.,0.),FRotator(.6,0.,0.),64.f);
                        Detail(488,FVector(6.,0.,0.),FRotator(0.,0.,0.),98.f);
                        // Right near column: inspect the coil, then the profile and face.
                        const FVector Head(431.,191.,163.);
                        const FVector FullEye(193.,61.,52.);
                        const FVector SideEye(232.,98.,144.);
                        const FVector FaceEye(362.,6.,152.);
                        Detail(498,FullEye,(FVector(455.,236.,57.)-FullEye).Rotation(),81.f);
                        Detail(508,SideEye,(Head-SideEye).Rotation(),54.f);
                        Detail(518,FaceEye,(Head-FaceEye).Rotation(),50.f);
                        const FVector WholeEye(209.,12.,69.5);
                        Detail(528,WholeEye,(FVector(455.,236.,69.5)-WholeEye).Rotation(),101.f);
                    }
                }
            }
        }
        if(bCapture && (!bSunStudy || (ReelLift>=0 && ReelFrame-ReelLift>=150)))
        {
            const FString FramePath=FPaths::ProjectSavedDir()/
                (bDetails ? TEXT("GateDetails") : bSunStudy ? TEXT("GateSunStudy") : TEXT("GateReel"))/
                FString::Printf(TEXT("SunForge-%04d.png"),ReelFrame);
            FScreenshotRequest::RequestScreenshot(FramePath,false,false,false,FIntRect(),true);
        }
        ++ReelFrame;
        constexpr int32 InspectFrames=65+int32((SkyEnd+2.1f)*24.f+.5f);
        if (bInspect ? (ReelLift>=0 && ReelFrame>=ReelLift+InspectFrames) : ReelFrame>=324)
        {
            UE_LOG(LogTemp,Display,TEXT("Gate reel finished frames=%d lift=%d"),ReelFrame,ReelLift);
            ReelFrame=INDEX_NONE;
            bExitReview=FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
                FParse::Param(FCommandLine::Get(),TEXT("GateExitOnFinish"));
        }
    }
#endif
    const APlayerController* PC=Cast<APlayerController>(GetController());
    const bool bSpace=PC && PC->WasInputKeyJustPressed(EKeys::SpaceBar);
    if (bStandalone && PC && PC->WasInputKeyJustPressed(EKeys::R)) Enter(EStage::Calibrate);
#if PLATFORM_ANDROID
    const SunForgeXR::EStatus Status=SunForgeXR::Status();
    if (Stage==EStage::Calibrate && Status==SunForgeXR::EStatus::Ready)
        SunForgeXR::Request(SunForgeXR::ERequest::Projection);
    SampleTime+=DeltaSeconds;
    ++Samples;
    if (SampleTime>=4.f)
    {
        __android_log_print(ANDROID_LOG_INFO,"SunForgeGate","mr=%d stage=%d gameHz=%.1f",
            int32(Status==SunForgeXR::EStatus::Presenting),int32(Stage),Samples/SampleTime);
        SampleTime=0.f;
        Samples=0;
    }
    if (Stage!=EStage::Heaven && Status!=SunForgeXR::EStatus::Presenting) return;
#endif
    if (bHeadset && !UHeadMountedDisplayFunctionLibrary::HasValidTrackingPosition()) return;
    Clock+=Dt;
    Age+=Dt;
    if(Stage>=EStage::Open) OpenTime=FMath::Min(OpenTime+Dt,SkyEnd+.1f);
    if(Stage>=EStage::Open && Stage<=EStage::Cross && (OpenTime<9.3f || Dust->IsVisible()))
        UpdateDust(Dust,OpenTime,DoorAngle,HeadPose().GetLocation()-NearGate);
    float Illumination=0.f, EchoTime=-1.f, Seam=0.f;
    switch (Stage)
    {
    case EStage::Calibrate:
        if (Age>=.45f) Enter(EStage::Establish);
        break;
    case EStage::Establish:
        if (!bVisitorPlayed && Age>=FirstKnock)
        {
            bVisitorPlayed=true;
            Sound(Visitor,.91f,FarGate+FVector(0.,0.,171.));
            Log("visitor");
        }
        if (Age>FoldStart && Age<FoldStart+FoldDuration+.06f)
            SetArrival(FMath::Min(1.f,(Age-FoldStart)/FoldDuration));
        if (Guide && !bGuidePlayed && Age>=GuideStart)
        {
            bGuidePlayed=true;
            GuidePlaying=UGameplayStatics::SpawnSoundAtLocation(this,Guide,FarGate+FVector(0.,0.,182.),
                FRotator::ZeroRotator,.94f,1.f,0.f,Attenuation);
            Log("guide");
        }
        // Only the voiced audition has a narration hold.
        if (Age >= (Guide ? GuideStart+13.9f : FoldStart+FoldDuration+.75f) || bSpace)
            Enter(EStage::Approach);
        break;
    case EStage::Approach:
    {
        // Do not drive the camera. Pause travel if the player has already
        // leaned into the contact zone; the resting gate is always world-locked.
        const float T=FMath::Min(TravelSeconds,ApproachTime+Dt);
        const FVector Next=FMath::Lerp(FarGate,NearGate,double(Ease(T/TravelSeconds)));
        if (!bHeadset || Next.X-HeadPose().GetLocation().X>49.)
        {
            ApproachTime=T;
            Gate->SetActorLocation(Next);
            GateFrame->SetWorldLocation(Next);
        }
        if (ApproachTime>=TravelSeconds) Enter(EStage::Offer);
        break;
    }
    case EStage::Offer:
    case EStage::Lift:
        UpdateHands(Dt,bSpace);
        Illumination=Stage==EStage::Lift ? 1.f :
            (.21f+.16f*FMath::Sin(Clock*3.2f)+Hover*.6f)*Ease(Age/.5f);
        break;
    case EStage::Drop:
        LiftAngle=DropFrom*(1.f-FMath::Square(FMath::Min(Age/.205f,1.f)));
        Illumination=.95f;
        if (Age>=.205f) Enter(EStage::Resonance);
        break;
    case EStage::Resonance:
        LiftAngle=FMath::Abs(6.f*FMath::Sin(Age*26.f))*FMath::Exp(-Age*8.f);
        Illumination=1.f-Ease(Age/.92f);
        EchoTime=Age*(1.f/1.58f);
        Seam=Ease((Age-.74f)/.95f);
        if (Age>=1.90f) Enter(EStage::Open);
        break;
    case EStage::Open:
    {
        LiftAngle=0.f;
        const float A=Ease((Age-.18f)/5.17f);
        PoseDoors(86.f*A);
        ShowPassage(0.f,.95f*(1.f-Ease(Age/2.68f)));
        Seam=1.f-Ease(Age/2.45f);
        if (Age>=OpeningSeconds) Enter(EStage::Threshold);
        break;
    }
    case EStage::Threshold:
        ShowPassage(0.f,0.f);
        if (Age>=4.6f || bSpace) Enter(EStage::Cross);
        break;
    case EStage::Cross:
    {
        const float A=Ease(Age/CrossingSeconds);
        ShowPassage(A,0.f);
        if (Age>=CrossingSeconds) Enter(EStage::Heaven);
        break;
    }
    case EStage::Heaven:
        ShowPassage(1.f,0.f);
#if PLATFORM_ANDROID
        if (Age>=.35f && Status==SunForgeXR::EStatus::Presenting)
            SunForgeXR::Request(SunForgeXR::ERequest::Off);
#endif
        if (!bStandalone) return;
        if (bHeadset)
        {
            ReadHands();
            ReplayHold=Hands[0].bClosed && Hands[1].bClosed ? ReplayHold+Dt : 0.f;
        }
        if (ReplayHold>=1.5f || bSpace) Enter(EStage::Calibrate);
        return;
    }
    Ring->SetRelativeRotation(FRotator(0.,0.,-LiftAngle));
    // Relative to the static latch so the flash never follows a swinging door.
    const FLinearColor Origin=XYZ(Gate->GetActorLocation()+FVector(-6.566,-19.,107.866));
    DoorMat->SetVectorParameterValue(TEXT("Knocker"),Origin);
    DoorMat->SetVectorParameterValue(TEXT("Response"),FLinearColor(0,EchoTime,Seam,1));
    RingMat->SetVectorParameterValue(TEXT("Knocker"),Origin);
    RingMat->SetVectorParameterValue(TEXT("Response"),FLinearColor(Illumination,-500.f,0,1));
    UpdateSparks();
}

void ASunForgeGatePawn::EndPlay(const EEndPlayReason::Type Reason)
{
#if PLATFORM_ANDROID
    SunForgeXR::Request(SunForgeXR::ERequest::Off);
#endif
    if (IsValid(ScorePlaying)) ScorePlaying->Stop();
    if (IsValid(GuidePlaying)) GuidePlaying->Stop();
    if (!bStandalone && IsValid(Gate)) Gate->Destroy();
    Super::EndPlay(Reason);
}
