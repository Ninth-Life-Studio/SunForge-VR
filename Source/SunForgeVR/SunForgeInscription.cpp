#include "SunForgeInscription.h"

#include "Async/Async.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "SunForgeRealityCue.h"
#if PLATFORM_ANDROID || PLATFORM_WINDOWS
#include "SunForgeRoom.h"
#include "SunForgeMeshSurfaces.h"
#endif
#if PLATFORM_ANDROID
#include "SunForgeXR.h"
#include <android/log.h>
#endif

namespace SunForgeInk
{
    constexpr int32 RingSize = 768;
    constexpr int32 MaxSurfaces = 8;
    constexpr int32 TickRate = 30;
    constexpr float BreakTime = 6.15f;

    struct FSurface
    {
        FTransform Pose;  // metres in tracking space, X points away from the viewer
        FVector2D Size;
        TArray<FVector2D> Boundary;
        bool bFree = false;
        bool bTable = false;
        bool bCeiling = false;
        bool bHit = false;
        float Score = 0;
        TArray<uint8> Coverage = {};
        FIntPoint Cells = FIntPoint::ZeroValue;

        uint8 Sample(float U, float V) const
        {
            if (Coverage.IsEmpty()) return 255;
            const int32 X = FMath::Clamp(FMath::FloorToInt32((U/Size.X + .5)*Cells.X),0,Cells.X-1);
            const int32 Y = FMath::Clamp(FMath::FloorToInt32((.5 - V/Size.Y)*Cells.Y),0,Cells.Y-1);
            return Coverage[Y*Cells.X+X];
        }
        bool Contains(float U, float V) const
        {
            if (FMath::Abs(U) > Size.X * .5 || FMath::Abs(V) > Size.Y * .5) return false;
            if (!Sample(U,V)) return false;
            if (Boundary.IsEmpty()) return true;
            bool bInside = false;
            for (int32 I = 0, J = Boundary.Num()-1; I < Boundary.Num(); J = I++)
            {
                const FVector2D& A = Boundary[I];
                const FVector2D& B = Boundary[J];
                if ((A.Y > V) != (B.Y > V) && U < (B.X-A.X) * (V-A.Y) / (B.Y-A.Y) + A.X)
                    bInside = !bInside;
            }
            return bInside;
        }
    };

    struct FGrain
    {
        uint16 Start;
        uint8 Line;
        uint8 Light;
    };

    struct FSheet
    {
        int32 Width, Height;
        TArray<FGrain> Grains;
        int32 First = MAX_int32;
        int32 Last = 0;
    };

    struct FDrawing
    {
        TArray<FSurface> Surfaces;
        FVector Source = FVector::ZeroVector;
        TArray<FSheet> Sheets;
        TArray<uint8> Ring;
    };

    using FImages = TArray<TArray<uint8>>;

    FTransform Eyes(double Scale)
    {
        FRotator Aim = FRotator::ZeroRotator;
        FVector Eye = FVector::ZeroVector;
        UHeadMountedDisplayFunctionLibrary::GetOrientationAndPosition(Aim, Eye);
        return FTransform(Aim, Eye / Scale);
    }

    FTransform InWorld(AActor* Owner, FTransform Pose, double Scale)
    {
        Pose.ScaleTranslation(Scale);
        return Pose * UHeadMountedDisplayFunctionLibrary::GetTrackingToWorldTransform(Owner);
    }

    struct FScan
    {
#if PLATFORM_ANDROID
        TArray<SunForgeXR::FRoomPlane> Planes;
        TArray<SunForgeXR::FRoomTriangle> Mesh;
#endif
    };

    void ReadSurfaces(TArray<FSurface>& Surfaces, const FTransform& Head, FVector& Source, FScan Scan = {})
    {
        const FVector Eye = Head.GetLocation();
        const FVector Aim = Head.GetUnitAxis(EAxis::X);
#if PLATFORM_ANDROID
        if (!Scan.Mesh.IsEmpty())
        {
            auto Fitted = SunForgeXR::MeshSurfaces(Scan.Mesh,Eye,Aim);
            int32 Tables = 0, Walls = 0, Ceilings = 0;
            for (const auto& Surface : Fitted)
            {
                Tables += Surface.Kind == SunForgeXR::ERoomKind::Table;
                Walls += Surface.Kind == SunForgeXR::ERoomKind::Wall;
                Ceilings += Surface.Kind == SunForgeXR::ERoomKind::Ceiling;
            }
            __android_log_print(ANDROID_LOG_INFO,"SunForgeMR","mesh triangles=%d fitted=%d walls=%d ceilings=%d tables=%d",
                Scan.Mesh.Num(),Fitted.Num(),Walls,Ceilings,Tables);
            // A physical surface may be reported by both providers. Prefer
            // the tracked desk and the mesh's window/door coverage on walls.
            for (auto& Candidate : Fitted)
            {
                const FVector Normal = Candidate.Pose.GetUnitAxis(EAxis::X);
                const int32 Match = Scan.Planes.IndexOfByPredicate([&](const SunForgeXR::FRoomPlane& P)
                {
                    if (!P.Coverage.IsEmpty() ||
                        FMath::Abs(P.Pose.GetUnitAxis(EAxis::X).Dot(Normal)) < .965) return false;
                    const FVector A = Candidate.Pose.InverseTransformPosition(P.Pose.GetLocation());
                    const FVector B = P.Pose.InverseTransformPosition(Candidate.Pose.GetLocation());
                    return FMath::Abs(A.X)<.085 && ((FMath::Abs(A.Y)<Candidate.Size.X*.5 &&
                        FMath::Abs(A.Z)<Candidate.Size.Y*.5) ||
                        (FMath::Abs(B.Y)<P.Size.X*.5 && FMath::Abs(B.Z)<P.Size.Y*.5));
                });
                if (Match == INDEX_NONE) Scan.Planes.Add(MoveTemp(Candidate));
                else if (Scan.Planes[Match].Kind != SunForgeXR::ERoomKind::Table)
                    Scan.Planes[Match] = MoveTemp(Candidate);
            }
        }
        {
            for (const SunForgeXR::FRoomPlane& Plane : Scan.Planes)
            {
                if (Plane.Pose.ContainsNaN() || Plane.Size.ContainsNaN() || Plane.Size.GetMin() < .22 ||
                    Plane.Size.GetMax() > 30. || Plane.Boundary.Num() > 256) continue;
                FSurface P{Plane.Pose, Plane.Size, Plane.Boundary};
                if (!Plane.Coverage.IsEmpty())
                {
                    if (Plane.MaskSize.X <= 0 || Plane.MaskSize.Y <= 0 ||
                        int64(Plane.MaskSize.X)*Plane.MaskSize.Y != Plane.Coverage.Num()) continue;
                    P.Coverage = Plane.Coverage;
                    P.Cells = Plane.MaskSize;
                }
                P.bTable = Plane.Kind == SunForgeXR::ERoomKind::Table;
                P.bCeiling = Plane.Kind == SunForgeXR::ERoomKind::Ceiling;
                const FVector Offset = P.Pose.GetLocation() - Eye;
                if (P.Pose.InverseTransformPosition(Eye).X > 0)
                {
                    P.Pose.ConcatenateRotation(FQuat(FVector::UpVector, UE_DOUBLE_PI));
                    for (FVector2D& Point : P.Boundary) Point.X *= -1;
                    for (int32 Y = 0; Y < P.Cells.Y; ++Y)
                        for (int32 X = 0; X < P.Cells.X/2; ++X)
                            Swap(P.Coverage[Y*P.Cells.X+X], P.Coverage[(Y+1)*P.Cells.X-1-X]);
                }
                P.Score = 2 * Aim.Dot(Offset.GetSafeNormal()) - .12 * Offset.Length()
                    + (P.bTable ? 2.5f : P.bCeiling ? 2.f : 0.f);
                Surfaces.Add(MoveTemp(P));
            }
        }
#elif !UE_BUILD_SHIPPING
        // Synthetic fixture only. The headset never uses sample geometry.
        if (FParse::Param(FCommandLine::Get(), TEXT("PreviewRoom")))
        {
            Surfaces.Add({FTransform(FVector(2.6,0,-.1)), FVector2D(4,2.8), {}});
            Surfaces.Add({FTransform(FRotator(0,90,0),FVector(.3,2,-.1)), FVector2D(4.6,2.8), {}});
            Surfaces.Add({FTransform(FRotator(90,0,0),FVector(.3,0,1.3)), FVector2D(4,4.6), {},false,false,true});
            Surfaces.Add({FTransform(FRotator(-90,0,0),FVector(1.25,-.15,-.68)), FVector2D(1.6,.8), {},false,true});
        }
#endif
        double Closest = 12.;
        int32 Hit = INDEX_NONE;
        for (int32 I = 0; I < Surfaces.Num(); ++I)
        {
            const FSurface& P = Surfaces[I];
            const FVector Ray = P.Pose.InverseTransformVectorNoScale(Aim);
            if (Ray.X < .07) continue;
            const FVector Local = P.Pose.InverseTransformPosition(Eye);
            const double Depth = -Local.X / Ray.X;
            if (Depth < .3 || Depth >= Closest) continue;
            const FVector Point = Local + Ray * Depth;
            if (P.Contains(Point.Y, Point.Z))
            {
                Closest = Depth;
                Hit = I;
            }
        }
        if (Hit != INDEX_NONE)
        {
            Surfaces[Hit].Score += 100;
            Surfaces[Hit].bHit = true;
            Source = Eye + Aim * Closest;
        }
        else
        {
            // An open doorway or no scan: a single freestanding seal, never a fake room.
            Source = Eye + Aim * 2.0;
            Surfaces.Add({FTransform(FRotator(Head.Rotator().Pitch, Head.Rotator().Yaw, 0), Source),
                FVector2D(1.9,1.9), {}, true,false,false,true,100.f});
        }
        if (Surfaces.Num() > MaxSurfaces)
        {
            Surfaces.Sort([](const FSurface& A, const FSurface& B){return A.Score > B.Score;});
            Surfaces.SetNum(MaxSurfaces);
        }
#if PLATFORM_ANDROID
        __android_log_print(ANDROID_LOG_INFO, "SunForgeMR", "ink scanned=%d rayHit=%d",
            Surfaces.Num() - int32(Hit == INDEX_NONE), int32(Hit != INDEX_NONE));
#endif
    }

    float Clamp01(float V) { return FMath::Clamp(V, 0.f, 1.f); }
    uint8 Byte(float V) { return uint8(Clamp01(V) * 255.f + .5f); }

    // Sample four subpixels so fine key patterns remain visible on a distant wall.
    float Mask(const TArray<uint8>& Image, float U, float V, float Footprint)
    {
        const float D = FMath::Min(Footprint * 128.f, 3.f);
        const int32 X0 = FMath::FloorToInt(U*512.f - D) & 511;
        const int32 X1 = FMath::FloorToInt(U*512.f + D) & 511;
        const int32 Y0 = (FMath::FloorToInt(V*512.f - D) & 511) * 512;
        const int32 Y1 = (FMath::FloorToInt(V*512.f + D) & 511) * 512;
        return (Image[Y0+X0]+Image[Y0+X1]+Image[Y1+X0]+Image[Y1+X1]) / 1020.f;
    }

    // Bake arrival times once. Distance is shared in 3D even where two planes
    // have different origins or orientations. Only the linework is in local UVs.
    FSheet MakeSheet(const FSurface& P, FVector Source, float Density, float SunRadius,
        const TArray<uint8>& Sun, const TArray<uint8>& Key)
    {
        FSheet S;
        const auto Resolution = [](float N) { return FMath::Clamp(Align(FMath::RoundToInt(N),16),64,768); };
        const float Rate = P.bFree ? 288.f : Density * (P.bHit || P.bTable ? 1.45f : 1.f);
        S.Width = Resolution(P.Size.X * Rate);
        S.Height = Resolution(P.Size.Y * Rate);
        S.Grains.SetNumZeroed(S.Width * S.Height);
        const FVector Origin = P.Pose.InverseTransformPosition(Source);
        const float Pitch = FMath::Max(P.Size.X/S.Width, P.Size.Y/S.Height);
        const float Tile = P.bTable ? .86f : 1.54f;
        for (int32 Row = 0; Row < S.Height; ++Row)
        {
            const float Y = (.5f - (Row+.5f)/S.Height) * P.Size.Y;
            for (int32 Col = 0; Col < S.Width; ++Col)
            {
                const float X = ((Col+.5f)/S.Width - .5f) * P.Size.X;
                if (!P.Contains(X,Y)) continue;
                const float U = X-Origin.Y, V = Y-Origin.Z;
                const float D = FMath::Sqrt(U*U + V*V + float(Origin.X*Origin.X));
                const float R = D / SunRadius;
                float Stroke = 0.f;
                float Time = 0.f;
                float Glow = 0.f;
                if (P.bHit && R < 1.06f)
                {
                    Stroke = R <= 1.f ? Mask(Sun,.5f+U/(2*SunRadius),.5f-V/(2*SunRadius),Pitch/(2*SunRadius)) : 0.f;
                    Time = 1.20f*R + .08f*FMath::Sin(U*15.f + V*8.f);
                    Glow = .20f;
                }
                else
                {
                    if (P.bFree && D >= .94f) continue;
                    const float Angle = FMath::Atan2(V,U);
                    // Openwork bands leave parts of the real surface uncovered.
                    const float Ripple = .5f+.5f*FMath::Cos(12.f*D + .58f*FMath::Sin(6*Angle));
                    const float Band = FMath::Frac((D + .04f*FMath::Sin(5*Angle)) / .82f);
                    const float Line = Clamp01(1.35f-FMath::Abs(Band-.18f)*85.f);
                    const float Crest = Clamp01(1.f-FMath::Abs(Band-.22f)*116.f);
                    const float Fade = P.bFree ? Clamp01((.945f-D)*12.f) : 1.f;
                    Stroke = Fade*FMath::Max(FMath::Max(Line,.75f*Crest),
                        Mask(Key,U/Tile,-V/Tile,Pitch/Tile) * (.25f+.75f*Ripple));
                    const float Bend = .09f*FMath::Sin(5*Angle+2*D)+.055f*FMath::Sin(13*Angle-4*D);
                    Time = P.bFree ? 1.28f+(D-SunRadius)*6.8f+Bend : 1.28f+FMath::Max(0.f,D-SunRadius)*1.03f+Bend;
                    Glow = Ripple*.10f*Fade;
                }
                FGrain& G = S.Grains[Row*S.Width+Col];
                G.Start = uint16(FMath::Clamp(FMath::RoundToInt(100.f*Time),0,3000));
                const float Cover = P.Sample(X,Y)/255.f;
                G.Line = Byte(Stroke*Cover);
                G.Light = Byte(Glow*Cover);
                S.First = FMath::Min(S.First,int32(G.Start));
                S.Last = FMath::Max(S.Last,int32(G.Start));
            }
        }
        // Soft penumbra immediately outside each engraved stroke.
        for (int32 N = S.Width+1; N < S.Grains.Num()-S.Width-1; ++N)
        {
            FGrain& G = S.Grains[N];
            if (!G.Light && !G.Line) continue;
            G.Light = FMath::Min(255, G.Light + (S.Grains[N-1].Line+S.Grains[N+1].Line+
                S.Grains[N-S.Width].Line+S.Grains[N+S.Width].Line)/8);
        }
        return S;
    }

    // A dark pupil with two luminous, broken, curling filaments. Its rim moves
    // out through the room; the centre matches the unlit opening world's clear colour.
    TArray<uint8> MakeEclipse(const TArray<uint8>& Key)
    {
        TArray<uint8> Pixels;
        Pixels.SetNumZeroed(RingSize*RingSize*4);
        for (int32 Row = 0; Row < RingSize; ++Row)
        for (int32 Col = 0; Col < RingSize; ++Col)
        {
            const float U = (Col+.5f)*2.f/RingSize-1.f;
            const float V = 1.f-(Row+.5f)*2.f/RingSize;
            const float A = FMath::Atan2(V,U);
            const float R = FMath::Sqrt(U*U+V*V);
            uint8* C = Pixels.GetData() + (Row*RingSize+Col)*4;
            if (R < .49f) { C[3] = 255; continue; }
            if (R > .99f) continue;
            const float Sweep = 9.f*A - 15.f*R;
            const float Filament = FMath::Sin(Sweep) + .38f*FMath::Sin(2*Sweep + .4f) + .18f*FMath::Sin(21*A+R*13);
            const float D = R-.74f-.028f*Filament;
            const float Wisp = R-.799f+.058f*FMath::Cos(Sweep+1.3f)+.009f*FMath::Sin(39*A-68*R);
            const float Line = Clamp01(1.3f-164.f*FMath::Abs(D));
            const float Ember = FMath::Exp(-FMath::Abs(D)*20.f);
            const float Flare = FMath::Exp(-FMath::Abs(Wisp)*108.f);
            const float Trace = Mask(Key, A*(12.f/UE_TWO_PI), 4.f*(R-.69f), .008f)
                * Clamp01((.73f-R)*36)*Clamp01((R-.53f)*12);
            const float Arc = Clamp01(1.3f-FMath::Abs(R-.694f)*290);
            const float Light = Clamp01(Line + .93f*Ember + .81f*Flare + .63f*Trace + .61f*Arc);
            C[3] = Byte(FMath::Max(Clamp01(.65f-32.f*D), Light*Clamp01((.985f-R)*12.f)));
            C[2] = Byte(FMath::Sqrt(Light)*1.35f);
            C[1] = Byte(Light*.81f+.43f*Line+.11f*Flare);
            C[0] = Byte(Light*.35f+Line*.49f+.12f*Flare);
        }
        return Pixels;
    }

    FDrawing Bake(const TArray<FSurface>& Surfaces, FVector Source, double Distance)
    {
        const FString Dir = FPaths::ProjectContentDir() / TEXT("SunForgeVR/Scenes/Reality/VFX");
        TArray<uint8> Sun, Key;
        FDrawing Drawing;
        if (!FFileHelper::LoadFileToArray(Sun, *(Dir/TEXT("SunSeal.r8"))) || Sun.Num()!=512*512 ||
            !FFileHelper::LoadFileToArray(Key, *(Dir/TEXT("Thunder.r8"))) || Key.Num()!=512*512) return Drawing;
        float Area = 0.f;
        for (const FSurface& S : Surfaces)
            Area += S.Size.X * S.Size.Y * (S.bHit || S.bTable ? 2.1f : 1.f);
        const float Density = FMath::Min(260.f, FMath::Sqrt(1450000.f / FMath::Max(1.f,Area)));
        const float Radius = FMath::Clamp(float(Distance*.19),.15f,.54f);
        for (const FSurface& S : Surfaces) Drawing.Sheets.Add(MakeSheet(S,Source,Density,Radius,Sun,Key));
        Drawing.Ring = MakeEclipse(Key);
        return Drawing;
    }

    // Native quads have no shared depth buffer. Reproject a scanned tabletop
    // onto each wall from the current eye midpoint and clip the hidden ink.
    void ClipTable(const FSurface& Wall, const FSurface& Table, FVector Eye,
        const FSheet& Sheet, TArray<uint8>& Pixels)
    {
        const FVector Local = Wall.Pose.InverseTransformPosition(Eye);
        const FVector Above = Table.Pose.InverseTransformPosition(Eye);
        if (Local.X >= -.02 || Above.X >= 0) return;
        const double W = Table.Size.X*.5, H = Table.Size.Y*.5;
        const FVector2D Rect[] = {{-W,-H},{W,-H},{W,H},{-W,H}};
        TArray<FVector2D,TInlineAllocator<8>> Polygon;
        const int32 Count = Table.Boundary.IsEmpty() ? 4 : Table.Boundary.Num();
        for (int32 I = 0; I < Count; ++I)
        {
            const FVector2D& V = Table.Boundary.IsEmpty() ? Rect[I] : Table.Boundary[I];
            const FVector P = Table.Pose.TransformPosition(FVector(0,V.X,V.Y));
            const FVector Ray = Wall.Pose.InverseTransformPosition(P) - Local;
            if (Ray.X < .015 || Ray.X > -Local.X + .06) return;
            const FVector Hit = Local + Ray*(-Local.X/Ray.X);
            Polygon.Emplace((.5 + Hit.Y/Wall.Size.X)*Sheet.Width,(.5 - Hit.Z/Wall.Size.Y)*Sheet.Height);
        }
        const FTransform Relative = Wall.Pose.GetRelativeTransform(Table.Pose);
        const FVector Across = Relative.GetUnitAxis(EAxis::Y)*(Wall.Size.X/Sheet.Width);
        const FVector Down = -Relative.GetUnitAxis(EAxis::Z)*(Wall.Size.Y/Sheet.Height);
        const FVector Start = Relative.GetLocation() - Above - Across*((Sheet.Width-1)*.5) - Down*((Sheet.Height-1)*.5);
        TArray<double,TInlineAllocator<8>> Cuts;
        for (int32 Y = 0; Y < Sheet.Height; ++Y)
        {
            Cuts.Reset();
            for (int32 I = 0, J = Count-1; I < Count; J=I++)
            {
                const FVector2D A = Polygon[I], B = Polygon[J];
                if ((A.Y > Y+.5) != (B.Y > Y+.5))
                    Cuts.Add(A.X+(Y+.5-A.Y)*(B.X-A.X)/(B.Y-A.Y));
            }
            Cuts.Sort();
            for (int32 I = 1; I < Cuts.Num(); I+=2)
            {
                const int32 L = FMath::RoundToInt(FMath::Clamp(Cuts[I-1],0.,double(Sheet.Width)));
                const int32 R = FMath::RoundToInt(FMath::Clamp(Cuts[I],0.,double(Sheet.Width)));
                if (R<=L) continue;
                if (Table.Coverage.IsEmpty())
                {
                    FMemory::Memzero(Pixels.GetData()+4*(Y*Sheet.Width+L),4*(R-L));
                    continue;
                }
                // A scanned desk can have missing corners or large holes. Only
                // hide the wall if this sightline crosses a measured desk cell.
                FVector Ray = Start + Down*Y + Across*L;
                for (int32 X = L; X < R; ++X, Ray += Across)
                {
                    if (Ray.X <= -Above.X) continue;
                    const FVector P = Above + Ray*(-Above.X/Ray.X);
                    if (Table.Contains(P.Y,P.Z)) Pixels[4*(Y*Sheet.Width+X)+3] = 0;
                }
            }
        }
    }

    FImages Paint(const TArray<FSheet>& Sheets, float Seconds, float Previous,
        const TArray<FSurface>& Surfaces = {}, FVector Eye = FVector::ZeroVector)
    {
        struct FShade { uint8 R,G,B,Ink,Aura; };
        FShade Palette[256];
        for (int32 I = 0; I < 256; ++I)
        {
            const float T = I*.01f;
            const float Rise = FMath::SmoothStep(0.f,.17f,T);
            const float Heat = FMath::Exp(-3.25f*FMath::Max(T-.16f,0.f));
            const float Flash = FMath::SmoothStep(5.3f,6.25f,Seconds);
            const float Strength = Clamp01(Heat + .48f*Flash);
            Palette[I] = {255, Byte(.61f+.36f*Strength), Byte(.25f+.53f*Strength),
                Byte(Rise*(.62f+.38f*Strength)), Byte(Rise*(.13f+.87f*Strength))};
        }

        FImages Images;
        const int32 Now = FMath::RoundToInt(Seconds*100.f);
        for (const FSheet& Sheet : Sheets)
        {
            const int32 Index = Images.Num();
            TArray<uint8>& Pixels = Images.AddDefaulted_GetRef();
            const bool bWall = Surfaces.IsValidIndex(Index) && !Surfaces[Index].bFree &&
                !Surfaces[Index].bTable && !Surfaces[Index].bCeiling;
            if (Now < Sheet.First || (!bWall && Previous >= 6.25f && Previous*100 > Sheet.Last+255)) continue;
            Pixels.SetNumUninitialized(Sheet.Grains.Num()*4);
            uint8* Dest = Pixels.GetData();
            for (const FGrain& Grain : Sheet.Grains)
            {
                const FShade& Tone = Palette[FMath::Clamp(Now-int32(Grain.Start),0,255)];
                Dest[0] = Tone.B;
                Dest[1] = Tone.G;
                Dest[2] = Tone.R;
                Dest[3] = uint8(FMath::Min(255, (Tone.Ink*Grain.Line + Tone.Aura*Grain.Light+128)>>8));
                Dest += 4;
            }
            if (bWall)
                for (const FSurface& Other : Surfaces)
                    if (Other.bTable) ClipTable(Surfaces[Index],Other,Eye,Sheet,Pixels);
        }
        return Images;
    }

#if !UE_BUILD_SHIPPING && PLATFORM_WINDOWS
    // An L-shaped scan with a wall opening. The hole must stay transparent
    // and the ground must not be mistaken for a second desk.
    void CheckMesh()
    {
        using namespace SunForgeXR;
        TArray<FRoomTriangle> Mesh;
        auto Tile = [&](FVector3f Start, FVector3f Across, FVector3f Up, int32 W, int32 H, bool bWindow)
        {
            for (int32 Y = 0; Y < H; ++Y)
            for (int32 X = 0; X < W; ++X)
            {
                if (bWindow && X >= 25 && X < 35 && Y >= 12 && Y < 22) continue;
                const FVector3f P = Start + Across*float(X) + Up*float(Y);
                Mesh.Add({P,P+Across,P+Up});
                Mesh.Add({P+Up,P+Across,P+Across+Up});
            }
        };
        const FVector3f X(.1f,0,0), Y(0,.1f,0), Z(0,0,.1f);
        Tile({2.6f,-2,-1.5f},Y,Z,40,28,true);
        Tile({-2,2,-1.5f},X,Z,46,28,false);
        Tile({-2,-2,1.3f},X,Y,46,40,false);
        Tile({-2,-2,-1.5f},X,Y,46,40,false);
        Tile({.85f,-.95f,-.68f},X,Y,8,16,false);
        const auto Planes = MeshSurfaces(Mesh,FVector::ZeroVector,FVector::ForwardVector);
        int32 Walls = 0, Desks = 0, Ceilings = 0;
        bool bClear = false;
        for (const auto& P : Planes)
        {
            Walls += P.Kind == ERoomKind::Wall;
            Desks += P.Kind == ERoomKind::Table;
            Ceilings += P.Kind == ERoomKind::Ceiling;
            if (P.Kind == ERoomKind::Wall && P.Pose.GetLocation().X > 2.4 && P.Coverage.Num() > 0)
            {
                FSurface Wall{P.Pose,P.Size,P.Boundary};
                Wall.Coverage = P.Coverage;
                Wall.Cells = P.MaskSize;
                const FVector Glass = P.Pose.InverseTransformPosition(FVector(2.6,1,.2));
                const FVector Stone = P.Pose.InverseTransformPosition(FVector(2.6,0,0));
                bClear = !Wall.Contains(Glass.Y,Glass.Z) && Wall.Contains(Stone.Y,Stone.Z);
            }
        }
        UE_LOG(LogTemp,Log,TEXT("SunForgeInk: mesh fixture triangles=%d walls=%d ceilings=%d desks=%d window=%d"),
            Mesh.Num(),Walls,Ceilings,Desks,int32(bClear));
        if (Walls != 2 || Desks != 1 || Ceilings != 1 || !bClear)
        {
            UE_LOG(LogTemp,Error,TEXT("SunForgeInk: synthetic mesh test failed"));
        }
    }

    void CheckFixture()
    {
        CheckMesh();
        // Use the same line-of-sight test that chooses a physical seed on device.
        auto CheckHit = [](const FVector& Target, int32 Expected)
        {
            TArray<FSurface> Sample;
            FVector Hit;
            ReadSurfaces(Sample,FTransform(Target.Rotation()),Hit);
            return Sample.IsValidIndex(Expected) && Sample[Expected].bHit && Hit.Equals(Target,.001);
        };
        const FSurface Corner{FTransform::Identity,FVector2D(2.,2.),
            {{-1.,-1.},{1.,-1.},{1.,0.},{0.,0.},{0.,1.},{-1.,1.}}};
        const bool bValid = CheckHit(FVector(2.6,0,0),0) && CheckHit(FVector(.25,2,0),1)
            && CheckHit(FVector(.1,0,1.3),2) && CheckHit(FVector(1.25,0,-.68),3)
            && CheckHit(FVector(-2,0,0),4) && Corner.Contains(-.5,.5) && !Corner.Contains(.5,.5);
        if (bValid) { UE_LOG(LogTemp,Log,TEXT("SunForgeInk: fixture rays and concave boundary passed")); }
        else { UE_LOG(LogTemp,Error,TEXT("SunForgeInk: fixture geometry failed")); }
    }

    // Only the explicit desktop fixture can export frames. No XR data is recorded.
    void ExportFixture(const FDrawing& Drawing, const FString& Directory)
    {
        IFileManager::Get().MakeDirectory(*Directory,true);
        auto SaveSize = [&](int32 Id, int32 Width, int32 Height)
        {
            FFileHelper::SaveStringToFile(FString::Printf(TEXT("%d %d"),Width,Height),
                *(Directory/FString::Printf(TEXT("%d.txt"),Id)),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        };
        const int32 Count = Drawing.Sheets.Num();
        SaveSize(Count,RingSize,RingSize);
        FFileHelper::SaveArrayToFile(Drawing.Ring,*(Directory/FString::Printf(TEXT("%d.sigil.bgra"),Count)));
        for (int32 I = 0; I < Count; ++I) SaveSize(I,Drawing.Sheets[I].Width,Drawing.Sheets[I].Height);
        for (int32 F = 0; F < 120; ++F)
        {
            FImages Images = Paint(Drawing.Sheets,F/15.f,-1.f);
            for (int32 I = 0; I < Count; ++I)
            {
                if (Images[I].IsEmpty()) Images[I].SetNumZeroed(Drawing.Sheets[I].Grains.Num()*4);
                FFileHelper::SaveArrayToFile(Images[I],*(Directory/FString::Printf(TEXT("%d-%03d.bgra"),I,F)));
            }
        }
    }
#endif
}

struct FSunForgeInkState
{
    TSharedPtr<SunForgeInk::FDrawing,ESPMode::ThreadSafe> Drawing;
    TFuture<SunForgeInk::FDrawing> Baking;
    TFuture<SunForgeInk::FImages> Pending;
    FVector Source;
    double Scale = 100.;
    float LastFrame = -1.f;
};

void FSunForgeInscription::Begin(AActor* Owner)
{
    using namespace SunForgeInk;
#if !UE_BUILD_SHIPPING && PLATFORM_WINDOWS
    if (FParse::Param(FCommandLine::Get(),TEXT("PreviewRoom"))) CheckFixture();
#endif
    State = MakeShared<FSunForgeInkState,ESPMode::ThreadSafe>();
    State->Scale = UHeadMountedDisplayFunctionLibrary::GetWorldToMetersScale(Owner);
    const FTransform Head = Eyes(State->Scale);
    FScan Scan;
#if PLATFORM_ANDROID
    if (SunForgeXR::HasNativeQuads())
    {
        Scan.Planes = SunForgeXR::RoomPlanes();
        Scan.Mesh = SunForgeXR::RoomTriangles();
    }
#endif
    State->Baking = Async(EAsyncExecution::ThreadPool, [Head, Snapshot=MoveTemp(Scan)]() mutable
    {
        TArray<FSurface> Planes;
        FVector Source;
        ReadSurfaces(Planes, Head, Source, MoveTemp(Snapshot));
        FDrawing Drawing = Bake(Planes,Source,FVector::Distance(Head.GetLocation(),Source));
        Drawing.Source = Source;
        Drawing.Surfaces = MoveTemp(Planes);
#if !UE_BUILD_SHIPPING && PLATFORM_WINDOWS
        FString Output;
        if (FParse::Param(FCommandLine::Get(), TEXT("PreviewRoom")) &&
            FParse::Value(FCommandLine::Get(),TEXT("ExportInk="),Output) && !Drawing.Sheets.IsEmpty())
            ExportFixture(Drawing, Output);
#endif
        return Drawing;
    });
#if PLATFORM_ANDROID
    SunForgeXR::RequestRoom(false);
#endif
}

void FSunForgeInscription::Advance(AActor* Owner, float Seconds)
{
    using namespace SunForgeInk;
    if (!State || Seconds < 0) return;
    auto& S = *State;
    if (S.Baking.IsValid())
    {
        if (!S.Baking.IsReady()) return;
        S.Drawing = MakeShared<FDrawing,ESPMode::ThreadSafe>(S.Baking.Consume());
        S.Source = S.Drawing->Source;
        if (S.Drawing->Sheets.IsEmpty())
        {
            UE_LOG(LogTemp, Warning, TEXT("SunForgeInk: cannot read bronze masks."));
            End();
            return;
        }

        auto AddLayer = [Owner](int32 W, int32 H, const TArray<uint8>& Pixels, int32 Order)
        {
            UTexture2D* Texture = UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,Pixels);
            UStereoLayerComponent* Layer = NewObject<USunForgeLocationLayer>(Owner);
            Layer->SetupAttachment(Owner->GetRootComponent());
            Layer->SetAbsolute(true,true,true);
            Layer->SetVisibility(false);
            Layer->SetPriority(Order);
            // Animated walls require a dynamic OpenXR swapchain. Only the rotating
            // eclipse reuses a static image for its entire lifetime.
            Layer->bLiveTexture = Order != 16;
            Layer->SetTexture(Texture);
            return Layer;
        };
        const FVector Eye = Eyes(S.Scale).GetLocation();
        for (int32 I = 0; I < S.Drawing->Surfaces.Num(); ++I)
        {
            const FSheet& Sheet = S.Drawing->Sheets[I];
            const FSurface& P = S.Drawing->Surfaces[I];
            TArray<uint8> Blank;
            Blank.SetNumZeroed(Sheet.Width * Sheet.Height * 4);
            const float Distance = FVector::Distance(Eye,P.Pose.GetLocation());
            const int32 Order = P.bFree ? 12 : P.bTable ? 11 : 9-FMath::Clamp(FMath::RoundToInt(Distance),0,8);
            UStereoLayerComponent* Layer = AddLayer(Sheet.Width,Sheet.Height,Blank,Order);
            Layer->SetQuadSize(P.Size*S.Scale);
            FTransform Pose = P.Pose;
            Pose.AddToTranslation(-Pose.GetUnitAxis(EAxis::X)*.006);
            Layer->SetWorldTransform(InWorld(Owner,Pose,S.Scale));
            Layer->RegisterComponent();
            Layers.Add(Layer);
        }
        UStereoLayerComponent* Pupil = AddLayer(RingSize,RingSize,S.Drawing->Ring,16);
        Pupil->RegisterComponent();
        Eclipse = Pupil;
        S.Drawing->Ring.Reset();
        UE_LOG(LogTemp,Log,TEXT("SunForgeInk: %d surfaces ready"),Layers.Num());
    }

    if (S.Pending.IsValid() && S.Pending.IsReady())
    {
        FImages Images = S.Pending.Consume();
        for (int32 I = 0; I < Images.Num(); ++I)
        {
            UStereoLayerComponent* Layer = Layers[I].Get();
            if (!Layer || Images[I].IsEmpty()) continue;
            UTexture2D* Texture = Cast<UTexture2D>(Layer->GetTexture());
            if (!Texture) continue;
            const FSheet& Sheet = S.Drawing->Sheets[I];
            struct FTransfer
            {
                FUpdateTextureRegion2D Region;
                TArray<uint8> Data;
            };
            auto Transfer = MakeShared<FTransfer,ESPMode::ThreadSafe>();
            Transfer->Region = FUpdateTextureRegion2D(0,0,0,0,Sheet.Width,Sheet.Height);
            Transfer->Data = MoveTemp(Images[I]);
            Texture->UpdateTextureRegions(0,1,&Transfer->Region,Sheet.Width*4,4,Transfer->Data.GetData(),
                [Transfer](uint8*, const FUpdateTextureRegion2D*){});
            Layer->SetVisibility(true);
        }
    }
    if (Seconds < 9.25f && !S.Pending.IsValid() && FMath::FloorToInt(Seconds*TickRate) != FMath::FloorToInt(S.LastFrame*TickRate))
    {
        const FVector Eye = Eyes(S.Scale).GetLocation();
        S.Pending = Async(EAsyncExecution::ThreadPool,[Art=S.Drawing, Seconds, Previous=S.LastFrame, Eye]()
        {
            return Paint(Art->Sheets,Seconds,Previous,Art->Surfaces,Eye);
        });
        S.LastFrame = Seconds;
    }

    if (Seconds <= BreakTime || !Eclipse.IsValid()) return;
    if (EclipseDistance <= 0.)
    {
        // The portal opens on the mark. If the player has since turned around,
        // let it break through the newly illuminated surface in front of them.
        const FTransform Head = Eyes(S.Scale);
        const FVector Aim = Head.GetUnitAxis(EAxis::X);
        const FVector ToSource = S.Source - Head.GetLocation();
        FVector Direction = ToSource.GetSafeNormal();
        if (Aim.Dot(Direction) < .65) Direction = Aim;
        EclipseDistance = FMath::Clamp(ToSource.Length()*.88, .65, 2.);
        EclipsePose = InWorld(Owner,FTransform(Direction.Rotation(),Head.GetLocation()+Direction*EclipseDistance),S.Scale);
        Eclipse->SetVisibility(true);
        UE_LOG(LogTemp,Log,TEXT("SunForgeInk: eclipse opened"));
    }
    const double T = Seconds-BreakTime;
    const double Radius = FMath::Min(6., T*T*.25 + 1.28*FMath::Pow(FMath::Max(0.,T-1.7),3.));
    const double Size = FMath::Max(.01,2.*EclipseDistance*Radius)*S.Scale;
    Eclipse->SetQuadSize(FVector2D(Size,Size));
    Eclipse->SetWorldRotation(EclipsePose.GetRotation()*FQuat(FVector::ForwardVector,T*UE_DOUBLE_PI/12.));
    Eclipse->SetWorldLocation(EclipsePose.GetLocation());
}

void FSunForgeInscription::End()
{
    if (Eclipse.IsValid()) Eclipse->DestroyComponent();
    for (auto& Layer : Layers)
        if (Layer.IsValid()) Layer->DestroyComponent();
    Layers.Reset();
    State.Reset();
}

