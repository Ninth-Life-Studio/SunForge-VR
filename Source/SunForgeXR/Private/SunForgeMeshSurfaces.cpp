#include "SunForgeMeshSurfaces.h"

#include "Math/Box2D.h"
#include "Math/RotationMatrix.h"

namespace SunForgeXR
{
namespace MeshDetail
{
    constexpr double MinArea = .10; // square metres
    constexpr double Thickness = .055;

    struct FFace
    {
        const FRoomTriangle* Triangle;
        FVector Center;
        FVector Normal;
        double Area;
    };

    struct FPatch
    {
        FVector Center = FVector::ZeroVector;
        FVector Normal = FVector::ZeroVector;
        double Area = 0.;
        TArray<const FRoomTriangle*> Faces;
    };

    struct FCandidate
    {
        FRoomPlane Plane;
        double Score;
    };

    static TArray<FPatch> Group(const TArray<FRoomTriangle>& Mesh, const FVector& Eye)
    {
        TArray<FFace> Faces;
        Faces.Reserve(Mesh.Num());
        for (const FRoomTriangle& T : Mesh)
        {
            if (T.A.ContainsNaN() || T.B.ContainsNaN() || T.C.ContainsNaN()) continue;
            const FVector A(T.A), B(T.B), C(T.C);
            if ((A - Eye).SizeSquared() > 225. || (B - Eye).SizeSquared() > 225. ||
                (C - Eye).SizeSquared() > 225.) continue;
            FVector N = FVector::CrossProduct(B - A, C - A);
            const double Area = N.Size() * .5;
            if (Area < 1.e-6) continue;
            N /= 2. * Area;
            if (FMath::Abs(N.Z) > .94) N = FVector::UpVector;
            else if (FMath::Abs(N.Z) < .25) N = FVector(N.X, N.Y, 0.).GetSafeNormal();
            else continue;

            const FVector Center = (A + B + C) / 3.;
            const double Depth = N.Dot(Center - Eye);
            if (FMath::Abs(Depth) < .15) continue;
            // Orient local +X away from the viewer regardless of mesh winding.
            Faces.Add({&T, Center, Depth > 0. ? N : -N, Area});
        }

        // Large triangles provide stable seeds. Bound work on scans full of clutter.
        Faces.Sort([](const FFace& A, const FFace& B) { return A.Area > B.Area; });
        TArray<FPatch> Patches;
        for (const FFace& Face : Faces)
        {
            FPatch* Best = nullptr;
            double Distance = Thickness;
            for (FPatch& P : Patches)
            {
                if (P.Normal.Dot(Face.Normal) < .96) continue;
                const double D = FMath::Abs(P.Normal.Dot(Face.Center - P.Center));
                if (D < Distance)
                {
                    Best = &P;
                    Distance = D;
                }
            }
            if (!Best)
            {
                if (Patches.Num() >= 96) continue;
                Best = &Patches.AddDefaulted_GetRef();
            }
            const double Weight = Face.Area / (Best->Area + Face.Area);
            Best->Center += (Face.Center - Best->Center) * Weight;
            Best->Normal = (Best->Normal + (Face.Normal - Best->Normal) * Weight).GetSafeNormal();
            Best->Area += Face.Area;
            Best->Faces.Add(Face.Triangle);
        }
        return Patches;
    }

    // Pixel centres in image space, +U right and +V down. Test both windings.
    static void Rasterize(FVector2D A, FVector2D B, FVector2D C, int32 W, int32 H, TArray<uint8>& Mask)
    {
        const int32 X0 = FMath::Max(0, FMath::FloorToInt32(FMath::Min3(A.X, B.X, C.X)));
        const int32 X1 = FMath::Min(W - 1, FMath::FloorToInt32(FMath::Max3(A.X, B.X, C.X)));
        const int32 Y0 = FMath::Max(0, FMath::FloorToInt32(FMath::Min3(A.Y, B.Y, C.Y)));
        const int32 Y1 = FMath::Min(H - 1, FMath::FloorToInt32(FMath::Max3(A.Y, B.Y, C.Y)));
        for (int32 Y = Y0; Y <= Y1; ++Y)
        for (int32 X = X0; X <= X1; ++X)
        {
            const FVector2D Point(X + .5, Y + .5);
            const double U = FVector2D::CrossProduct(B - A, Point - A);
            const double V = FVector2D::CrossProduct(C - B, Point - B);
            const double S = FVector2D::CrossProduct(A - C, Point - C);
            if (FMath::Min3(U,V,S) >= -1.e-8 || FMath::Max3(U,V,S) <= 1.e-8)
                Mask[Y * W + X] = 255;
        }
    }

    static void Extract(const FPatch& P, const FVector& Eye, const FVector& Aim, TArray<FCandidate>& Out)
    {
        if (P.Area < MinArea) return;
        const bool bHorizontal = FMath::Abs(P.Normal.Z) > .9;
        const double Drop = Eye.Z - P.Center.Z;
        // Tracking origin may be at head height. Never assume Z=0 is the floor.
        if (bHorizontal && (Drop > 1.15 || (Drop > .9 && P.Area > 3.) || (Drop < 0. && Drop > -.3))) return;

        FVector Right = FVector::CrossProduct(FVector::UpVector, bHorizontal ? Aim : P.Normal);
        if (!Right.Normalize()) Right = FVector::RightVector;
        const FTransform Frame(FRotationMatrix::MakeFromXY(P.Normal, Right).ToQuat(), P.Center);
        FBox2D Bounds(ForceInit);
        TArray<FVector2D> Points;
        Points.Reserve(P.Faces.Num() * 3);
        for (const FRoomTriangle* T : P.Faces)
        {
            const FVector A = Frame.InverseTransformPosition(FVector(T->A));
            const FVector B = Frame.InverseTransformPosition(FVector(T->B));
            const FVector C = Frame.InverseTransformPosition(FVector(T->C));
            if (FMath::Max3(FMath::Abs(A.X), FMath::Abs(B.X), FMath::Abs(C.X)) > Thickness * 1.5) continue;
            for (const FVector& V : {A, B, C})
            {
                Points.Emplace(V.Y, -V.Z);
                Bounds += Points.Last();
            }
        }
        if (Points.IsEmpty() || Bounds.GetSize().GetMin() < .22) return;
        const FVector2D Size = Bounds.GetSize();
        const int32 W = FMath::Min(256, FMath::CeilToInt32(Size.X / .04));
        const int32 H = FMath::Min(256, FMath::CeilToInt32(Size.Y / .04));
        const FVector2D Step(Size.X / W, Size.Y / H);
        TArray<uint8> Mask;
        Mask.SetNumZeroed(W * H);
        for (FVector2D& V : Points) V = (V - Bounds.Min) / Step;
        for (int32 I = 0; I < Points.Num(); I += 3)
            Rasterize(Points[I], Points[I+1], Points[I+2], W, H, Mask);

        // Bridge one-cell cracks without propagating the fill into doors or holes.
        for (int32 Y = 1; Y < H - 1; ++Y)
        for (int32 X = 1; X < W - 1; ++X)
        {
            const int32 I = Y * W + X;
            if (!Mask[I] && ((Mask[I-1] == 255 && Mask[I+1] == 255) ||
                             (Mask[I-W] == 255 && Mask[I+W] == 255)))
                Mask[I] = 1;
        }

        // Give the gaze ray priority only when it hits a covered cell, including on distant walls.
        const double Facing = Aim.Dot(P.Normal);
        const double Depth = Facing > .07 ? (P.Center - Eye).Dot(P.Normal) / Facing : -1.;
        int32 Hit = INDEX_NONE;
        if (Depth >= .3 && Depth < 12.)
        {
            const FVector Local = Frame.InverseTransformPosition(Eye + Aim * Depth);
            const int32 X = FMath::FloorToInt32((Local.Y - Bounds.Min.X) / Step.X);
            const int32 Y = FMath::FloorToInt32((-Local.Z - Bounds.Min.Y) / Step.Y);
            if (X >= 0 && X < W && Y >= 0 && Y < H) Hit = Y * W + X;
        }

        // A single infinite plane can describe several disconnected tabletops.
        auto World = [&](double X, double Y)
        {
            return Frame.TransformPosition(FVector(0., Bounds.Min.X + X * Step.X, -Bounds.Min.Y - Y * Step.Y));
        };
        TArray<int32> Cells;
        auto Visit = [&](int32 I)
        {
            if (!Mask[I]) return;
            Mask[I] = 0;
            Cells.Add(I);
        };
        for (int32 Seed = 0; Seed < Mask.Num(); ++Seed)
        {
            if (!Mask[Seed]) continue;
            Cells.Reset();
            Visit(Seed);
            int32 Left = W, Top = H, EndX = 0, EndY = 0;
            for (int32 N = 0; N < Cells.Num(); ++N)
            {
                const int32 I = Cells[N], X = I % W, Y = I / W;
                Left = FMath::Min(Left, X);
                Top = FMath::Min(Top, Y);
                EndX = FMath::Max(EndX, X + 1);
                EndY = FMath::Max(EndY, Y + 1);
                if (X > 0) Visit(I - 1);
                if (Y > 0) Visit(I - W);
                if (X + 1 < W) Visit(I + 1);
                if (Y + 1 < H) Visit(I + W);
            }
            const double Area = Cells.Num() * Step.X * Step.Y;
            const FVector2D Extent((EndX - Left) * Step.X, (EndY - Top) * Step.Y);
            if (Area < MinArea || Extent.GetMin() < .22) continue;

            FCandidate& Candidate = Out.AddDefaulted_GetRef();
            FRoomPlane& Plane = Candidate.Plane;
            Plane.Kind = !bHorizontal ? ERoomKind::Wall : Drop > 0. ? ERoomKind::Table : ERoomKind::Ceiling;
            Plane.Pose = FTransform(Frame.GetRotation(), World((Left + EndX) * .5, (Top + EndY) * .5));
            Plane.Size = Extent;
            Plane.MaskSize = FIntPoint(EndX - Left, EndY - Top);
            Plane.Coverage.SetNumZeroed(Plane.MaskSize.X * Plane.MaskSize.Y);
            double Best = -10.;
            for (const int32 I : Cells)
            {
                const int32 X = I % W, Y = I / W;
                Plane.Coverage[(Y - Top) * Plane.MaskSize.X + X - Left] = 255;
                const FVector Delta = World(X + .5, Y + .5) - Eye;
                const double Distance = FMath::Max(.01, Delta.Size());
                Best = FMath::Max(Best, Aim.Dot(Delta) / Distance - .025 * Distance);
            }
            Candidate.Score = Hit != INDEX_NONE && Cells.Contains(Hit)
                ? 20. - Depth : Best + .025 * FMath::Min(Area, 2.);
        }
    }
}

TArray<FRoomPlane> MeshSurfaces(const TArray<FRoomTriangle>& Mesh, const FVector& Eye, const FVector& Aim)
{
    TArray<MeshDetail::FCandidate> Candidates;
    for (const MeshDetail::FPatch& Patch : MeshDetail::Group(Mesh, Eye))
        MeshDetail::Extract(Patch, Eye, Aim, Candidates);
    Candidates.Sort([](const MeshDetail::FCandidate& A, const MeshDetail::FCandidate& B)
    {
        return A.Score > B.Score;
    });
    TArray<FRoomPlane> Planes;
    for (int32 I = 0; I < FMath::Min(8, Candidates.Num()); ++I)
        Planes.Add(MoveTemp(Candidates[I].Plane));
    return Planes;
}
}
