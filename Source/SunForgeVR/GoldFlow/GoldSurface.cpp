#include "GoldSurface.h"

namespace GoldFlow::Surface
{
    constexpr int32 MaxTriangles = 131072;
    constexpr double Weld = .05; // Half a millimetre, including across block boundaries.
    constexpr double WeldSq = Weld * Weld;

    static bool Valid(const FVector& P)
    {
        // Keep the spatial hash within signed 32-bit coordinates.
        return !P.ContainsNaN() && P.GetAbsMax() < 1.e7;
    }

    static bool Usable(const FVector& A, const FVector& B, const FVector& C)
    {
        const FVector AB = B - A, AC = C - A;
        const double X = AB.SizeSquared(), Y = AC.SizeSquared(), Z = (C - B).SizeSquared();
        return FMath::Min3(X, Y, Z) > WeldSq
            && (AB ^ AC).SizeSquared() > FMath::Max3(X, Y, Z) * 1.e-8;
    }

    struct FPoint
    {
        FVector P;
        FVector2D UV = FVector2D::ZeroVector;
        int32 Next = INDEX_NONE;
        bool bMapped = false;
    };

    struct FTri
    {
        int32 V[3];
        // Neighbour half-edge opposite V[i], encoded as 3 * triangle + corner.
        int32 Link[3] = { INDEX_NONE, INDEX_NONE, INDEX_NONE };
        bool bVisited = false;
    };

    struct FTopology
    {
        TArray<FPoint> Points;
        TArray<FTri> Tris;
        TMap<FIntVector, int32> Cells;
        TMap<uint64, int32> Edges;

        int32 WeldPoint(const FVector& P)
        {
            const FIntVector Cell(FMath::FloorToInt32(P.X / Weld),
                FMath::FloorToInt32(P.Y / Weld), FMath::FloorToInt32(P.Z / Weld));
            // PICO often repeats a vertex verbatim in unindexed triangles.
            if (const int32* Exact = Cells.Find(Cell))
                if (Points[*Exact].P == P) return *Exact;
            int32 Best = INDEX_NONE;
            double BestSq = WeldSq;
            for (int32 X = -1; X <= 1; ++X)
            for (int32 Y = -1; Y <= 1; ++Y)
            for (int32 Z = -1; Z <= 1; ++Z)
            {
                const int32* Head = Cells.Find(Cell + FIntVector(X, Y, Z));
                if (!Head) continue;
                for (int32 I = *Head; I != INDEX_NONE; I = Points[I].Next)
                {
                    const double D = (P - Points[I].P).SizeSquared();
                    if (D == 0.) return I;
                    if (D <= BestSq) { BestSq = D; Best = I; }
                }
            }
            if (Best != INDEX_NONE) return Best;

            int32& Head = Cells.FindOrAdd(Cell, INDEX_NONE);
            Head = Points.Add(FPoint{P, FVector2D::ZeroVector, Head});
            return Head;
        }

        void Connect(int32 T, int32 I)
        {
            FTri& Tri = Tris[T];
            const int32 A = Tri.V[(I+1)%3], B = Tri.V[(I+2)%3];
            const uint64 Key = (uint64(FMath::Min(A,B)) << 32) | uint32(FMath::Max(A,B));
            const int32 Half = T * 3 + I;
            int32* Found = Edges.Find(Key);
            if (!Found) { Edges.Add(Key, Half); return; }
            if (*Found == INDEX_NONE) return;

            int32& Twin = Tris[*Found / 3].Link[*Found % 3];
            if (Twin == INDEX_NONE)
            {
                Twin = Half;
                Tri.Link[I] = *Found;
            }
            else
            {
                // Three or more incident faces have no unambiguous continuation.
                Tris[Twin / 3].Link[Twin % 3] = INDEX_NONE;
                Twin = INDEX_NONE;
                *Found = INDEX_NONE;
            }
        }

        void Build(const TArray<FVector>& Vertices, const TArray<int32>& Indices,
            const TArray<int32>& Candidates, const FVector& Seed, double Radius)
        {
            TArray<int32> Remap;
            Remap.Init(INDEX_NONE, Vertices.Num());
            TSet<FIntVector> Seen;
            const double R2 = FMath::Square(Radius + Weld);
            for (const int32 Offset : Candidates)
            {
                const int32* Ids = &Indices[Offset];
                const FVector& A = Vertices[Ids[0]];
                const FVector& B = Vertices[Ids[1]];
                const FVector& C = Vertices[Ids[2]];
                if (FBox(A.ComponentMin(B).ComponentMin(C), A.ComponentMax(B).ComponentMax(C))
                    .ComputeSquaredDistanceToPoint(Seed) > R2) continue;

                FTri Tri;
                for (int32 I = 0; I < 3; ++I)
                {
                    int32& Id = Remap[Ids[I]];
                    if (Id == INDEX_NONE) Id = WeldPoint(Vertices[Ids[I]]);
                    Tri.V[I] = Id;
                }
                const int32 X = Tri.V[0], Y = Tri.V[1], Z = Tri.V[2];
                if (!Usable(Points[X].P, Points[Y].P, Points[Z].P)) continue;
                const int32 Lo = FMath::Min3(X,Y,Z), Hi = FMath::Max3(X,Y,Z);
                bool bDuplicate = false;
                Seen.Add(FIntVector(Lo, X+Y+Z-Lo-Hi, Hi), &bDuplicate);
                if (bDuplicate) continue;
                const int32 T = Tris.Add(Tri);
                for (int32 I = 0; I < 3; ++I) Connect(T, I);
            }
            Cells.Empty();
            Edges.Empty();
        }
    };

    static void Basis(const FVector& Normal, const FVector& Right, const FVector& Up,
        FVector& X, FVector& Y)
    {
        X = Right - Normal * (Right | Normal);
        Y = Up - Normal * (Up | Normal);
        if (X.Normalize())
        {
            Y -= X * (X | Y);
            if (!Y.Normalize()) Y = Normal ^ X;
        }
        else if (Y.Normalize()) X = Y ^ Normal;
        else Normal.FindBestAxisVectors(X, Y);
    }

    static double Side(const FVector2D& Dir, const FVector2D& V)
    {
        return Dir.X * V.Y - Dir.Y * V.X;
    }

    // Unfold the two triangles onto opposite sides of the same directed edge.
    // The sign comes from the parent UV, independent of either index winding.
    static FVector2D Across(const FPoint& A, const FPoint& B, const FVector2D& Parent,
        const FPoint& Child)
    {
        const FVector Axis = (B.P - A.P).GetSafeNormal();
        const FVector Offset = Child.P - A.P;
        const FVector2D U = (B.UV - A.UV).GetSafeNormal();
        const FVector2D V(-U.Y, U.X);
        const double Height = (Axis ^ Offset).Size();
        return A.UV + U * (Axis | Offset)
            + V * (Side(U, Parent - A.UV) > 0. ? -Height : Height);
    }
}

namespace GoldFlow
{
    bool Unfold(const TArray<FVector>& Vertices, const TArray<int32>& Indices,
        const FVector& Origin, const FVector& Right, const FVector& Up,
        double Radius, TArray<FSurfaceFace>& Out)
    {
        using namespace Surface;
        Out.Reset();
        if (!Valid(Origin) || !Valid(Right) || !Valid(Up) || !FMath::IsFinite(Radius) || Radius <= 0.
            || Vertices.Num() > 8 * MaxTriangles || Indices.Num() / 3 > MaxTriangles) return false;

        TArray<int32> Candidates;
        int32 SeedIndex = INDEX_NONE;
        FVector Seed = Origin;
        double NearestSq = FMath::Square(Radius);
        for (int32 I = 0; I + 2 < Indices.Num(); I += 3)
        {
            const int32 X = Indices[I], Y = Indices[I+1], Z = Indices[I+2];
            if (!Vertices.IsValidIndex(X) || !Vertices.IsValidIndex(Y) || !Vertices.IsValidIndex(Z)) continue;
            const FVector& A = Vertices[X];
            const FVector& B = Vertices[Y];
            const FVector& C = Vertices[Z];
            if (!Valid(A) || !Valid(B) || !Valid(C) || !Usable(A,B,C)) continue;
            const FBox Bounds(A.ComponentMin(B).ComponentMin(C), A.ComponentMax(B).ComponentMax(C));
            const double MinSq = Bounds.ComputeSquaredDistanceToPoint(Origin);
            if (MinSq > FMath::Square(2. * Radius + Weld)) continue;
            const int32 Slot = Candidates.Add(I);
            if (MinSq > NearestSq || NearestSq == 0.) continue;
            const FVector Hit = FMath::ClosestPointOnTriangleToPoint(Origin, A, B, C);
            const double D = (Hit - Origin).SizeSquared();
            if (D < NearestSq || (D == NearestSq && SeedIndex == INDEX_NONE))
            {
                SeedIndex = Slot;
                NearestSq = D;
                Seed = Hit;
            }
        }
        if (SeedIndex == INDEX_NONE) return false;
        // Weld the seed first so nearby duplicates cannot move its origin.
        Candidates.Swap(0, SeedIndex);
        FTopology Mesh;
        Mesh.Build(Vertices, Indices, Candidates, Seed, Radius);
        if (Mesh.Tris.IsEmpty()) return false;
        FTri& Root = Mesh.Tris[0];
        const FVector A0 = Mesh.Points[Root.V[0]].P;
        const FVector B0 = Mesh.Points[Root.V[1]].P;
        const FVector C0 = Mesh.Points[Root.V[2]].P;
        FVector AxisX, AxisY;
        Basis(((B0 - A0) ^ (C0 - A0)).GetSafeNormal(1.e-20), Right, Up, AxisX, AxisY);
        for (const int32 Id : Root.V)
        {
            Surface::FPoint& Point = Mesh.Points[Id];
            const FVector Delta = Point.P - Seed;
            Point.UV = FVector2D(Delta | AxisX, Delta | AxisY);
            Point.bMapped = true;
        }

        TArray<int32> Queue;
        Root.bVisited = true;
        Queue.Add(0);
        const double RadiusSq = FMath::Square(Radius);
        for (int32 Head = 0; Head < Queue.Num(); ++Head)
        {
            const FTri& Face = Mesh.Tris[Queue[Head]];
            FSurfaceFace& Output = Out.AddDefaulted_GetRef();
            for (int32 I = 0; I < 3; ++I)
            {
                const Surface::FPoint& P = Mesh.Points[Face.V[I]];
                Output.P[I] = P.P;
                Output.UV[I] = P.UV;
                const int32 Twin = Face.Link[I];
                if (Twin == INDEX_NONE) continue;
                FTri& Next = Mesh.Tris[Twin / 3];
                if (Next.bVisited) continue;
                const Surface::FPoint& A = Mesh.Points[Face.V[(I+1)%3]];
                const Surface::FPoint& B = Mesh.Points[Face.V[(I+2)%3]];
                const FVector2D Edge = B.UV - A.UV;
                if (Edge.SizeSquared() < 1.e-12) continue;
                const double T = FMath::Clamp(-(A.UV | Edge) / Edge.SizeSquared(), 0., 1.);
                if ((A.UV + Edge * T).SizeSquared() > RadiusSq) continue;

                Surface::FPoint& Child = Mesh.Points[Next.V[Twin % 3]];
                if (!Child.bMapped)
                {
                    Child.UV = Across(A, B, P.UV, Child);
                    Child.bMapped = true;
                }
                // A loop around a curved surface may not close isometrically.
                // Reuse shared UVs but never fold a face back over its parent.
                else if (Side(Edge, P.UV - A.UV) * Side(Edge, Child.UV - A.UV) >= 0.) continue;
                Next.bVisited = true;
                Queue.Add(Twin / 3);
            }
        }
        return !Out.IsEmpty();
    }
}
