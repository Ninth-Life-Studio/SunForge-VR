// Included inside GatePassage. All distances are cm in the fixed gate frame.
// Two impacts shake dust out of the head joint, with a smaller kick at each
// threshold socket. Compute trajectories from time so a dropped frame, a
// replay, or a second view of the same instant cannot alter the distribution.
void UpdateDust(UProceduralMeshComponent* Mesh, float OpenTime, float AngleDegrees, const FVector& EyeLocal)
{
    if (!Mesh) return;
    const bool bActive=OpenTime>.1f && OpenTime<9.25f;
    if (!bActive)
    {
        if (Mesh->IsVisible()) Mesh->SetVisibility(false);
        return;
    }

    struct FGrain
    {
        float Side, Birth, Seed, Spread, Speed, Drift, Size, Light;
        bool bFoot, bCloud, bLate;
    };
    static const TArray<FGrain> Grains=[]()
    {
        TArray<FGrain> Result;
        FRandomStream R(51903);
        for (int32 I=0; I<224; ++I)
        {
            // Draw diffuse veils first; small opaque flecks sit within them.
            const bool bCloud=I<48;
            const bool bFoot=(I%8)<2;
            const bool bLate=(I%16)>=8;
            const float Start=bFoot ? (bLate ? 2.48f : .86f) : (bLate ? 1.01f : .11f);
            Result.Add(FGrain{I%2 ? 1.f : -1.f,Start+R.FRand()*.39f,.01f+.98f*R.FRand(),
                float(R.FRandRange(-1.f,1.f)),R.FRand(),float(R.FRandRange(-1.f,1.f)),R.FRand(),R.FRand(),
                bFoot,bCloud,bLate});
        }
        return Result;
    }();

    TArray<FVector> Positions;
    TArray<FVector2D> UV,Style;
    TArray<FLinearColor> Tint;
    TArray<int32> Faces;
    const bool bCreate=Mesh->GetNumSections()==0;
    const int32 Vertices=Grains.Num()*4;
    Positions.Reserve(Vertices);
    UV.Reserve(Vertices);
    Style.Reserve(Vertices);
    Tint.Reserve(Vertices);
    if (bCreate) Faces.Reserve(6*Grains.Num());

    const float Angle=FMath::DegreesToRadians(AngleDegrees);
    const float SinA=FMath::Sin(Angle), CosA=FMath::Max(.05f,FMath::Cos(Angle));
    const float LightFraction=FMath::SmoothStep(2.f,46.f,AngleDegrees);
    bool bVisible=false;
    for (const FGrain& G : Grains)
    {
        const float T=FMath::Max(0.f,OpenTime-G.Birth);
        const float Phase=G.Seed*6.283185f;
        const float Life=G.bFoot ? 1.65f+G.Size : (G.bCloud ? 3.7f : 5.25f)+G.Seed*2.55f;
        float Opacity=FMath::SmoothStep(0.f,.18f,T)*(1.f-FMath::SmoothStep(Life*.56f,Life,T));
        float X,Y,Z;
        if (G.bFoot)
        {
            // Short, decelerating wall jet at the foot of the pivot.
            const float Run=1.f-FMath::Exp(-1.7f*T);
            X=-17.f+Run*(10.f+G.Drift*14.f);
            Y=106.f+6.f*G.Spread-Run*(10.f+40.f*G.Speed);
            Z=2.f+(G.bCloud ? 75.f : 118.f)*(.5f+.5f*G.Size)*T*FMath::Exp(-2.2f*T);
            Opacity*=FMath::SmoothStep(.1f,4.f,AngleDegrees);
        }
        else
        {
            // Falling from rest with linear air resistance. Large aggregates
            // settle early, leaving fine material briefly suspended.
            const float Terminal=G.bCloud ? 49.f+G.Speed*53.f : 44.f+G.Speed*116.f;
            const float Tau=Terminal/980.f;
            Z=338.f-Terminal*(T-Tau*(1.f-FMath::Exp(-T/Tau)));
            const float Swirl=FMath::Sin(Phase+T*2.1f)-FMath::Sin(Phase);
            Y=(G.bLate ? 53.f : 23.f)+G.Spread*18.f+G.Drift*5.f*T+Swirl*3.f;
            X=-24.f+G.Spread*3.f+(8.f+G.Size*13.f)*T+3.f*Swirl;
            Opacity*=FMath::SmoothStep(0.f,15.f,Z);
        }
        // Stay on the viewer side of both rotating leaves even if they move
        // very slowly. The depth-tested material feathers into the carvings.
        const float Margin=G.bCloud ? 14.f : 10.f;
        X=FMath::Min(X,-6.5f+((118.8f-FMath::Abs(Y))*SinA-Margin)/CosA);
        const FVector Centre(X,Y*G.Side,Z);
        const FVector Delta=EyeLocal-Centre;
        const float Distance=float(Delta.Size());
        Opacity*=FMath::SmoothStep(40.f,74.f,Distance);
        const float Expansion=1.f-FMath::Exp(-1.25f*T);
        const float Radius=G.bCloud ? (4.f+G.Size*6.f)*(.58f+1.36f*Expansion) :
            FMath::Max(.075f+G.Size*.14f,Distance*.0013f);
        const float Lit=.36f+.44f*G.Light+.20f*LightFraction;
        const FLinearColor Colour=G.bCloud ? FLinearColor(.64f*Lit,.49f*Lit,.34f*Lit,1.f) :
            FLinearColor(Lit,.81f*Lit,.56f*Lit,1.f);
        Opacity*=G.bCloud ? .32f : .45f+.39f*G.Light;
        FVector Right=FVector::ZeroVector, Up=FVector::ZeroVector;
        if (Opacity>.002f)
        {
            bVisible=true;
            const FVector Normal=Delta/Distance;
            const FVector Axis=FMath::Abs(Normal.Z)>.98 ? FVector::RightVector : FVector::UpVector;
            Right=FVector::CrossProduct(Normal,Axis).GetSafeNormal();
            Up=FVector::CrossProduct(Right,Normal);
            Right*=Radius;
            Up*=Radius*(G.bFoot && G.bCloud ? .54f : 1.f);
        }
        // Inactive grains are degenerate quads. Keep topology constant; no
        // index buffer rebuild or physics update during the opening shot.
        const int32 K=Positions.Num();
        Positions.Add(Centre-Right+Up); Positions.Add(Centre+Right+Up);
        Positions.Add(Centre+Right-Up); Positions.Add(Centre-Right-Up);
        UV.Emplace(0.,0.); UV.Emplace(1.,0.); UV.Emplace(1.,1.); UV.Emplace(0.,1.);
        for (int32 J=0; J<4; ++J)
        {
            Tint.Add(Colour);
            Style.Emplace(Opacity,G.bCloud ? G.Seed+T*.047f : -G.Seed);
        }
        if (bCreate)
        {
            Faces.Add(K); Faces.Add(K+1); Faces.Add(K+2);
            Faces.Add(K); Faces.Add(K+2); Faces.Add(K+3);
        }
    }
    if (Mesh->IsVisible()!=bVisible) Mesh->SetVisibility(bVisible);
    if (!bVisible) return;
    if (bCreate) Mesh->CreateMeshSection_LinearColor(0,Positions,Faces,{},UV,Style,{},{},Tint,{},false,false);
    else Mesh->UpdateMeshSection_LinearColor(0,Positions,{},UV,Style,{},{},Tint,{},false);
}
