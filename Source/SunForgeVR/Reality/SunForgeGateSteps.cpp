#include "SunForgeGateSteps.h"
#if WITH_EDITOR
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

namespace SunForgeGate
{
namespace
{
using FStone = FLinearColor;

FStone Shade(const FStone& Base, float Exposure)
{
    return FStone(Base.R * Exposure, Base.G * Exposure, Base.B * Exposure);
}

// All dimensions are in cm, in threshold space. Vertex colour carries material and ambient occlusion. UV0 is in metres,
// UV1 stores metal weight and ambient visibility. No runtime shadow maps or extra draw calls.
struct FTemplePath
{
    TArray<FVector> Positions;
    TArray<int32> Indices;
    TArray<FVector2D> UV;
    TArray<FStone> Colours;
    TArray<FVector> Normals;
    TArray<FVector2D> Surface;
    // UV2 carries the run and rise to the next blocker toward the sun.
    // Interpolate distances, not angles, so the shadow can cross a long tread.
    TArray<FVector2D> SunBlock;
    void MarkBlocker(int32 First,double LipX,double LipZ)
    {
        SunBlock.SetNumZeroed(Positions.Num());
        for (int32 I=First; I<Positions.Num(); ++I)
        {
            const FVector& P=Positions[I];
            SunBlock[I]=FVector2D(FMath::Max(0.,LipX-P.X),FMath::Max(0.,LipZ-P.Z));
        }
    }
    static double StepHeight(int32 Row)
    {
        return Row<2 ? -1.7 : Row<7 ? 8.+(Row-2)*7.85 : 6.+Row*5.9;
    }

    // The flat slabs use their own atlas coordinates per quarried piece. Their
    // contact shadows are baked at the nosing, shoulder and bed-joint vertices.
    struct FPoint
    {
        FVector P;
        FStone C;
        double Ambient;
    };
    FVector2D Grain = FVector2D::ZeroVector;
    static constexpr double Slate=2., Alloy=2.5, Brass=3.;

    void Face(FPoint A,FPoint B,FPoint C,FPoint D,double Material=Slate,bool Reverse=false,bool Fan=false)
    {
        const int32 I=Positions.Num();
        FVector N=FVector::CrossProduct(C.P-A.P,D.P-B.P).GetSafeNormal();
        if (Reverse) N=-N;
        const FVector Dominant=N.GetAbs();
        const FPoint Corners[]={A,B,C,D};
        for (int32 K=0;K<(Fan ? 3 : 4);++K)
        {
            const FPoint& Corner=Corners[K];
            const FVector& P=Corner.P;
            Positions.Add(P);
            Normals.Add(N);
            Colours.Add(Corner.C);
            Surface.Emplace(Material,Corner.Ambient);
            const FVector2D Plane=Dominant.Z>=FMath::Max(Dominant.X,Dominant.Y)
                ? FVector2D(P.X,P.Y)
                : FVector2D(Dominant.X>Dominant.Y ? P.Y : P.X, P.Z);
            UV.Add(Plane*.01+Grain);
        }
        if (Reverse) Indices.Append({I,I+1,I+2});
        else Indices.Append({I,I+2,I+1});
        if (!Fan)
        {
            if (Reverse) Indices.Append({I,I+2,I+3});
            else Indices.Append({I,I+3,I+2});
        }
    }

    // Hand-peened studs with a dark seat and a narrow worn crown.
    void Rivet(FVector Centre)
    {
        constexpr int32 Facets=10;
        for (int32 I=0; I<Facets; ++I)
        {
            auto Cap=[&](int32 K,double Radius,double Height,float Light)
            {
                const double T=2.*UE_DOUBLE_PI*K/Facets;
                const FVector D(FMath::Cos(T),FMath::Sin(T),0.);
                const float Rim=.52f+.46f*float(D.X);
                return FPoint{Centre+D*Radius+FVector(0,0,Height),
                    Shade(FStone(.78f,.344f,.086f),Light*(Rim+.31f)),.92};
            };
            Face(Cap(I,1.68,0,.24f),Cap(I+1,1.68,0,.24f),
                 Cap(I+1,1.1,.61,1.f),Cap(I,1.1,.61,1.f),Alloy);
            Face(Cap(I,1.1,.61,1.f),Cap(I+1,1.1,.61,1.f),
                 Cap(I+1,.015,.83,.8f),Cap(I,.015,.83,.8f),Brass);
        }
    }

    // Oxidised mortise straps turn down onto the front edge. Only wider
    // landing courses are pinned, leaving broad areas of uninterrupted rock.
    void Strap(double X,double Y,double H,double Sign,double Length)
    {
        const FStone Verdigris(.101f,.166f,.135f), Ochre(.393f,.195f,.062f);
        const FStone Rubbed(.71f,.367f,.108f), Well(.037f,.045f,.034f);
        struct FSeat { double X,Z,W; FStone Tint; };
        const FSeat Turns[]={
            {-.45,-3.9,3.,Well},{-.52,-1.63,4.15,Ochre},
            {.25,-.4,4.15,Rubbed},{1.6,.31,4.15,Ochre},
            {3.,.38,4.15,Verdigris},{Length-5.,.38,4.15,Ochre},
            {Length-2.,.31,2.72,Verdigris},{Length,.28,.18,Rubbed}
        };
        for (int32 I=1; I<int32(UE_ARRAY_COUNT(Turns)); ++I)
        {
            auto Plate=[&](const FSeat& K,double Across)
            {
                const float Polish=FMath::Abs(Across)>.94 ? .6f : 1.f;
                return FPoint{FVector(X+K.X,Y+Across*K.W,K.Z+H),Shade(K.Tint,Polish),.87};
            };
            const auto& Prev=Turns[I-1];
            const auto& Next=Turns[I];
            Face(Plate(Prev,-1.),Plate(Next,-1.),Plate(Next,-.81),Plate(Prev,-.81),Brass);
            Face(Plate(Prev,-.81),Plate(Next,-.81),Plate(Next,1.),Plate(Prev,1.),Alloy);
        }
        Rivet(FVector(X+6.7,Y+Sign*.15,H+.37));
    }

    void Block(int32 Row,int32 Piece,double X,double Back,double H,double Low,double High,bool bPinLeft,bool bPinRight)
    {
        FRandomStream Cuts(7281+Row*719+Piece*251);
        Grain=FVector2D(Cuts.FRand(),Cuts.FRand());
        const double Width=High-Low;
        const double Front=(Row==0 || Row==27) ? X : X+Cuts.FRandRange(-.54f,.72f);
        const double Crest=(Row==0 || Row==27) ? H : H+Cuts.FRandRange(-.29f,.32f);
        const float Weather=.81f+.25f*Cuts.FRand();
        const float Patina=Cuts.FRand();
        const FStone Colour=Shade(FMath::Lerp(FStone(.254f,.302f,.322f),FStone(.402f,.394f,.353f),Patina),Weather);
        const FStone Silicate(.686f,.562f,.404f);
        const FStone Shadow(.026f,.031f,.039f);
        // Chip width, depth and orientation vary between individual blocks.
        // Keep the bronze bearing surfaces intact.
        const double Nick=Low+FMath::Max(16.,Width*Cuts.FRandRange(.33f,.67f));
        const double Scar=(Row<11 || Row%4==1) ? Cuts.FRandRange(1.16f,3.7f) : 0.;
        const double BreakWidth=3.55+1.2*Scar;
        const double YSamples[]={
            Low,Low+1.25,Nick-BreakWidth,Nick-.29*BreakWidth,
            Nick+.18*BreakWidth,Nick+BreakWidth,High-1.3,High
        };
        // Front undercut, split face, hand-dressed chamfer, tread, contact shadow.
        constexpr int32 Stations=10;
        FPoint Prev[Stations]{};
        for (int32 I=0; I<int32(UE_ARRAY_COUNT(YSamples)); ++I)
        {
            if (Scar==0. && (I==3 || I==4)) continue;
            const double Y=YSamples[I];
            const bool Corner=(I==0 || I==7);
            const bool Worn=(I==3 || I==4);
            const double Cut=I==3 ? Scar : I==4 ? Scar*.63 : 0.;
            const double Seat=Corner ? .93 : 0.;
            const double Lip=Front+.27*Cut+Seat+((Row==0 || Row==27) ? 0.f : Cuts.FRandRange(-.26f,.25f));
            const double Top=Crest-.74*Seat;
            const double Cap=Top-1.68-.59*Cut;
            const double Bevel=1.74+Cut+Cuts.FRandRange(-.28f,.36f);
            const float CornerLight=Corner ? .42f : 1.f;
            const float Beam=FMath::Square(1.f-float(FMath::Abs(Y))/112.f);
            const FStone Warming=FMath::Lerp(Colour,Silicate,.18f*Beam);
            const float Tooth=Worn ? .58f+.27f*Cuts.FRand() : .97f;
            auto S=[&](double A,double B,FStone Tint,float Value)
            {
                return FPoint{FVector(A,Y,B),Shade(Tint,CornerLight*Value),double(FMath::Min(1.f,Value)*CornerLight)};
            };
            const FPoint P[Stations]={
                S(Lip+2.,H-24.,Shadow,.52f),
                S(Lip+2.,H-5.66,Shadow,.46f),
                S(Lip+.19,H-4.89,Colour,.29f),
                S(Lip,Cap,Colour,.54f*Tooth),
                S(Lip+.32*Bevel,Top-.54-.42*Cut,Warming,.98f*Tooth),
                S(Lip+Bevel,Top,Silicate,Tooth),
                S(Lip+Bevel+2.4,Top,Warming,1.06f),
                S(Back-8.,Top,Warming,.9f),
                S(Back-1.8,Top-.08,Colour,.55f),
                S(Back+3.,Top-.31,Shadow,.6f)
            };
            if (I)
                for (int32 J=1;J<Stations;++J)
                    Face(Prev[J-1],Prev[J],P[J],P[J-1]);

            if (Corner)
            {
                // Close the exposed sides and the dark vertical mortar joints.
                const FPoint Fan=S((Back+Lip)*.5,H-13.,Colour,.36f);
                const FPoint Last=S(Back+3.,H-24.,Shadow,.65f);
                for (int32 J=0;J<Stations;++J)
                {
                    const FPoint A=P[J], B=J+1<Stations ? P[J+1] : Last;
                    Face({A.P,Shade(A.C,.53f),.61},{B.P,Shade(B.C,.53f),.61},Fan,Fan,Slate,I==0,true);
                }
            }
            for (int32 J=0; J<Stations; ++J) Prev[J]=P[J];
        }
        if (bPinLeft) Strap(Front,Low+10.,Crest,-1.,21.5);
        if (bPinRight) Strap(Front,High-10.,Crest,1.,21.5);
    }

    void Step(int32 Row)
    {
        // Vary the position of the landing in four flights while keeping the
        // original top course and sill registered to the palace and doorway.
        static constexpr double Treads[4][8]={
            {0,78,116,155,196,236,276,322},
            {0,39,79,119,196,235,276,322},
            {0,41,84,122,160,199,276,322},
            {0,71,113,154,195,236,276,322}};
        const int32 Flight=Row/7, Index=Row%7;
        const double X=10.+322.*Flight+Treads[Flight][Index];
        const double Back=10.+322.*Flight+Treads[Flight][Index+1]-(Row==27 ? 2. : 0.);
        // The leaves sweep through x=113.8 cm with their bottom at z=0.
        // Use a level sill until x=126, then climb to the existing flight.
        const int32 Start=Positions.Num();
        const double H=StepHeight(Row);
        const bool Landing=Back-X>60.;
        const bool Brace=Row>=2 && (Landing || Row==4 || Row==12 || Row==20);
        // A recessed continuous bed blocks bright sky through the mortar.
        auto Bed=[&](double A,double B)
        {
            return FPoint{FVector(A,B,H-2.53),FStone(.017f,.021f,.022f),.13};
        };
        Face(Bed(X+1.2,-92.),Bed(Back+1.,-92.),Bed(Back+1.,92.),Bed(X+1.2,92.));

        if (Landing || Row%8==2)
        {
            const double L=Row%2==0 ? -48. : -39.;
            const double R=Row%2==0 ? 42. : 49.;
            Block(Row,0,X,Back,H,-93.,L-.26,Brace,false);
            Block(Row,1,X,Back,H,L+.26,R-.26,false,false);
            Block(Row,2,X,Back,H,R+.26,93.,false,Brace);
        }
        else if (Row%3==1 || Brace)
        {
            const double Joint=(Row%2 ? 1. : -1.)*(16.+5.*(Row%5));
            Block(Row,0,X,Back,H,-93.,Joint-.3,Brace,false);
            Block(Row,1,X,Back,H,Joint+.3,93.,false,Brace);
        }
        else
        {
            Block(Row,0,X,Back,H,-93.,93.,false,false);
        }
        if (Row<27) MarkBlocker(Start,Back+1.45,StepHeight(Row+1)-.26);
    }

};

#include "GateLanding.inl"
#include "GateTerrace.inl"
#include "GateFrame.inl"

// Match the sculpt's local frame, including the mirror on the right.
// One support mesh can then follow any edited column as an identity child.
struct FPlinth
{
    FTemplePath& Mesh;

    void Cut(const FVector& P,const FVector& N,double U,double V,double AO)
    {
        const float Sky=FMath::Clamp(float(.5+.5*N.Z),0.f,1.f);
        const float Depth=FMath::Clamp(float((-P.Z-37.)/340.),0.f,1.f);
        const FStone Body=Shade(FStone(.41f,.39f,.346f),(.59f+.41f*Sky)*float(AO));
        Mesh.Positions.Add(P);
        Mesh.Normals.Add(N);
        Mesh.UV.Emplace(U*.01,V*.01);
        Mesh.Surface.Emplace(FTemplePath::Slate,AO);
        Mesh.Colours.Add(FMath::Lerp(Body,FStone(.61f,.405f,.278f),Depth));
    }

    void Build()
    {
        // Offsets are measured from the bottom of the sculpt. The final
        // course is inset into the sculpt by 7 mm to cover the uneven sole.
        struct FCourse { double Height, Radius, AO; };
        constexpr FCourse Courses[]={
            {-545,57,.2},{-180,49,.48},{-28,49,.77},{-14,49,.42},
            {-9,54,.37},{-7,55,.77},{-2,55,.88},{.7,52,.96},{.7,1,.43}
        };
        constexpr double Half=.414213562373095;
        for (int32 I=0; I<8; ++I)
        {
            const double A=2.*UE_DOUBLE_PI*(I+.21)/8.;
            const FVector D(FMath::Sin(A),FMath::Cos(A),0.);
            const FVector B(D.Y,-D.X,0.);
            for (int32 J=1; J<int32(UE_ARRAY_COUNT(Courses)); ++J)
            {
                const FCourse& Lo=Courses[J-1];
                const FCourse& Hi=Courses[J];
                const double H=Hi.Height-Lo.Height;
                const FVector N=(D*H-FVector::UpVector*(Hi.Radius-Lo.Radius)).GetSafeNormal();
                for (const double T : {-1.,1.})
                {
                    for (const FCourse* Ring : {&Lo,&Hi})
                    {
                        const FVector P=(D+B*(T*Half))*Ring->Radius+FVector::UpVector*Ring->Height;
                        if (H==0.) Cut(P,N,P.X,P.Y,Ring->AO);
                        else Cut(P,N,(I*2.+T)*19.,Ring->Height,Ring->AO);
                    }
                }
                const int32 K=Mesh.Positions.Num()-4;
                Mesh.Indices.Append({K,K+2,K+1,K+2,K+3,K+1});
            }
        }
    }
};
}

void BuildFrame(UProceduralMeshComponent* Mesh)
{
    FTemplePath Frame;
    BuildBronzeFrame(Frame);
    Mesh->CreateMeshSection_LinearColor(0,Frame.Positions,Frame.Indices,Frame.Normals,
        Frame.UV,Frame.Surface,{},{},Frame.Colours,{},false,false);
}

void BuildStone(UProceduralMeshComponent* Mesh,EStonePart Part)
{
    FTemplePath Path;
    switch (Part)
    {
        case EStonePart::Steps:
            for (int32 Row=0; Row<28; ++Row) Path.Step(Row);
            break;
        case EStonePart::Landing: BuildLanding(Path); break;
        case EStonePart::Terrace: BuildTerrace(Path); break;
        case EStonePart::Plinth: FPlinth{Path}.Build(); break;
    }
    Path.SunBlock.SetNumZeroed(Path.Positions.Num());
    Mesh->CreateMeshSection_LinearColor(0,Path.Positions,Path.Indices,Path.Normals,
        Path.UV,Path.Surface,Path.SunBlock,{},Path.Colours,{},false,false);
}
}
#endif
