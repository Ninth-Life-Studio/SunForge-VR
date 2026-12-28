#include "SunForgeGateSteps.h"
#include "Components/StaticMeshComponent.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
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
    FVector2D Grain;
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

// The supports and fallback shafts share the path batch. Both types use the
// same frame: angle zero faces the player, positive angles turn inward.
struct FHuabiao
{
    FTemplePath& Mesh;
    const FVector Base;
    const bool Far;
    const FVector Front, Inward;
    const FVector Z = FVector::UpVector;
    static constexpr double Cycle = 2. * UE_DOUBLE_PI;
    static constexpr double Rock=0., Verdigris=.5, Gold=1.;
    FHuabiao(FTemplePath& InMesh,FVector P,bool Distant) :
        Mesh(InMesh), Base(P), Far(Distant),
        Front(FVector(-P.X-70.,-P.Y-12.,0).GetSafeNormal()),
        Inward(FVector(FMath::Abs(Front.Y),P.Y<0. ? -Front.X : Front.X,0)) {}

    FVector Rad(double A) const { return Front*FMath::Cos(A)+Inward*FMath::Sin(A); }
    FVector Side(double A) const { return Inward*FMath::Cos(A)-Front*FMath::Sin(A); }
    static double Sat(double X) { return FMath::Clamp(X,0.,1.); }

    FTransform DragonPose() const
    {
        // The sculpt's +X runs inward and +Y faces the player. Mirror local Y
        // on the right so the claws and face turn toward the centre on both sides.
        return FTransform(Inward.Rotation(),Base,FVector(1.,Base.Y>0. ? -1. : 1.,1.));
    }

    static double CoilAngle(double T)
    {
        return .68+Cycle*(T-1.)*1.95+.15*FMath::Sin(T*12.);
    }

    static double CoilAtHeight(double Height)
    {
        // Invert the sculpt's monotone centreline once per course. A linear
        // pitch puts the shadow on bare stone below the raised neck.
        double Low=0.,High=1.;
        for (int32 I=0; I<11; ++I)
        {
            const double T=.5*(Low+High);
            const double Lift=Sat((T-.89)/.11);
            const double Zcm=76.+141.*T+3.*FMath::Sin(2.5*Cycle*T)+7.*Lift*Lift;
            if (Zcm<Height) Low=T;
            else High=T;
        }
        return .5*(Low+High);
    }

    void Cut(FVector P,FVector N,double U,double V,double Finish,double AO)
    {
        // Albedo and sky access only. The sun and the player both move, so
        // the shader must evaluate rim and reflection on the actual normal.
        const float Sky=float(Sat(.5+.5*N.Z));
        const float Plating=float(Sat(2.*Finish-1.));
        const bool Stone=Finish<.25 || Finish==FTemplePath::Slate;
        FStone Body;
        if (Stone)
        {
            Body=FStone(.41f,.39f,.346f)*(.59f+.41f*Sky);
        }
        else
        {
            const double Oxide=.5+.31*FMath::Sin(U*.237+P.Z*.22)+.19*FMath::Cos(P.Z*.79-V*.186);
            const FStone Copper=FMath::Lerp(FStone(.092f,.05f,.026f),FStone(.063f,.16f,.133f),float(Sat(Oxide)));
            Body=FMath::Lerp(Copper,FStone(.835f,.44f,.132f),Plating)*(.65f+.35f*Sky);
        }
        Body=Shade(Body,float(AO));
        const float Depth=float(Sat((Base.Z-P.Z-37.)/340.));
        Body=FMath::Lerp(Body,FStone(.61f,.405f,.278f),Depth);
        Mesh.Positions.Add(P);
        Mesh.Normals.Add(N);
        Mesh.UV.Emplace(U*.01,V*.01);
        Mesh.Surface.Emplace(Finish,AO);
        Mesh.Colours.Add(Body);
    }

    // Stitch a row of adjacent profiles, with one duplicate at the UV seam.
    void Stitch(int32 Stride)
    {
        const int32 First=Mesh.Positions.Num()-2*Stride;
        for (int32 I=First; I<First+Stride-1; ++I)
        {
            const int32 J=I+Stride;
            const FVector N=FVector::CrossProduct(Mesh.Positions[I+1]-Mesh.Positions[I],Mesh.Positions[J]-Mesh.Positions[I]);
            if ((N|Mesh.Normals[I])<0.)
                Mesh.Indices.Append({I,I+1,J,J,I+1,J+1});
            else
                Mesh.Indices.Append({I,J,I+1,J,J+1,I+1});
        }
    }

    struct FCourse { double H,R,M,A; };
    template <int32 Num>
    void Turn(const FCourse (&Form)[Num])
    {
        const int32 Count=Far ? 24 : 40;
        for (int32 Row=0; Row<Num; ++Row)
        {
            const auto& C=Form[Row];
            const auto& Prev=Form[FMath::Max(0,Row-1)];
            const auto& Next=Form[FMath::Min(Num-1,Row+1)];
            const double T=CoilAtHeight(C.H);
            const double Coil=CoilAngle(T);
            for (int32 I=0; I<=Count; ++I)
            {
                const double A=Cycle*I/Count;
                const FVector Dir=Rad(A);
                const FVector N=(Dir*(Next.H-Prev.H)-Z*(Next.R-Prev.R)).GetSafeNormal();
                double Occlusion=C.A;
                if (C.H>=68. && C.H<=224.)
                {
                    const double Distance=FMath::Abs(FMath::Sin((A-Coil)*.5));
                    Occlusion*=1.-.68*Sat(T*6.)*Sat((1.-T)*9.)*(1.-Sat(Distance*2.2));
                    // The two hands and two feet rest below the centreline.
                    auto Contact=[&](double Root,double Height,double Reach)
                    {
                        const double D=FMath::Sin((A-CoilAngle(Root)-Reach)*.5)*4.3;
                        const double H=(C.H-Height)/16.;
                        Occlusion*=1.-.58*Sat(1.-D*D-H*H);
                    };
                    Contact(.903,189.,.84);
                    Contact(.647,149.,.84);
                    Contact(.407,109.,.57);
                    Contact(.167,81.,.57);
                }
                Cut(Base+Dir*C.R+Z*C.H,N,A*29.,C.H,C.M,Occlusion);
            }
            if (Row>0) Stitch(Count+1);
        }
    }

    void Shaft()
    {
        // Sample the contact shadow along the helix even on straight courses.
        // Long spans here would stretch a dark patch across the whole shaft.
        const FCourse Form[]={
            {52,31,Verdigris,.31},{54,31,Verdigris,.43},{55,32,.61,.81},
            {57,32,Gold,.94},{58,31,Verdigris,.46},{63,30,Verdigris,.79},
            {64,31,.73,.89},{65,31,Gold,1},{67,30,.76,.58},
            {68,28,Rock,.26},{73,27.8,Rock,.62},{78,27.71,Rock,.79},
            {84,27.6,Rock,1},{91,27.55,Rock,1},
            {99.2,27.5,Rock,1},{99.7,27.3,.76,.88},{100.3,26.41,Verdigris,.27},
            {101.4,26.41,Verdigris,.31},{102.1,27.4,Rock,.68},{104.3,27.4,Rock,.97},
            {111,27.3,Rock,1},{118,27.2,Rock,1},{124,27.09,Rock,1},
            {130,26.98,Rock,1},{136,26.88,Rock,1},{142,26.77,Rock,1},
            {148,26.66,Rock,1},{154,26.55,Rock,1},{161,26.43,Rock,1},
            {168,26.3,Rock,1},{174,26.12,Rock,.98},{181,25.9,Rock,.96},{187,25.72,Rock,.94},
            {194,25.5,Rock,.92},{194.6,25.3,.76,.88},{195.1,24.48,Verdigris,.26},
            {196.3,24.48,Verdigris,.3},{197,25.4,Rock,.59},{199.4,25.3,Rock,.91},
            {205,25.12,Rock,.9},{211,24.93,Rock,.9},{217,24.73,Rock,.89},{222,24.6,Rock,.87},
            {242,24.1,Rock,.78},{250,23.7,Rock,.28},
            {251,25,.62,.51},{253,26,.76,.91},{254,26,Gold,1},
            {255,25,Verdigris,.71},{259,25,Verdigris,.3}
        };
        Turn(Form);
    }

    void Gem(FVector Centre,FVector X,FVector Y,FVector W,double Metal,int32 Sides)
    {
        const int32 N=Far ? FMath::Max(6,Sides*2/3) : Sides;
        const int32 Steps=FMath::Max(4,N/2);
        const FVector NX=X/X.SizeSquared(),NY=Y/Y.SizeSquared(),NW=W/W.SizeSquared();
        for (int32 J=0; J<=Steps; ++J)
        {
            const double L=UE_DOUBLE_PI*(.999*J/Steps-.4995);
            const double C=FMath::Cos(L), S=FMath::Sin(L);
            for (int32 I=0; I<=N; ++I)
            {
                const double A=Cycle*I/N;
                const double SX=C*FMath::Cos(A), SY=C*FMath::Sin(A);
                const FVector P=Centre+X*SX+Y*SY+W*S;
                const FVector Normal=(NX*SX+NY*SY+NW*S).GetSafeNormal();
                Cut(P,Normal,A*X.Size(),L*W.Size(),Metal,.93);
            }
            if (J) Stitch(N+1);
        }
    }

    // The chamfered plinth and roof are cut in eight faces. R is the apothem,
    // M is the finish of the surface ending at this course. Only the outer
    // eaves kick upwards at the hips. The load-bearing courses stay level.
    struct FEdge { double H,R,M,A,Lift; };
    template <int32 Num>
    void Octagon(const FEdge (&Form)[Num])
    {
        constexpr double Half=.414213562373095;
        const int32 Steps=Far ? 2 : 4;
        for (int32 I=0; I<8; ++I)
        {
            const double A=Cycle*(I+.21)/8.;
            const FVector D=Rad(A), B=Side(A);
            for (int32 J=1; J<Num; ++J)
            {
                const FEdge& Lo=Form[J-1];
                const FEdge& Hi=Form[J];
                for (int32 K=0; K<=Steps; ++K)
                {
                    const double T=2.*K/Steps-1.;
                    const double Bend=T*T*T*T;
                    const double H=Hi.H-Lo.H+Bend*(Hi.Lift-Lo.Lift);
                    const double R=Hi.R-Lo.R;
                    for (const FEdge* Ring : {&Lo,&Hi})
                    {
                        const double Slope=4.*Ring->Lift*T*T*T/(Half*Ring->R);
                        const FVector N=(D*(H-Half*T*R*Slope)+B*(R*Slope)-Z*R).GetSafeNormal();
                        const FVector P=Base+(D+B*(T*Half))*Ring->R+Z*(Ring->H+Ring->Lift*Bend);
                        // A flat cap has no height span. Project the stone
                        // in plan so its grain runs across all eight sectors.
                        if (Hi.M==FTemplePath::Slate && FMath::Abs(H)<.001)
                            Cut(P,N,P.X,P.Y,Hi.M,Ring->A);
                        else
                            Cut(P,N,(I*2.+T)*19.,Ring->H,Hi.M,Ring->A);
                    }
                    if (K>0) Stitch(2);
                }
            }
        }
    }

    void Plinth(bool bWholeColumn)
    {
        // Recessed cloud relief between wide dressed stone ledges. A dark
        // channel under the top fillet separates the socket from the block.
        constexpr double Stone=FTemplePath::Slate;
        constexpr FEdge Support[]={
            {-545,57,Stone,.2,0},{-180,49,Stone,.48,0},{-28,49,Stone,.77,0},
            {-14,49,Stone,.42,0},{-9,54,Stone,.37,0},{-7,55,Stone,.77,0}
        };
        Octagon(Support);
        if (bWholeColumn)
        {
            // The imported foot starts at zero. Slightly inset it into a
            // capped pad to close uneven soles without coplanar surfaces.
            constexpr FEdge Pad[]={
                {-7,55,Stone,.77,0},{-2,55,Stone,.88,0},
                {.7,52,Stone,.96,0},{.7,1,Stone,.43,0}
            };
            Octagon(Pad);
            return;
        }
        constexpr FEdge Foot[]={
            {-7,55,Stone,.77,0},
            {2,55,Stone,.84,0},{4,53,Stone,1,0},{5,51,Stone,.9,0},
            {5,48,Verdigris,.55,0},{7,48,.7,.8,0},{8,45,Gold,.86,0},
            {9,42,Verdigris,.32,0},{12,42,Rock,.8,0},{28,42,Rock,.79,0},
            {31,42,Rock,.31,0},{31,46,Verdigris,.41,0},{33,48,.59,.8,0},
            {34.5,48,Gold,1,0},{35,46,.68,.75,0},{36,46,Verdigris,.39,0},
            {37,49,Stone,.62,0},{41,49,Stone,.96,0},{43,47,Stone,1,0},
            {45,42,Stone,.9,0},{48,38,Stone,.89,0},{52,36,Stone,.65,0},
            {53,35,Verdigris,.52,0},{54,33,.73,.92,0},{54,26,Gold,.42,0}
        };
        Octagon(Foot);
    }

    // A continuous cast key band in the upper frieze. Each mitre shares
    // its shoulders with the next, the bevel returns into the bronze bed.
    void KeyBand()
    {
        // u and h are measured across one face, x and y are miter offsets.
        struct FKey { double U,H,X,Y; };
        constexpr double Half=39.*.414213562373095;
        constexpr FKey Turns[]={
            {-Half,-5.,0.,1.},{-4.,-5.,-1.,1.},{-4.,.6,-1.,-1.},
            {-9.5,.6,0.,-1.}
        };
        for (int32 I=0; I<8; ++I)
        {
            const double A=Cycle*(I+.21)/8.;
            const FVector D=Rad(A), B=Side(A);
            const auto Strip=[&](const auto& Path,double Sign)
            {
                for (const FKey& Q : Path)
                {
                    for(double K : {-1.,0.,1.})
                    {
                        const double Radius=K==0. ? 40.19 : 38.86;
                        const double U=(FMath::Abs(Q.U)==Half ? Q.U*Radius/39. : Q.U+Q.X*K*1.13)*Sign;
                        const double H=281.+(Q.H+Q.Y*K*1.13)*Sign;
                        Cut(Base+D*Radius+B*U+Z*H,(D+Z*(.5*K*Q.Y*Sign)).GetSafeNormal(),
                            U,H,K==0. ? .96 : .59,K==0. ? 1. : .55);
                    }
                    if (&Q!=&Path[0]) Stitch(3);
                }
            };
            Strip(Turns,1.);
            Strip(Turns,-1.);
            constexpr FKey Return[]={
                {-Half,5.,0.,1.},{0.,5.,1.,1.},{0.,-5.,1.,1.},{Half,-5.,0.,1.}
            };
            Strip(Return,1.);
        }
    }

    void Crown()
    {
        // The soffit is in shadow. Only the bevel, drip edge and lip of the
        // socket pick up light. The top courses sweep up over the eight hips.
        constexpr FEdge Roof[]={
            {258,21,Verdigris,.21,0},{258,29,Verdigris,.33,0},
            {260,30,.72,.73,0},{261,30,Gold,.91,0},{262,29,Verdigris,.5,0},
            {266,32,Verdigris,.57,0},{269,38,.58,.68,0},
            {270,41,.71,.81,0},{272,41,Gold,1,0},{273,39,Verdigris,.42,0},
            {289,39,Verdigris,.52,0},{290,42,.7,.78,0},{291,42,Gold,.94,0},
            {292,44,Verdigris,.42,0},{295,48,.66,.71,1.},
            {296,52,Verdigris,.51,2.},{296.5,57,Verdigris,.33,3.7},
            {298,58,.66,.87,4.},{300,58,Gold,1,4.},{301,57,.78,.83,4.},
            {302,54,Verdigris,.52,3.6},{303,51,Verdigris,.8,2.9},
            {305,41,.58,.88,1.6},{309,30,.64,.8,.6},{313,24,.59,.62,0},
            {314,23,Gold,.94,0},{314,16,Verdigris,.35,0}
        };
        Octagon(Roof);
        if (!Far) KeyBand();
        const FCourse Socket[]={
            {313,20,Verdigris,.34},{315,22,.76,.82},{317,22,Gold,1},
            {318,20,.58,.43},{319,16,Verdigris,.48},{322,14,Verdigris,.73},
            {325,14,.66,.81},{328,17,.67,.82},{330,18,Gold,1},
            {332,18,.67,.76},{333,17,Gold,.91},{333,12,Verdigris,.37}
        };
        Turn(Socket);
        Gem(Base+Z*344.,Inward*19.,Front*19.,Z*19.,Gold,28);
    }

    void Build(bool bWholeColumn)
    {
        Plinth(bWholeColumn);
        if (bWholeColumn) return;
        Shaft();
        Crown();
    }
};
}

void BuildFrame(UProceduralMeshComponent* Mesh)
{
    FTemplePath Frame;
    Frame.Grain=FVector2D::ZeroVector;
    BuildBronzeFrame(Frame);
    UE_LOG(LogTemp,Display,TEXT("Gate frame triangles=%d"),Frame.Indices.Num()/3);
    Mesh->CreateMeshSection_LinearColor(0,Frame.Positions,Frame.Indices,Frame.Normals,
        Frame.UV,Frame.Surface,{},{},Frame.Colours,{},false,false);
}

void BuildSteps(UProceduralMeshComponent* Mesh,UStaticMesh* NearMesh,UStaticMesh* FarMesh,
                UMaterialInterface* ColumnMaterial)
{
    if (!Mesh) return;
    FTemplePath Path;
    const int32 Budget=78000;
    Path.Positions.Reserve(Budget);
    Path.UV.Reserve(Budget);
    Path.Surface.Reserve(Budget);
    Path.SunBlock.Reserve(Budget);
    Path.Normals.Reserve(Budget);
    Path.Colours.Reserve(Budget);
    Path.Indices.Reserve(330000);
    for (int32 Row=0; Row<28; ++Row)
        Path.Step(Row);
    BuildLanding(Path);
    BuildTerrace(Path);
    auto BuildColumn=[&](FVector Base,bool bFar)
    {
        FHuabiao Column(Path,Base,bFar);
        Column.Build(ColumnMaterial!=nullptr);
        UStaticMesh* Sculpture=bFar ? FarMesh : NearMesh;
        if (!Sculpture) return;
        auto* Dragon=NewObject<UStaticMeshComponent>(Mesh->GetOwner());
        Dragon->SetMobility(Mesh->GetMobility());
        Dragon->SetupAttachment(Mesh);
        Dragon->SetRelativeTransform(Column.DragonPose());
        Dragon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Dragon->SetGenerateOverlapEvents(false);
        Dragon->SetCanEverAffectNavigation(false);
        Dragon->SetCastShadow(false);
        Dragon->SetVisibility(Mesh->IsVisible());
        Dragon->SetStaticMesh(Sculpture);
        Dragon->SetMaterial(0,ColumnMaterial ? ColumnMaterial : Mesh->GetMaterial(0));
        Dragon->RegisterComponent();
    };
    for (const double S : {-1.,1.})
    {
        BuildColumn(FVector(378,224*S,25),false);
        BuildColumn(FVector(818,295*S,60),true);
    }

    Path.SunBlock.SetNumZeroed(Path.Positions.Num());
    check(Path.Indices.Num()<112000*3);
    UE_LOG(LogTemp,Display,TEXT("Gate path triangles=%d"),Path.Indices.Num()/3);
    Mesh->CreateMeshSection_LinearColor(0,Path.Positions,Path.Indices,Path.Normals,
        Path.UV,Path.Surface,Path.SunBlock,{},Path.Colours,{},false,false);
}
}
