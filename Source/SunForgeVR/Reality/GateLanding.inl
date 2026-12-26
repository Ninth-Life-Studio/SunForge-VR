// Threshold coordinates in centimetres. A single batch with the processional
// stairs keeps the underfoot detail out of the translucent cloud pass.
void BuildLanding(FTemplePath& Path)
{
    using FPt = FTemplePath::FPoint;
    constexpr double Tau = 2.*UE_DOUBLE_PI;
    constexpr double Slate = FTemplePath::Slate;
    constexpr double Bronze = FTemplePath::Alloy;
    constexpr double Gold = FTemplePath::Brass;
    const FVector Up(0.,0.,1.);
    const FStone Soot(.035f,.039f,.046f), Dark(.113f,.14f,.147f);
    const FStone SlateGrey(.29f,.32f,.327f), Ochre(.465f,.251f,.076f);
    const FStone Oxide(.105f,.189f,.151f), Edge(.718f,.439f,.167f);
    const auto V=[](FVector P, FStone Colour, double AO=1.) {return FPt{P,Colour,AO};};
    const auto Fan=[&](const FPt& A,const FPt& B,const FPt& C,double M)
    {
        Path.Face(A,B,C,C,M,false,true);
    };
    const auto GrainBefore=Path.Grain;
    Path.Grain=FVector2D(.29,.84);

    // A recessed, watertight foundation. Keep the bed behind every chip and
    // mortar line, even when seen obliquely between the worn edges of slabs.
    struct FCornice {double Z, Setback, Finish; FStone Colour;};
    const FCornice Profile[]={
        {-117.,31.,Slate,Soot}, {-59.,17.,Slate,Dark}, {-49.,15.,Slate,SlateGrey},
        {-45.,9.,Bronze,Ochre}, {-43.,7.,Gold,Ochre}, {-40.,6.,Slate,Dark},
        {-23.,5.,0.,Dark}, {-20.,1.,Bronze,Oxide}, {-17.,0.,Gold,Ochre},
        {-8.,0.,Slate,Dark}, {-5.2,1.,Slate,Soot}
    };
    const FVector Apron[]={{-364.,-162.,0},{-294.,-232.,0},{-55.,-232.,0},{15.,-162.,0},
                           {15.,162.,0},{-55.,232.,0},{-294.,232.,0},{-364.,162.,0}};
    const FVector Hub(-174.5,0.,0.);
    for(int32 Side=0; Side<8; ++Side)
    {
        const auto Rim=[&](int32 I,const FCornice& Course)
        {
            const FVector Base=Apron[I%8];
            return V(Base+(Hub-Base).GetSafeNormal()*Course.Setback+Up*Course.Z,Course.Colour,.75);
        };
        const FCornice& Top=Profile[UE_ARRAY_COUNT(Profile)-1];
        Fan(V(Hub+Up*Top.Z,Soot,.3),Rim(Side,Top),Rim(Side+1,Top),Slate);
        Fan(V(Hub+Up*Profile[0].Z,Soot,.3),Rim(Side+1,Profile[0]),Rim(Side,Profile[0]),Slate);
        for(int32 K=1;K<int32(UE_ARRAY_COUNT(Profile));++K)
        {
            const auto& A=Profile[K-1];
            const auto& B=Profile[K];
            Path.Face(Rim(Side,A),Rim(Side+1,A),Rim(Side+1,B),Rim(Side,B),B.Finish);
        }
    }
    // The underside of the bridge continues under all flights. The top is
    // pitched below even the deepest nosing and is concealed by the treads.
    for(int32 J=0;J<14;++J)
    {
        const double X0=12.+1284.*J/14., X1=12.+1284.*(J+1)/14.;
        const auto Bed=[&](double X,double Y,double Z)
        {
            // Keep the lintel-side courses fully below the gate leaf sweep.
            return V(FVector(X,Y,FMath::Max(-16.,.1275*X-25.55)+Z),Z==0. ? Soot : Dark,.55);
        };
        Path.Face(Bed(X0,-89.,0),Bed(X1,-89.,0),Bed(X1,89.,0),Bed(X0,89.,0));
        for(const double Sign : {-1.,1.})
        {
            Path.Face(Bed(X0,89.*Sign,0),Bed(X1,89.*Sign,0),
                      Bed(X1,89.*Sign,-26.),Bed(X0,89.*Sign,-26.));
            Path.Face(Bed(X0,89.*Sign,-26.),Bed(X1,89.*Sign,-26.),
                      Bed(X1,71.*Sign,-69.),Bed(X0,71.*Sign,-69.));
        }
        Path.Face(Bed(X0,-71.,-69.),Bed(X0,71.,-69.),Bed(X1,71.,-69.),Bed(X1,-71.,-69.));
        if(J==0 || J==13)
        {
            const double End=J==0 ? X0 : X1;
            Path.Face(Bed(End,-89.,0),Bed(End,89.,0),Bed(End,89.,-26.),Bed(End,-89.,-26.));
            Path.Face(Bed(End,-89.,-26.),Bed(End,89.,-26.),Bed(End,71.,-69.),Bed(End,-71.,-69.));
        }
    }

    // Individual dressed flags on a broken bond. The chamfers pick up more
    // light on the faces towards the sun, with occasional local losses.
    FRandomStream Wear(48596);
    const auto Flag=[&](double X0,double X1,double Y0,double Y1,bool bDial=false)
    {
        Path.Grain=FVector2D(Wear.FRand(),Wear.FRand());
        const double Z=bDial ? -1.6 : -1.67+Wear.FRandRange(-.21f,.21f);
        const FStone Tint=bDial ? FStone(.198f,.245f,.251f) :
            FMath::Lerp(FStone(.258f,.297f,.303f),FStone(.391f,.367f,.307f),Wear.FRand());
        const FVector Centre((X0+X1)*.5,(Y0+Y1)*.5,Z);
        const FVector Rectangle[]={{X0,Y0,Z},{X1,Y0,Z},{X1,Y1,Z},{X0,Y1,Z}};
        TArray<FVector,TInlineAllocator<8>> Edges;
        for(int32 K=0;K<4;++K)
        {
            const FVector P=Rectangle[K];
            const double Cut=(P.X==15. || P.X==-364.) && FMath::Abs(P.Y)==232. ? 70. : 0.;
            if(Cut>0.)
            {
                Edges.Add(P+(Rectangle[(K+3)%4]-P).GetSafeNormal()*Cut);
                Edges.Add(P+(Rectangle[(K+1)%4]-P).GetSafeNormal()*Cut);
            }
            else Edges.Add(P);
        }
        for(int32 K=0;K<Edges.Num();++K)
        {
            const FVector A=Edges[K], B=Edges[(K+1)%Edges.Num()];
            const FVector Outside=FVector::CrossProduct((B-A).GetSafeNormal(),Up);
            const float Light=.95f+.28f*float(Outside.X);
            const double Nick=Wear.FRandRange(.24f,.71f);
            const double Scar=Wear.FRand()>.65f ? Wear.FRandRange(.49f,2.16f) : 0.;
            const int32 Cuts=Scar>0. ? 4 : 1;
            FPt Prior[4]{};
            for(int32 J=0;J<=Cuts;++J)
            {
                const double T=J==0 ? 0. : J==Cuts ? 1. : Nick+.075*(J-2);
                const double Chip=J==2 ? Scar : 0.;
                const FVector P=A+(B-A)*T, In=(Centre-P).GetSafeNormal();
                const FPt Strip[]={
                    V(P+In*.31-Up*7.,Soot,.27),
                    V(P+In*.31-Up*(1.46+.44*Chip),Shade(Tint,.35f),.49),
                    V(P+In*(1.72+Chip),Shade(Tint,Light),.88),
                    V(P+In*(3.91+Chip),Tint)
                };
                if(J)
                {
                    for(int32 I=1;I<4;++I)
                        Path.Face(Prior[I-1],Strip[I-1],Strip[I],Prior[I]);
                    Fan(V(Centre,Tint),Prior[3],Strip[3],Slate);
                }
                for(int32 I=0;I<4;++I) Prior[I]=Strip[I];
            }
        }
    };
    Flag(-176.,-16.,-80.,80.,true);
    Flag(-16.,9.86,-92.,92.);
    Flag(-364.,-269.,-80.,19.);
    Flag(-364.,-269.,19.,80.);
    Flag(-269.,-176.,-80.,-14.);
    Flag(-269.,-176.,-14.,80.);
    for(double Sign : {-1.,1.})
    {
        const auto SideFlag=[&](double A,double B,double C,double D)
        {
            Flag(A,B,Sign>0. ? C : -D,Sign>0. ? D : -C);
        };
        SideFlag(-364.,-245.,80.,145.);
        SideFlag(-245.,-136.,80.,145.);
        SideFlag(-136.,-16.,80.,145.);
        SideFlag(-16.,15.,92.,145.);
        SideFlag(-364.,-264.,145.,232.);
        SideFlag(-264.,-157.,145.,232.);
        SideFlag(-157.,-77.,145.,232.);
        SideFlag(-77.,15.,145.,232.);
    }

    // Flank the level sill all the way past the swept tips. These two
    // abutments support the hinge posts and close the view under the leaves.
    for (double Sign : {-1.,1.})
    {
        const auto Seat=[&](double A,double B,double C,double D)
        {
            Flag(A,B,Sign>0. ? C : -D,Sign>0. ? D : -C);
        };
        Seat(15.,88.,93.,159.);
        Seat(88.,159.,93.,159.);
        Seat(159.,206.,93.,127.);
        const FVector2D Plan[]={{11.,88.},{206.,88.},{206.,127.},{159.,127.},{159.,159.},{11.,159.}};
        const auto Plinth=[&](FVector2D P,double Z,double Lip,FStone Colour)
        {
            const FVector2D Q=FVector2D(98.,111.)+(P-FVector2D(98.,111.))*Lip;
            return V(FVector(Q.X,Q.Y*Sign,Z),Colour,.63);
        };
        const FCornice Layers[]={{-6.,1.,Slate,Soot},{-10.,1.,Gold,Ochre},{-13.,1.,Slate,SlateGrey},
                                {-33.,.97,Slate,Dark},{-36.,.97,Bronze,Oxide},{-69.,.9,Slate,Soot}};
        for(int32 K=0;K<6;++K)
        {
            const FVector2D A=Plan[K],B=Plan[(K+1)%6];
            Fan(Plinth({98.,111.},-6.,1.,Soot),Plinth(A,-6.,1.,Soot),Plinth(B,-6.,1.,Soot),Slate);
            for (int32 J=1;J<int32(UE_ARRAY_COUNT(Layers));++J)
            {
                const auto& P=Layers[J-1]; const auto& Q=Layers[J];
                Path.Face(Plinth(A,P.Z,P.Setback,P.Colour),Plinth(B,P.Z,P.Setback,P.Colour),
                          Plinth(B,Q.Z,Q.Setback,Q.Colour),Plinth(A,Q.Z,Q.Setback,Q.Colour),Q.Finish);
            }
        }
    }

    // Cast dial set into the central flag. Different heights on the lips and
    // seats keep the castings legible from either eye without coplanar faces.
    const FVector Centre(-96.,0.,-1.6);
    Path.Grain=FVector2D(.14,.29);
    const auto Polar=[](double A){return FVector(FMath::Cos(A),FMath::Sin(A),0.);};
    struct FSeat {double Radius,Height,Finish; FStone Colour;};
    const FSeat Dial[]={
        {.01,.79,Gold,Edge}, {8.,.66,Gold,Ochre}, {11.,.36,Gold,Edge},
        {12.,.14,Bronze,Oxide}, {14.,.14,Bronze,Oxide}, {15.,.42,Gold,Edge},
        {16.,-.24,Bronze,Soot}, {55.,-.24,Slate,Soot}, {56.,.39,Bronze,Ochre},
        {57.,.42,Gold,Edge}, {58.,.15,Bronze,Oxide}, {66.,.15,Bronze,Oxide},
        {67.,.41,Gold,Ochre}, {68.4,.4,Gold,Edge}, {69.,-.18,Bronze,Soot},
        {72.,-.18,Slate,Soot}, {72.4,.28,Bronze,Ochre}, {73.3,.27,Gold,Edge},
        {74.,-.20,Bronze,Dark}
    };
    constexpr int32 Segments=64;
    for(int32 K=0;K<Segments;++K)
    {
        const auto P=[&](int32 I,const FSeat& Seat)
        {
            const double Angle=Tau*I/Segments;
            return V(Centre+Polar(Angle)*Seat.Radius+Up*Seat.Height,
                     Shade(Seat.Colour,.82f+.16f*float(FMath::Sin(Angle*5.))),.91);
        };
        for(int32 I=1;I<int32(UE_ARRAY_COUNT(Dial));++I)
        {
            const auto& A=Dial[I-1];
            const auto& B=Dial[I];
            if(A.Height<0. && B.Height<0.) continue;
            Path.Face(P(K,A),P(K,B),P(K+1,B),P(K+1,A),B.Finish);
        }
        if(K%8==0)
            Path.Rivet(Centre+Polar(Tau*K/Segments)*62.+Up*.15);
        else
        {
            const double A=Tau*K/Segments, L=K%4==0 ? 59. : 61.;
            const auto Tick=[&](double R,double D)
            {
                return V(Centre+Polar(A+D)*R+Up*.32,Ochre,.86);
            };
            Path.Face(Tick(L,-.011),Tick(65.,-.011),Tick(65.,.011),Tick(L,.011),Gold);
        }
    }

    // Chased cloud hooks and the secondary tapered rays share one flowing
    // tangent. Each stroke is an actual two-sided bevel with a worn crest.
    for(int32 K=0;K<8;++K)
    {
        const FVector X=Polar(Tau*K/8.), Y=FVector::CrossProduct(Up,X);
        const auto Stamp=[&](double A,double B){return Centre+X*A+Y*B;};
        const auto Stroke=[&](int32 Steps, auto Curve, double Width)
        {
            FPt Prior[3]{};
            for(int32 J=0;J<=Steps;++J)
            {
                const double T=double(J)/Steps;
                const FVector P=Curve(T);
                const FVector N=FVector::CrossProduct(Up,Curve(T+.001)-Curve(T-.001)).GetSafeNormal();
                const double R=.11+Width*FMath::Sin(UE_DOUBLE_PI*T)*(.96-.42*T);
                const FPt Cut[]={
                    V(P-N*R-Up*.16,Oxide,.52),
                    V(P+Up*(.21+.17*R),Shade(Edge,.85f+.15f*float(N.X)),.94),
                    V(P+N*R-Up*.16,Ochre,.77)
                };
                if(J)
                {
                    Path.Face(Prior[0],Cut[0],Cut[1],Prior[1],Bronze);
                    Path.Face(Prior[1],Cut[1],Cut[2],Prior[2],Gold);
                }
                for(int32 I=0;I<3;++I) Prior[I]=Cut[I];
            }
        };
        Stroke(34,[&](double T)
        {
            if(T<.32)
            {
                const double A=T/.32, B=1.-A;
                return Stamp(17.,-3.)*(B*B*B)+Stamp(26.,-4.)*(3.*A*B*B)
                    +Stamp(22.,14.)*(3.*A*A*B)+Stamp(38.,12.8)*(A*A*A);
            }
            const double U=(T-.32)/.68, A=Tau*(.25-1.38*U);
            return Stamp(38.,3.)+(X*FMath::Cos(A)+Y*FMath::Sin(A))*(9.8-8.9*U);
        },2.13);
        Stroke(12,[&](double T)
        {
            const double U=1.-T;
            return Stamp(26.,-9.)*(U*U*U)+Stamp(37.,-10.)*(3.*T*U*U)
                +Stamp(52.,-2.)*(3.*T*T*U)+Stamp(53.,10.)*(T*T*T);
        },1.17);
    }
    Path.Grain=GrainBefore;
}
