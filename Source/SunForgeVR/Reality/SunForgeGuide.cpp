#include "SunForgeGuide.h"

#include "Async/Async.h"
#include "Components/AudioComponent.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHITypes.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

namespace GateGuide
{
    // First clip is triggered at the door. All later cues use the start
    // of the actual opening, independent of how long the player waited.
    constexpr float Cues[] = {0.f, 5.50f, 8.05f, 12.50f, 21.80f, 25.82f, 34.55f};
    constexpr int32 Rate = 24;
    constexpr double InviteDepth = 150.;
    constexpr double InviteUp = -231.;
    constexpr int32 Width = 960, Height = 448;
    struct FStrip { int32 W, H; double Right, Up; };
    // Offsets in design pixels from the fixed, level gaze at the gate.
    constexpr FStrip Strips[] = {{640,160,0.,-155.}, {416,384,251.,302.}, {960,448,0.,18.}};

    uint32 Word(const TArray<uint8>& Bytes, int32 Offset)
    {
        uint32 Value;
        FMemory::Memcpy(&Value, Bytes.GetData()+Offset, 4);
        return INTEL_ORDER32(Value);
    }

    bool Load(int32 Index, TArray<uint8>& Bytes)
    {
        const FString Path=FPaths::ProjectContentDir()/FString::Printf(
            TEXT("SunForgeVR/Scenes/Reality/UI/Guide/Guide%02d.sfg"),Index+1);
        if (!FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()<24 ||
            Word(Bytes,0)!=0x31474653 || Word(Bytes,4)!=Rate) return false;
        const uint32 Count=Word(Bytes,8);
        if (!Count || Count>Rate*60 || uint32(Bytes.Num())<12*(Count+1)) return false;
        for (uint32 I=12; I<=Count*12; I+=12)
        {
            if (Word(Bytes,I)>=UE_ARRAY_COUNT(Strips) || Word(Bytes,I+4)<12*(Count+1) ||
                uint64(Word(Bytes,I+4))+Word(Bytes,I+8)>uint64(Bytes.Num())) return false;
        }
        return true;
    }

    // Same eight swatches as the offline artist tool. Decode on the worker.
    FColor Swatch(uint8 Code)
    {
        static const FColor Palette[] = {
            {12,9,13},{62,40,28},{131,85,50},{198,143,76},
            {255,164,64},{255,208,130},{255,231,181},{255,248,220}};
        FColor C=Palette[Code>>5];
        const int32 Alpha=Code & 31;
        C.A=(Alpha*Alpha*255+480)/961;
        return C;
    }
}

// Only this value and the read-only clip ever cross the thread boundary.
// Replaying or leaving a level drops the future without retaining the pawn.
struct FGuideFrame
{
    int32 Number = -1;
    int32 Layout = INDEX_NONE;
    TArray<uint8> Indices;
    TArray<uint8> Pixels;

    bool Decode(const TArray<uint8>& Bytes, int32 Target)
    {
        using namespace GateGuide;
        TArray<uint8> Delta;
        while (Number<Target)
        {
            const int32 At=12*(++Number+1);
            const int32 Kind=Word(Bytes,At);
            const int32 Size=Word(Bytes,At+8);
            if (Layout!=Kind)
            {
                Layout=Kind;
                Indices.Init(0,Strips[Kind].W*Strips[Kind].H);
            }
            if (!Size) continue;
            Delta.SetNumUninitialized(Indices.Num());
            if (!FCompression::UncompressMemory(NAME_Zlib,Delta.GetData(),Delta.Num(),
                Bytes.GetData()+Word(Bytes,At+4),Size)) return false;
            for (int32 I=0; I<Indices.Num(); ++I) Indices[I]^=Delta[I];
        }
        Pixels.SetNumUninitialized(Indices.Num()*4);
        FColor* Out=reinterpret_cast<FColor*>(Pixels.GetData());
        for (int32 I=0; I<Indices.Num(); ++I) Out[I]=Swatch(Indices[I]);
        return true;
    }
};

USunForgeGuide::USunForgeGuide(const FObjectInitializer& Init) : Super(Init)
{
    SetAbsolute(true,true,true);
    SetVisibility(false);
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetGenerateOverlapEvents(false);
    SetCastShadow(false);
    SetCanEverAffectNavigation(false);
    SetTranslucentSortPriority(10);
}

void USunForgeGuide::Prepare()
{
    using namespace GateGuide;
    for (int32 I=0; I<int32(UE_ARRAY_COUNT(Cues)); ++I)
    {
        Lines.Add(LoadObject<USoundWave>(nullptr,*FString::Printf(
            TEXT("/Game/SunForgeVR/Scenes/Reality/Audio/Guide/SW_Guide%02d.SW_Guide%02d"),I+1,I+1)));
        TSharedPtr<TArray<uint8>> Clip=MakeShared<TArray<uint8>>();
        if (!Load(I,*Clip)) Clip.Reset();
        Clips.Add(Clip);
        if (!Lines[I] || !Clip)
            UE_LOG(LogTemp,Error,TEXT("Gate guide %d missing sound or invalid subtitle data"),I+1);
    }
    UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/SunForgeVR/Scenes/Reality/UI/Materials/M_GuideSand.M_GuideSand"));
    if (!Base) return;
    Surface=UTexture2D::CreateTransient(Width,Height,PF_B8G8R8A8);
    Surface->SRGB=true;
    Surface->Filter=TF_Bilinear;
    Surface->AddressX=Surface->AddressY=TA_Clamp;
    Surface->UpdateResource();
    auto* Material=UMaterialInstanceDynamic::Create(Base,this);
    Material->SetTextureParameterValue(TEXT("Sand"),Surface);
    SetMaterial(0,Material);
}

void USunForgeGuide::ResetGuide()
{
    if (IsValid(Playing)) Playing->Stop();
    Playing=nullptr;
    SetVisibility(false);
    Frame.Reset();
    Pending=TFuture<TSharedPtr<FGuideFrame>>();
    Current=Panel=INDEX_NONE;
    NextLine=1;
    DawnTime=-1.f;
    bPaused=false;
}

void USunForgeGuide::Introduce(FVector Eye, USoundAttenuation* Settings)
{
    ResetGuide();
    Anchor=Eye;
    Attenuation=Settings;
    PlayLine(0);
}

void USunForgeGuide::KeepClearOfRing(const FVector& RingPoint)
{
    if (Current!=0 || Panel==INDEX_NONE) return;
    // The moving door can pass the original caption plane. Keep the words
    // in front of the bronze in stereo, with room below the grip for a hand.
    // Only the door drives the change. Leaning or looking away does not.
    const FVector Grip=RingPoint-Anchor;
    const double Depth=FMath::Clamp(Grip.X-3.,40.,GateGuide::InviteDepth);
    const double Up=FMath::Min(Depth*GateGuide::InviteUp/605.,Grip.Z-Depth*.095);
    SetWorldLocation(Anchor+FVector(Depth,0.,Up));
    SetWorldScale3D(FVector(Depth/GateGuide::InviteDepth));
}

void USunForgeGuide::Open(FVector Eye, USoundAttenuation* Settings)
{
    ResetGuide();
    Anchor=Eye;
    Attenuation=Settings;
    DawnTime=0.f;
}

void USunForgeGuide::PlayLine(int32 Index)
{
    SetVisibility(false);
    if (IsValid(Playing)) Playing->Stop();
    Playing=nullptr;
    if (Lines[Index])
        Playing=UGameplayStatics::SpawnSoundAtLocation(this,Lines[Index],
            Anchor+FVector(Index==0 ? 285. : 220.,0.,-10.),FRotator::ZeroRotator,.96f,1.f,0.f,Attenuation);
    Current=Index;
    LineTime=0.f;
    Panel=INDEX_NONE;
    Frame=MakeShared<FGuideFrame>();
    Pending=TFuture<TSharedPtr<FGuideFrame>>();
    UE_LOG(LogTemp,Display,TEXT("Gate guide line=%d dawn=%.3f audio=%d subtitles=%d"),
        Index+1,DawnTime,IsValid(Playing),Clips[Index].IsValid());
}

void USunForgeGuide::PauseVoice(bool bPause)
{
    if (bPaused==bPause) return;
    bPaused=bPause;
    if (IsValid(Playing)) Playing->SetPaused(bPause);
}

void USunForgeGuide::Advance(float Delta)
{
    using namespace GateGuide;
    PauseVoice(false);
    LineTime+=Delta;
    if (DawnTime>=0.f && NextLine<int32(UE_ARRAY_COUNT(Cues)))
    {
        DawnTime+=Delta;
        if (DawnTime>=Cues[NextLine]) PlayLine(NextLine++);
    }
    if (Current==INDEX_NONE || !Surface || !Clips[Current]) return;
    const auto Clip=Clips[Current];
    const int32 Target=FMath::FloorToInt(LineTime*Rate);
    if (Target>=int32(Word(*Clip,8)))
    {
        SetVisibility(false);
        UE_LOG(LogTemp,Display,TEXT("Gate guide clear=%d"),Current+1);
        Current=INDEX_NONE;
        Frame.Reset();
        return;
    }
    if (Pending.IsValid())
    {
        if (!Pending.IsReady()) return;
        Frame=Pending.Consume();
        if (!Frame)
        {
            UE_LOG(LogTemp,Error,TEXT("Gate guide frame decode failed, line=%d"),Current+1);
            SetVisibility(false);
            Current=INDEX_NONE;
            return;
        }
        Present(Frame->Layout,Frame->Pixels);
    }
    if (Target<=Frame->Number) return;
    Pending=Async(EAsyncExecution::ThreadPool,[Clip, State=MoveTemp(Frame), Target]()
    {
        return State->Decode(*Clip,Target) ? State : TSharedPtr<FGuideFrame>();
    });
}

void USunForgeGuide::Present(int32 Layout, TArray<uint8>& Pixels)
{
    using namespace GateGuide;
    const auto& Strip=Strips[Layout];
    if (Panel!=Layout)
    {
        Panel=Layout;
        // Let the knocker remain visible above the introduction. Leave the
        // space between the sun and the right dragon free for the two columns.
        SetWorldScale3D(FVector::OneVector);
        const double Depth=Current==0 ? InviteDepth : 230.;
        const double Unit=Depth/(Layout==2 ? 775. : Layout==1 ? 705. : 605.);
        const double Up=Current==0 ? InviteUp : Strip.Up;
        SetWorldLocation(Anchor+FVector(Depth,Unit*Strip.Right,Unit*Up));
        const double Y=Strip.W*Unit*.5, Z=Strip.H*Unit*.5;
        const double U=(Strip.W-.5)/Width, V=(Strip.H-.5)/Height;
        CreateMeshSection_LinearColor(0,{{0,-Y,Z},{0,Y,Z},{0,Y,-Z},{0,-Y,-Z}},
            {0,1,2,0,2,3},{},{{0,0},{U,0},{U,V},{0,V}},{},{},false,false);
    }
    struct FUpload { FUpdateTextureRegion2D Region; TArray<uint8> Bytes; };
    auto Data=MakeShared<FUpload,ESPMode::ThreadSafe>();
    Data->Bytes=MoveTemp(Pixels);
    Data->Region=FUpdateTextureRegion2D(0,0,0,0,Strip.W,Strip.H);
    Surface->UpdateTextureRegions(0,1,&Data->Region,Strip.W*4,4,Data->Bytes.GetData(),
        [Data](uint8*,const FUpdateTextureRegion2D*) {});
    SetVisibility(true);
}