// Built once in the same centimetre frame as the two cast leaves. The gate
// travels as a unit, then only the leaves turn. No section is attached to a leaf.
void BuildBronzeFrame(FTemplePath& Path)
{
    using FP=FTemplePath::FPoint;
    constexpr double Tau=2.*UE_DOUBLE_PI;
    constexpr double Rock=FTemplePath::Slate, Bronze=FTemplePath::Alloy, Gold=FTemplePath::Brass;
    const FStone Ink(.041f,.047f,.043f), Jade(.101f,.183f,.149f), Night(.037f,.058f,.055f);
    const FStone Oxide(.139f,.202f,.161f), Brass(.592f,.308f,.087f), Honey(.969f,.567f,.193f);
    const FStone Coal(.129f,.149f,.158f), Rust(.24f,.143f,.061f), Pale(.382f,.332f,.225f);
    const FVector Up(0.,0.,1.), Front(-1.,0.,0.), Across(0.,1.,0.);
    const auto P=[](FVector At,FStone Colour,double Light)
    {
        return FP{At,Shade(Colour,float(Light)),FMath::Clamp(Light,.18,1.)};
    };
    const int32 Start=Path.Indices.Num();
    Path.Grain=FVector2D(.37,.29);

    // Revolved stepped castings. The alternating arrises and dark reveals
    // stay distinct even in unlit mobile rendering.
    struct FTurn { double Along,Radius,Finish; FStone Tint; };
    const auto Lathe=[&](FVector O,FVector Axis,FVector U,FVector V,const auto& Turns,int32 Sides)
    {
        for(int32 I=0;I<Sides;++I)
        {
            const double Angle=Tau*(I+.5)/Sides;
            const FVector D=U*FMath::Cos(Angle)+V*FMath::Sin(Angle);
            const double Exposure=.81+.13*D.Z-.21*D.X-.084*D.Y+.028*FMath::Cos(Angle*4.);
            const auto Sample=[&](int32 K,const FTurn& T)
            {
                const double A=Tau*K/Sides;
                return P(O+Axis*T.Along+(U*FMath::Cos(A)+V*FMath::Sin(A))*T.Radius,T.Tint,Exposure);
            };
            for(int32 J=1;J<int32(UE_ARRAY_COUNT(Turns));++J)
            {
                const FTurn& A=Turns[J-1]; const FTurn& B=Turns[J];
                const FP UL=Sample(I,A), UR=Sample(I+1,A), LL=Sample(I,B), LR=Sample(I+1,B);
                if (A.Radius==0.) Path.Face(UL,LR,LL,LL,B.Finish,false,true);
                else if (B.Radius==0.) Path.Face(UL,UR,LR,LR,B.Finish,false,true);
                else Path.Face(UL,UR,LR,LL,B.Finish);
            }
        }
    };
    // The front of a recessed key panel and the crown of the roundel carry
    // die coordinates. Only these faces use the normal/coverage atlas.
    const auto SetUV=[&](FVector2D A,FVector2D B,FVector2D C,FVector2D D)
    {
        const int32 I=Path.UV.Num()-4;
        Path.UV[I]=A; Path.UV[I+1]=B; Path.UV[I+2]=C; Path.UV[I+3]=D;
    };
    const FTurn Boss[]={{-.9,0.,Bronze,Ink},{-.8,3.65,Bronze,Night},{.27,3.65,Bronze,Rust},
        {.59,3.23,Gold,Brass},{.59,2.91,Bronze,Ink},{1.48,2.51,Bronze,Brass},
        {2.36,1.6,Gold,Honey},{2.61,0.,Bronze,Brass}};
    // A solid pier broadens into a foot and a projecting capital. The inner
    // corner never enters the volume swept by a leaf, even at full travel.
    struct FBed { double H,Y,X,Bevel,Metal; FStone Tint; };
    const FBed Pier[]={
        {-14.,29.,25.,4.,Bronze,Night},{-12.,31.,27.,4.,Bronze,Rust},
        {-7.,31.,27.,4.,Bronze,Jade},{-6.,31.,27.,4.,Gold,Brass},
        {-4.,29.,26.,4.,Bronze,Night},{-3.,29.,26.,4.,Bronze,Ink},
        {-1.1,30.,27.,5.,Bronze,Pale},{4.,30.,27.,5.,Bronze,Rust},
        {5.,29.,26.,4.,Gold,Brass},{6.,26.,23.,4.,Bronze,Night},
        {9.,26.,23.,3.,Bronze,Oxide},{13.,24.,21.,3.,Bronze,Jade},
        {15.,24.,21.,3.,Bronze,Ink},{16.,26.,23.,3.,Gold,Brass},
        {19.,26.,23.,3.,Bronze,Rust},{20.,24.,21.,3.,Bronze,Ink},
        {50.,24.,21.,3.,Bronze,Jade},{52.,26.,23.,3.,Bronze,Brass},
        {55.,26.,23.,3.,Bronze,Rust},{56.,23.,20.,3.,Bronze,Night},
        {60.,22.,19.,3.,Bronze,Night},{61.,23.,20.,3.,Gold,Brass},
        {63.,23.,20.,3.,Bronze,Rust},{65.,22.,19.,3.,Bronze,Ink},
        {75.,22.,19.,3.,Bronze,Jade},{145.,22.,19.,3.,Bronze,Oxide},
        {236.,22.,19.,3.,Bronze,Jade},{280.,22.,19.,3.,Bronze,Night},
        {282.,23.,20.,3.,Gold,Brass},{284.,23.,20.,3.,Bronze,Rust},
        {285.,22.,19.,3.,Bronze,Ink},{289.,22.,19.,3.,Bronze,Jade},
        {294.,25.,22.,3.,Bronze,Oxide},{295.,27.,24.,4.,Gold,Brass},
        {299.,27.,24.,4.,Bronze,Rust},{301.,25.,22.,3.,Bronze,Ink},
        {323.,25.,22.,3.,Bronze,Jade},{326.,27.,24.,3.,Gold,Brass},
        {329.,27.,24.,3.,Bronze,Rust},{330.,25.,21.,3.,Bronze,Ink},
        {334.,25.,21.,3.,Bronze,Jade},{341.,32.,28.,5.,Bronze,Pale},
        {342.,32.,28.,5.,Gold,Brass},{347.,32.,28.,5.,Bronze,Rust},
        {348.,30.,26.,4.,Bronze,Night}
    };
    const FTurn Bearing[]={
        {-16.,0.,Gold,Brass},{-14.8,2.56,Gold,Honey},{-12.,3.08,Bronze,Rust},
        {-11.8,4.73,Gold,Brass},{-10.67,5.2,Gold,Honey},{-8.14,5.16,Bronze,Rust},
        {-7.,4.44,Bronze,Night},{-5.,4.57,Gold,Brass},{5.,4.57,Bronze,Oxide},
        {7.,4.44,Bronze,Night},{8.,5.16,Gold,Honey},{10.62,5.2,Bronze,Rust},
        {11.92,4.63,Gold,Brass},{12.,3.,Bronze,Night},{14.61,3.,Bronze,Brass},{16.,0.,Gold,Honey}
    };

    for(double S : {-1.,1.})
    {
        const FVector Out=Across*S;
        const auto Corner=[&](const FBed& Q,int32 K)
        {
            const double X=Q.X,Y=Q.Y,D=Q.Bevel;
            // At 86 degrees the outside corner reaches |Y|=139.45.
            // Return the rear face behind a notch from x=-7.4 to |Y|=141.5.
            const FVector2D C[]={{-X,-Y+D},{-X+D,-Y},{5.,-Y},{6.6,-Y+1.6},
                                 {6.6,-11.5},{X-2.,-11.5},{X,-9.5},{X,Y-D},{X-D,Y},{-X+D,Y},{-X,Y-D}};
            const FVector2D V=C[K%11];
            return P(FVector(V.X-14.,(153.+V.Y)*S,Q.H),Q.Tint,
                (K%11==0 || K%11==10) ? .95 : .67);
        };
        for(int32 K=0;K<11;++K)
        {
            const FP Bed=P(FVector(-17.,153.*S,-14.),Ink,.45);
            Path.Face(Corner(Pier[0],K),Corner(Pier[0],K+1),Bed,Bed,Bronze,false,true);
            const FP Cap=P(FVector(-17.,153.*S,348.),Night,.68);
            const FBed& Upper=Pier[UE_ARRAY_COUNT(Pier)-1];
            Path.Face(Corner(Upper,K),Corner(Upper,K+1),Cap,Cap,Bronze,false,true);
            for(int32 J=1;J<int32(UE_ARRAY_COUNT(Pier));++J)
                Path.Face(Corner(Pier[J-1],K),Corner(Pier[J-1],K+1),
                          Corner(Pier[J],K+1),Corner(Pier[J],K),Pier[J].Metal);
        }

        // One continuous panel with a deep reveal and a rubbed edge. The
        // thunder meander returns at the mitres instead of floating on the face.
        const auto Panel=[&](double L,double H,double Back,double W,int32 Motifs)
        {
            const auto At=[&](int32 K,double R,double Relief,FStone Colour,double Light)
            {
                return P(FVector(Back-Relief,S*(153.+(K==0||K==3 ? -1. : 1.)*(W+R)),
                        (K<2 ? L-R : H+R)),Colour,Light);
            };
            const FTurn Edges[]={{0.,.17,Bronze,Ink},{.76,1.61,Bronze,Night},
                {1.21,1.93,Gold,Brass},{1.96,1.93,Bronze,Rust},{2.38,1.45,Gold,Brass},
                {3.64,1.28,Bronze,Oxide},{4.43,-.48,Bronze,Night}};
            for(int32 K=0;K<4;++K)
                for(int32 J=1;J<int32(UE_ARRAY_COUNT(Edges));++J)
                {
                    auto V=[&](int32 Q,int32 A)
                    {
                        const FTurn& T=Edges[Q];
                        return At(A%4,T.Along,T.Radius,T.Tint,A%4==3 ? .73 : 1.);
                    };
                    Path.Face(V(J-1,K),V(J-1,K+1),V(J,K+1),V(J,K),Edges[J].Finish);
                }
            for(int32 I=0;I<Motifs;++I)
            {
                const double Bottom=FMath::Lerp(L,H,double(I)/Motifs);
                const double Top=FMath::Lerp(L,H,double(I+1)/Motifs);
                auto V=[&](double Side,double Z)
                {
                    return P(FVector(Back-.2,S*(153.+Side*W),Z),Jade,.9);
                };
                if (Motifs==1)
                {
                    Path.Face(V(-1.,Bottom),V(-1.,Top),V(1.,Top),V(1.,Bottom),Bronze);
                    for (double D : {-1.,0.,1.})
                        Lathe(FVector(Back-.31,(153.+D*8.63)*S,(L+H)*.5),Front,Out,Up,Boss,12);
                }
                else
                {
                    Path.Face(V(-1.,Bottom),V(-1.,Top),V(1.,Top),V(1.,Bottom),S<0. ? 5. : 6.);
                    SetUV({.502,.046},{.998,.046},{.998,.304},{.502,.304});
                }
            }
        };
        Panel(73.,272.,-33.,11.9,2);
        Panel(26.,44.,-35.,13.6,1);
        Panel(306.,318.,-36.,14.,1);
        // The carved inner stop runs down the face of the frame. Its back
        // reaches the column only outside the measured sweep of either leaf.
        const FTurn Rebate[]={
            {116.2,-21.8,Bronze,Ink},{116.2,-25.4,Bronze,Oxide},
            {117.1,-26.7,Gold,Honey},{118.8,-26.7,Bronze,Brass},{119.6,-25.,Bronze,Ink},
            {120.7,-25.,Bronze,Ink},{121.6,-29.,Bronze,Oxide},{123.1,-30.,Gold,Honey},
            {124.9,-30.,Bronze,Rust},{126.,-28.3,Gold,Brass},{127.6,-27.8,Bronze,Ink},
            {146.4,-27.8,Bronze,Jade},{148.,-29.,Bronze,Rust},{149.3,-30.37,Gold,Honey},
            {151.3,-30.37,Bronze,Brass},{153.1,-28.,Bronze,Oxide},{153.1,7.,Rock,Coal},
            {141.2,7.,Rock,Coal},{141.2,-6.95,Bronze,Night},{120.3,-6.95,Bronze,Ink},
            {118.8,-9.,Bronze,Rust},{118.8,-19.5,Bronze,Ink},{116.2,-21.8,Bronze,Ink}
        };
        const auto Edge=[&](const FTurn& Q,double H)
        {
            return P(FVector(Q.Radius,Q.Along*S,H),Q.Tint,.83+.11*FMath::Cos((H-160.)*.017));
        };
        for(int32 K=1;K<int32(UE_ARRAY_COUNT(Rebate));++K)
        {
            const FTurn& A=Rebate[K-1]; const FTurn& B=Rebate[K];
            Path.Face(Edge(A,-1.55),Edge(B,-1.55),Edge(B,347.),Edge(A,347.),B.Finish);
            const FP Bed=P(FVector(-23.,142.*S,-1.55),Ink,.47);
            Path.Face(Edge(A,-1.55),Edge(B,-1.55),Bed,Bed,Rock,false,true);
        }

        // Cast knuckles hug the true pin axis. Both hinge yokes are wholly in
        // front of the sweep. Three webs tie each pivot back to the jamb.
        const FTurn Axle[]={{0.,0.,Bronze,Ink},{0.,2.78,Bronze,Rust},
                            {345.,2.78,Bronze,Oxide},{345.,0.,Bronze,Rust}};
        Lathe(FVector(-6.5,118.8*S,0.),Up,Front,Out,Axle,10);
        for(double H : {32.,172.,312.})
        {
            const FVector Pin(-6.5,118.8*S,H);
            Lathe(Pin,Up,Front,Out,Bearing,12);
            const FTurn Web[]={{.0,2.57,Bronze,Brass},{4.25,4.18,Gold,Honey},
                               {6.,3.86,Bronze,Rust},{18.,4.51,Bronze,Oxide},
                               {20.,6.4,Gold,Brass},{24.,7.56,Bronze,Rust},
                               {28.,7.76,Bronze,Jade}};
            Lathe(Pin+Front*6.2,Out,Front,Up,Web,8);
        }
    }

    // This continuous threshold closes the underside while the gate approaches.
    // Its top sits below the door, above the landing, without coplanar faces.
    const FTurn Sill[]={{6.,-14.,Bronze,Ink},{6.,-2.,Bronze,Night},
        {4.,-.7,Gold,Brass},{2.,-.7,Bronze,Rust},{1.,-1.,Bronze,Night},
        {-14.,-1.,Bronze,Oxide},{-16.,-.68,Gold,Brass},{-17.,-.68,Bronze,Rust},
        {-18.,-1.47,Bronze,Ink},{-22.,-2.,Bronze,Jade},{-23.,-4.,Gold,Brass},
        {-23.,-5.5,Bronze,Rust},{-21.,-6.5,Bronze,Ink},{-21.,-11.,Bronze,Jade},
        {-23.,-12.,Bronze,Rust},{-23.,-14.,Bronze,Night},{6.,-14.,Bronze,Ink}};
    for(int32 J=1;J<int32(UE_ARRAY_COUNT(Sill));++J)
    {
        auto V=[&](int32 K,double D)
        {
            const FTurn& Q=Sill[K];
            return P(FVector(Q.Along,D,Q.Radius),Q.Tint,.86);
        };
        // Ends are housed within the two solid plinths.
        Path.Face(V(J-1,-153.),V(J-1,153.),V(J,153.),V(J,-153.),Sill[J].Finish);
    }

    // The keystone is borne on a deep beam. Its lower shoulder stays level at
    // the soffit. Only the higher courses and their gilded lips sweep skyward.
    struct FLip { double X,Z,Width,Rise,Finish; FStone Tint; };
    const FLip Beam[]={
        {13.,345.,170.,0.,Rock,Night},{-22.,345.,170.,0.,Rock,Ink},
        {-22.,341.,169.,0.,Bronze,Oxide},{-27.,341.,169.,0.,Bronze,Rust},
        {-28.,342.5,169.,0.,Gold,Honey},{-28.,344.,169.,0.,Bronze,Brass},
        {-25.5,345.42,169.,0.,Bronze,Night},{-25.5,348.,169.,0.,Bronze,Oxide},
        {-30.,350.5,173.,1.,Bronze,Rust},{-31.5,351.,173.,1.,Gold,Honey},
        {-31.5,353.,173.,1.,Bronze,Brass},{-30.,354.,173.,1.,Bronze,Night},
        {-29.,355.,173.,1.,Bronze,Ink},{-29.,372.,173.,5.,Bronze,Jade},
        {-32.,373.,174.,6.,Gold,Brass},{-32.,374.8,174.,6.,Gold,Honey},
        {-30.,375.8,174.,6.,Bronze,Rust},{-30.,377.3,174.,6.,Bronze,Ink},
        {-34.,378.4,179.,8.,Bronze,Jade},{-38.,381.,182.,11.,Bronze,Oxide},
        {-39.,382.5,184.,13.,Gold,Honey},{-39.,384.3,185.,15.,Bronze,Brass},
        {-37.,385.6,185.,15.,Gold,Honey},{-31.,386.,185.,15.,Bronze,Night},
        {-15.,391.,182.,15.,Bronze,Jade},{-11.,391.3,182.,15.,Gold,Brass},
        {-8.,391.,182.,15.,Gold,Honey},{10.,386.,185.,15.,Bronze,Jade},
        {17.,384.,185.,15.,Gold,Brass},{17.,382.,184.,13.,Bronze,Rust},
        {13.,377.,175.,6.,0.,Oxide},{13.,345.,170.,0.,Rock,Night}
    };
    const auto Eave=[](double T)
    {
        const double U=FMath::Max(0.,(FMath::Abs(T)-.44)/.56);
        return U*U*U;
    };
    constexpr int32 Bays=32;
    const auto Mould=[&](int32 J,int32 I)
    {
        const FLip& B=Beam[I];
        const double T=2.*J/Bays-1.;
        const double Exposure=.81+.21*FMath::Abs(T)+.046*FMath::Cos(T*32.);
        return P(FVector(B.X,T*B.Width,B.Z+Eave(T)*B.Rise),B.Tint,Exposure);
    };
    for (int32 I=1;I<int32(UE_ARRAY_COUNT(Beam));++I)
    {
        for (int32 K=0;K<Bays;++K)
            Path.Face(Mould(K,I-1),Mould(K+1,I-1),Mould(K+1,I),Mould(K,I),Beam[I].Finish);
        for (int32 K : {0,Bays})
        {
            const FP Tip=P(FVector(-5.,K ? 172. : -172.,366.),Rust,.79);
            Path.Face(Mould(K,I-1),Mould(K,I),Tip,Tip,Bronze,false,true);
        }
    }
    // The lintel is a single pair of outstretched wings. Broad overlapping
    // flight feathers in shallow relief taper into cut tips below the eaves.
    for(double S : {-1.,1.})
    {
        const FVector Out=Across*S;
        for(int32 I=0;I<4;++I)
        {
            const double Reach=136.-I*19.;
            const double End=371.9-I*4.7+Eave(Reach/173.)*4.;
            FP Last[6]{};
            for(int32 J=0;J<=20;++J)
            {
                const double T=double(J)/20.;
                const double Y=22.+(Reach-22.)*T;
                const double Thickness=.08+FMath::Pow(1.-T,.63)*(1.+2.6*FMath::Sin(UE_DOUBLE_PI*T));
                const double Z=FMath::Lerp(369.8-I*3.9,End,T)-2.23*FMath::Sin(UE_DOUBLE_PI*T);
                const FVector Q(-29.25,S*Y,Z);
                const double Rise=1.-T*T;
                auto F=[&](double H,double D,FStone Tint,double A)
                {
                    return P(Q+Up*(H*Thickness)+Front*(D*Rise-.38),Tint,A);
                };
                const FP R[]={F(-1.05,0.,Ink,.43),F(-.74,1.51,Rust,.76),F(.08,2.5,Jade,1.),
                              F(.29,2.63,Brass,1.),F(.81,1.95,Pale,.98),F(1.,0.,Night,.47)};
                for(int32 K=0;K<6;++K)
                {
                    if(J && K) Path.Face(Last[K-1],Last[K],R[K],R[K-1],K==3 ? Gold : Bronze);
                }
                for(int32 K=0;K<6;++K) Last[K]=R[K];
            }
        }
        for(double Y : {143.,159.})
            Lathe(FVector(-29.4,Y*S,363.+Eave(Y/173.)*4.),Front,Out,Up,Boss,16);
    }

    // Deep, dark recess under the polished rim. In the centre a convex
    // medallion carries the same three-legged crow as the project's seal.
    const FVector Sun(-44.,0.,373.);
    const FTurn Dial[]={
        {-18.,0.,Bronze,Ink},{-18.,28.,Bronze,Ink},{-5.,31.,Bronze,Night},
        {-3.,32.,Bronze,Jade},{-2.,32.,Gold,Brass},{-.5,31.,Bronze,Rust},
        {-.5,30.,Bronze,Ink},{.5,29.7,Bronze,Oxide},{1.3,29.,Gold,Honey},
        {1.3,28.46,Bronze,Brass},{.4,27.8,Bronze,Rust},{.18,27.53,Bronze,Ink},
        {.18,26.92,Bronze,Night},{.6,26.82,Gold,Brass},{.6,26.45,Bronze,Rust},
        {.34,26.34,Bronze,Night},{.34,25.,Bronze,Ink}};
    Lathe(Sun,Front,Across,Up,Dial,64);
    constexpr int32 Segments=64,Rows=7;
    for(int32 K=0;K<Segments;++K)
    {
        auto XY=[](int32 A,int32 J)
        {
            const double Phase=2.*UE_DOUBLE_PI*A/Segments;
            return FVector2D(FMath::Cos(Phase),FMath::Sin(Phase))*(double(J)/Rows);
        };
        auto Mark=[&](FVector2D Q)
        {
            const double R=Q.SizeSquared();
            return P(Sun+Across*(Q.X*26.4)+Up*(Q.Y*26.4)+Front*(.5+2.8*(1.-R)),
                     Jade,1.-.18*R);
        };
        auto UV=[](FVector2D Q){return FVector2D(.25+.249*Q.X,.5-.498*Q.Y);};
        for(int32 J=1;J<=Rows;++J)
        {
            const FVector2D A=XY(K,J),B=XY(K+1,J),C=XY(K+1,J-1),D=XY(K,J-1);
            Path.Face(Mark(A),Mark(B),Mark(C),Mark(D),4.,false,J==1);
            if (J==1)
            {
                const int32 I=Path.UV.Num()-3;
                Path.UV[I]=UV(A); Path.UV[I+1]=UV(B); Path.UV[I+2]=UV(C);
            }
            else SetUV(UV(A),UV(B),UV(C),UV(D));
        }
    }
    check(Path.Indices.Num()-Start<=16000*3);
    (void)Start;
}
