// One solid parapet per side in the same batch as the stair. Coordinates are
// measured in centimetres from the threshold. The floor stays 186 cm wide.
void BuildTerrace(FTemplePath& Path)
{
    using FPt = FTemplePath::FPoint;
    constexpr double Slate=FTemplePath::Slate, Gilt=FTemplePath::Brass, Alloy=FTemplePath::Alloy;
    constexpr double Relief=0.;
    const FStone Basalt(.217f,.246f,.258f), Stone(.396f,.377f,.335f);
    const FStone Rim(.685f,.546f,.349f), Gold(.843f,.424f,.122f);
    const FStone Copper(.157f,.163f,.124f), Deep(.059f,.053f,.055f);
    const FStone Seat(.101f,.105f,.112f), Honey(.471f,.236f,.078f);
    const int32 First=Path.Indices.Num();
    const FVector2D OldGrain=Path.Grain;

    struct FSpan { double X,Half,H,Scale; };
    // H is the interpolated line of the nosings underneath each pedestal.
    const FSpan Piers[]={
        {231.,111.,27.,1.}, {557.,111.,69.,.91},
        {882.,111.,113.,.84}, {1220.,111.,158.,.76},
        {1410.,127.,171.,.73}, {1690.,179.,181.,.69}
    };

    // Cross-section of deep wall, recessed band, rain groove, bronze string
    // and rounded coping. The return below the stairs seats in the bridge bed.
    struct FFold { double Across,Z; FStone Tint; double Finish; };
    const FFold Profile[]={
        {-24.,-46.,Deep,Slate},{-24.,-10.,Seat,Slate},
        {-18.6,-9.,Seat,Slate},{-18.6,6.,Basalt,Slate},
        {-17.4,8.,Stone,Slate},{-14.8,9.,Basalt,Slate},
        {-13.,11.,Seat,Slate},{-12.8,13.,Copper,Alloy},
        {-12.,15.,Stone,Relief},{-12.,25.,Stone,Relief},
        {-12.6,26.,Deep,Slate},{-15.,27.,Honey,Alloy},
        {-15.,28.2,Rim,Gilt},{-14.3,29.,Seat,Slate},
        {-16.,30.,Basalt,Slate},{-16.4,32.,Stone,Slate},
        {-14.,35.5,Stone,Slate},{-9.,37.,Rim,Slate},
        {3.,37.5,Stone,Slate},{10.,36.,Stone,Slate},
        {15.,32.,Basalt,Slate},{15.,29.,Basalt,Slate},
        {12.,27.,Honey,Alloy},{12.,13.,Stone,Relief},
        {16.,9.,Basalt,Slate},{16.,3.,Seat,Slate},
        {14.,-25.,Basalt,Slate},{6.,-45.,Deep,Slate},{-11.,-51.,Deep,Slate}
    };
    for (double Side : {-1.,1.})
    {
        Path.Grain=FVector2D(.31*Side,.59);
        FPt Prior[UE_ARRAY_COUNT(Profile)]{};
        auto Section=[&](double X,double Y,double H,double HeightScale,double ShadeAtPier,bool bFirst,bool bLast)
        {
            FPt Now[UE_ARRAY_COUNT(Profile)]{};
            for (int32 I=0; I<int32(UE_ARRAY_COUNT(Profile)); ++I)
            {
                const FFold& F=Profile[I];
                const double Top=H+FMath::Min(F.Z,F.Z*HeightScale);
                const float Light=float(ShadeAtPier*(F.Across>11.?.58:F.Z<12.?.74:1.));
                Now[I]={FVector(X,Side*(Y+F.Across),Top),Shade(F.Tint,Light),.95*ShadeAtPier};
            }
            const FPt Hub{FVector(X,Side*Y,H+4.),Basalt,.67};
            for (int32 I=0;I<int32(UE_ARRAY_COUNT(Profile));++I)
            {
                const int32 J=(I+1)%int32(UE_ARRAY_COUNT(Profile));
                if (!bFirst)
                    Path.Face(Prior[I],Prior[J],Now[J],Now[I],Profile[J].Finish,Side<0.);
                if (bFirst || bLast)
                    Path.Face(Now[I],Now[J],Hub,Hub,Slate,bFirst==(Side<0.),true);
            }
            for (int32 I=0;I<int32(UE_ARRAY_COUNT(Profile));++I) Prior[I]=Now[I];
        };
        // The chamfered end rises out of the abutment, well past the hinge.
        const int32 RampStart=Path.Positions.Num();
        Section(132.,111.,-4.,.05,.41,true,false);
        Section(158.,111.,4.,.13,.67,false,false);
        Section(169.,111.,10.,.36,.96,false,false);
        Section(186.,111.,18.,.75,1.,false,false);
        Section(201.,111.,21.,.91,.92,false,false);
        Section(213.,111.,24.,.98,.44,false,false);
        Section(Piers[0].X,Piers[0].Half,Piers[0].H,1.,.35,false,false);
        Path.MarkBlocker(RampStart,Piers[0].X-15.,Piers[0].H+81.*Piers[0].Scale);
        for (int32 I=1;I<int32(UE_ARRAY_COUNT(Piers));++I)
        {
            const int32 RunStart=Path.Positions.Num();
            const FSpan& A=Piers[I-1];
            const FSpan& B=Piers[I];
            auto Run=[&](double T,double Light)
            {
                const double Bend=T*(1.-T);
                const double Scale=FMath::Lerp(A.Scale,B.Scale,T)*(1.-1.18*Bend);
                Section(FMath::Lerp(A.X,B.X,T),FMath::Lerp(A.Half,B.Half,T),
                        FMath::Lerp(A.H,B.H,T),Scale,Light,false,
                        I==int32(UE_ARRAY_COUNT(Piers))-1 && T==1.);
            };
            // Narrow occlusion at each mortise bleeds into the lit rail.
            if (I<=3) Run(.055,.41);
            Run(.10,.93);
            Run(.50,1.);
            Run(.90,.91);
            if (I<=3) Run(.945,.39);
            Run(1.,.32);
            // Only the parallel rail has a newel directly up-sun.
            if (I<=3) Path.MarkBlocker(RunStart,B.X-15.,B.H+81.*B.Scale);
        }
    }

    // Chamfered stone newels rise through the coping. Leave both the collar
    // above the mortise and the hip of the cap proud of the shaft. The shadow
    // beneath the drip edge is baked into the section, including on mobile.
    struct FCourse { double Z,Half,Cut,AO; FStone Tint; double Finish; };
    const FStone Patina(.054f,.14f,.118f), Worn(.524f,.48f,.397f);
    const FCourse Post[]={
        {-54.,18.7,3.,.32,Deep,Slate},{-9.,20.4,3.,.46,Seat,Slate},
        {4.,20.4,3.,.72,Basalt,Slate},{6.,18.5,2.8,.96,Worn,Slate},
        {8.,17.8,2.6,.52,Basalt,Slate},{30.,17.8,2.6,.86,Stone,Relief},
        {36.,17.8,2.6,.51,Seat,Slate},{38.,18.7,3.1,.61,Copper,Alloy},
        {39.5,18.7,3.1,.91,Honey,Alloy},{41.,17.7,2.8,.95,Gold,Gilt},
        {42.,17.7,2.8,.56,Copper,Alloy},{44.,15.7,2.6,.94,Worn,Slate},
        {46.,15.,2.5,.36,Seat,Slate},{49.,15.,2.5,.82,Patina,Alloy},
        {62.,15.,2.5,.76,Patina,Alloy},{65.,15.,2.5,.33,Deep,Alloy},
        {66.5,16.7,2.9,.73,Copper,Alloy},{67.5,17.3,3.,1.,Gold,Gilt},
        {69.5,17.3,3.,.37,Deep,Slate},{72.,20.2,3.1,.58,Basalt,Slate},
        {75.,20.2,3.1,.92,Stone,Slate},{76.5,19.1,2.9,1.,Worn,Slate},
        {79.,15.1,2.3,.75,Stone,Slate},{85.,8.2,1.9,.92,Worn,Slate},
        {86.,7.3,1.7,1.,Rim,Slate}
    };
    for (int32 I : {0,1,2,3,5})
    {
        const FSpan& S=Piers[I];
        for (double Side : {-1.,1.})
        {
            const FVector Pivot(S.X,Side*S.Half,S.H);
            Path.Grain=FVector2D(.63*Side+.13*I,.42*I);
            auto Corner=[&](int32 K,const FCourse& C)
            {
                // The long flats face the stair, with a worn facet between.
                const double A=C.Half, B=A-C.Cut;
                const double Xs[]={-A,-B,B,A,A,B,-B,-A};
                const double Ys[]={-B,-A,-A,-B,B,A,A,B};
                const double X=Xs[K%8], Y=Ys[K%8];
                const double Z=FMath::Min(C.Z,C.Z*S.Scale);
                const float Light=float(C.AO*(.84+.12*X/C.Half-.18*Y*Side/C.Half));
                return FPt{Pivot+FVector(X,Y,Z),Shade(C.Tint,Light),C.AO};
            };
            const FPt Top{Pivot+FVector(0.,0.,86.*S.Scale),Stone,.98};
            const FPt Base{Pivot-FVector(0.,0.,54.),Deep,.25};
            const FCourse& Tip=Post[UE_ARRAY_COUNT(Post)-1];
            for (int32 K=0;K<8;++K)
            {
                for (int32 J=1;J<int32(UE_ARRAY_COUNT(Post));++J)
                    Path.Face(Corner(K,Post[J-1]),Corner(K+1,Post[J-1]),
                              Corner(K+1,Post[J]),Corner(K,Post[J]),Post[J].Finish);
                Path.Face(Corner(K,Tip),Corner(K+1,Tip),Top,Top,Slate,false,true);
                Path.Face(Corner(K+1,Post[0]),Corner(K,Post[0]),Base,Base,Slate,false,true);
            }

            // Turned sun boss on the approaching face. A rubbed rim, recessed
            // green circle and convex core catch the light at different angles.
            if (I>2) continue;
            struct FChase { double D,R; FStone Tint; double Finish; };
            const FChase Seal[]={
                {-.21,8.6,Deep,Alloy},{.45,8.,Seat,Alloy},{.91,7.38,Honey,Alloy},
                {1.16,6.92,Gold,Gilt},{.63,6.12,Copper,Alloy},{.64,4.35,Patina,Alloy},
                {1.15,4.05,Honey,Alloy},{2.03,2.57,Gold,Gilt}
            };
            const int32 Sides=I==0 ? 14 : 8;
            auto Ring=[&](int32 K,const FChase& Q)
            {
                const double A=2.*UE_DOUBLE_PI*K/Sides;
                const double C=FMath::Cos(A), D=FMath::Sin(A);
                const FVector V(-15.-Q.D,Q.R*C,(55.6+Q.R*D)*S.Scale);
                return FPt{Pivot+V,Shade(Q.Tint,float(.83+.24*D-.21*C*Side)),.96};
            };
            const FChase& Centre=Seal[UE_ARRAY_COUNT(Seal)-1];
            const FPt Disc{Pivot+FVector(-17.38,0.,55.6*S.Scale),Gold,1.};
            for (int32 K=0; K<Sides; ++K)
            {
                for (int32 J=1; J<int32(UE_ARRAY_COUNT(Seal)); ++J)
                    Path.Face(Ring(K,Seal[J-1]),Ring(K+1,Seal[J-1]),
                              Ring(K+1,Seal[J]),Ring(K,Seal[J]),Seal[J].Finish,true);
                Path.Face(Ring(K,Centre),Ring(K+1,Centre),Disc,Disc,Gilt,true,true);
            }
        }
    }

    // Each change of level shares a cross-section with its neighbour.
    // Gradually fan out to the hall's door line and step down at the
    // sides in smaller courses instead of exposing a single wide fascia.
    const FSpan Courts[]={
        {1296.,142.,165.,1.},{1363.,150.,171.,1.},{1440.,163.,176.,1.},
        {1531.,177.,181.,1.},{1680.,204.,185.,1.},{1860.,218.,191.,1.},
        {1920.,234.,198.,1.},{2055.,249.,201.,1.},{2250.,305.,205.,1.},
        {2340.,338.,211.,1.},{2500.,378.,216.,1.},{2670.,426.,220.,1.},
        {2850.,494.,225.,1.},{3010.,571.,229.,1.},{3170.,680.,235.,1.},
        {3450.,815.,235.,1.}
    };
    const FFold SectionProfile[]={
        {-39.,0.,Stone,Slate},{-34.,.2,Rim,Slate},
        {-32.,-.7,Deep,Slate},{-29.,2.,Copper,Alloy},
        {-23.,4.,Honey,Alloy},{-6.,4.,Basalt,Slate},
        {-1.,1.,Stone,Slate},{0.,-6.,Seat,Slate},
        {-7.,-12.,Deep,Slate},{-7.,-25.,Stone,Relief},
        {4.,-34.,Basalt,Slate},{18.,-36.,Stone,Slate},
        {21.,-40.,Rim,Slate},{21.,-44.,Honey,Alloy},
        {16.,-47.,Seat,Slate},{16.,-74.,Basalt,Relief},
        {37.,-82.,Basalt,Slate},{40.,-88.,Deep,Slate},
        {15.,-146.,Seat,Slate},{-23.,-373.,Deep,Slate}
    };
    for (double Sign : {-1.,1.})
    {
        FPt Prior[UE_ARRAY_COUNT(SectionProfile)]{};
        auto Edge=[&](double X,double W,double Z,bool bFirst,float Light)
        {
            FPt Current[UE_ARRAY_COUNT(SectionProfile)]{};
            for (int32 I=0;I<int32(UE_ARRAY_COUNT(SectionProfile));++I)
            {
                const FFold& C=SectionProfile[I];
                Current[I]={FVector(X,(W+C.Across)*Sign,Z+C.Z),Shade(C.Tint,Light),Light};
                if (I && !bFirst)
                    Path.Face(Prior[I-1],Prior[I],Current[I],Current[I-1],C.Finish,Sign<0.);
            }
            if (bFirst)
            {
                const FPt Hub{FVector(X,Sign*(W-64.),Z-64.),Seat,.5};
                for (int32 I=1;I<int32(UE_ARRAY_COUNT(SectionProfile));++I)
                    Path.Face(Current[I-1],Current[I],Hub,Hub,Slate,Sign<0.,true);
                const FPt Top{FVector(X,0.,Z),Stone,1.};
                const FPt Base{FVector(X,0.,Z-373.),Deep,1.};
                Path.Face(Hub,Current[0],Top,Top,Slate,Sign<0.,true);
                Path.Face(Hub,Top,Base,Base,Slate,Sign<0.,true);
                Path.Face(Hub,Base,Current[UE_ARRAY_COUNT(SectionProfile)-1],Current[UE_ARRAY_COUNT(SectionProfile)-1],Slate,Sign<0.,true);
            }
            for (int32 I=0;I<int32(UE_ARRAY_COUNT(SectionProfile));++I) Prior[I]=Current[I];
        };
        Edge(Courts[0].X,Courts[0].Half,Courts[0].H,true,.93f);
        for (int32 K=1;K<int32(UE_ARRAY_COUNT(Courts));++K)
        {
            const FSpan& A=Courts[K-1];
            const FSpan& B=Courts[K];
            Path.Grain=FVector2D(.19*K,.08*K);
            // A sloped bevel hides the joint behind the riser, even in stereo.
            auto Lane=[&](double X,double Width,double Z,float Light)
            {
                const FPt Centre{FVector(X,0.,Z),Shade(Stone,Light),Light};
                const FPt End{FVector(X,(Width-39.)*Sign,Z),Shade(Stone,Light),Light};
                return TPair<FPt,FPt>(Centre,End);
            };
            const auto Below=Lane(A.X,A.Half,A.H,1.f);
            const auto Above=Lane(A.X+5.,A.Half+.42,B.H,1.f);
            const auto Floor=Lane(B.X,B.Half,B.H,.66f);
            Path.Face(Below.Key,Below.Value,Above.Value,Above.Key,Slate,Sign>0.);
            Path.Face(Above.Key,Above.Value,Floor.Value,Floor.Key,Slate,Sign>0.);
            Edge(A.X+5.,A.Half+.42,B.H,false,.98f);
            Edge(B.X,B.Half,B.H,false,.63f);
        }
    }

    // Basalt ledges emerge from below the dressed flanks. Build several
    // planes of differently eroded stone, broken by narrow shadow fissures.
    FRandomStream Chips(43763);
    auto Crag=[&](FVector Foot,double Radius,double Height)
    {
        constexpr int32 Sides=7;
        const FVector Lean(Chips.FRandRange(-.36f,.44f)*Radius,
                           Chips.FRandRange(-.23f,.23f)*Radius,0.);
        Path.Grain=FVector2D(Chips.FRand(),Chips.FRand());
        const FStone Rock=FMath::Lerp(FStone(.071f,.069f,.086f),FStone(.205f,.155f,.103f),Chips.FRand());
        const double Phase=Chips.FRand()*UE_DOUBLE_PI;
        const FPt Peak{Foot+Lean+FVector(0,0,Height),Shade(Rock,1.26f),.94};
        FPt Points[Sides][6]{};
        for (int32 K=0;K<Sides;++K)
        {
            const double T=Phase+2.*UE_DOUBLE_PI*(K+Chips.FRandRange(-.19f,.19f))/Sides;
            const FVector D(FMath::Cos(T),FMath::Sin(T),0.);
            const float Light=float(.38+.39*FMath::Abs(D.Y)+.33*D.X);
            const FVector Lateral=D*(Radius*Chips.FRandRange(.78f,1.15f));
            const double Crest=Chips.FRandRange(.86f,.97f);
            const double Belt=Chips.FRandRange(.55f,.68f);
            Points[K][0]={Foot+Lateral*1.21,Deep,.44};
            Points[K][1]={Foot+Lateral*.88+Lean*.42+FVector(0,0,Height*Belt),Shade(Rock,Light),.7};
            Points[K][2]={Foot+Lateral*.82+Lean*.45+FVector(0,0,Height*(Belt+.016)),Deep,.44};
            Points[K][3]={Foot+Lateral*.92+Lean*.51+FVector(0,0,Height*(Belt+.042)),Shade(Rock,Light*.73f),.60};
            Points[K][4]={Foot+Lean+Lateral*.73+FVector(0,0,Height*(Crest-.064)),Shade(Rock,Light*.91f),.73};
            Points[K][5]={Foot+Lean+Lateral*Chips.FRandRange(.26f,.68f)+FVector(0,0,Height*Crest),
                          Shade(Rock,.38f+Light),.91};
        }
        for (int32 K=0;K<Sides;++K)
        {
            const int32 Next=(K+1)%Sides;
            for (int32 J=1;J<6;++J)
                Path.Face(Points[K][J-1],Points[Next][J-1],Points[Next][J],Points[K][J]);
            Path.Face(Points[K][5],Points[Next][5],Peak,Peak,Slate,false,true);
        }
    };
    for (double Sign : {-1.,1.})
    {
        for (int32 K=1;K<int32(UE_ARRAY_COUNT(Courts))-1;++K)
        {
            const FSpan& C=Courts[K];
            const double Offset=Chips.FRandRange(.42f,.79f);
            const double Size=Chips.FRandRange(61.f,97.f)+K*5.;
            const double Summit=C.H-Chips.FRandRange(38.f,118.f);
            Crag(FVector(C.X+Chips.FRandRange(-66.f,71.f),Sign*(C.Half+Size*Offset),-265.),Size,265.+Summit);
            if (K%5==3)
                Crag(FVector(C.X-87.,Sign*(C.Half+Size*1.64),-295.),Size*.69,234.+Summit);
        }
    }
    Path.Grain=OldGrain;
    check(Path.Indices.Num()-First<=14000*3);
    (void)First;
}
