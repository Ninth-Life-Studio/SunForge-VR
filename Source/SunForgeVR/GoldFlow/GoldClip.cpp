#include "GoldClip.h"

#include "Math/Box2D.h"

namespace GoldFlow
{
namespace ClipDetail
{
    constexpr int32 MaxVertices = 300000;
    constexpr double MinArea2 = 1.e-9; // twice the area in square centimetres

    struct FFaceInfo
    {
        const FSurfaceFace* Face;
        FBox2D Box;
        double Area2;
        int32 LastTriangle = INDEX_NONE;
    };

    static double Cross(const FVector2D& A, const FVector2D& B)
    {
        return FVector2D::CrossProduct(A, B);
    }

    static FInkVertex Between(const FInkVertex& A, const FInkVertex& B, double T)
    {
        return {FMath::Lerp(A.Point, B.Point, T), FMath::Lerp(A.UV0, B.UV0, T),
            FMath::Lerp(A.UV1, B.UV1, T), FMath::Lerp(A.UV2, B.UV2, T)};
    }

    // A convex triangle clipped by three half-planes has at most six corners.
    using FPolygon = TArray<FInkVertex, TInlineAllocator<6>>;

    static void ClipEdge(const FPolygon& In, FPolygon& Out, const FVector2D& Start,
        const FVector2D& End, double Sign)
    {
        Out.Reset();
        const FVector2D Edge = End - Start;
        const double Tolerance = 1.e-10 * Edge.Size();
        auto Side = [&](const FInkVertex& V)
        {
            const double D = Sign * Cross(Edge, V.Point - Start);
            return FMath::Abs(D) <= Tolerance ? 0. : D;
        };
        const FInkVertex* Previous = &In.Last();
        double D0 = Side(*Previous);
        for (const FInkVertex& Current : In)
        {
            const double D1 = Side(Current);
            // Strict crossings only. A vertex on the edge is emitted once.
            if ((D0 < 0. && D1 > 0.) || (D0 > 0. && D1 < 0.))
                Out.Add(Between(*Previous, Current, D0 / (D0 - D1)));
            if (D1 >= 0.) Out.Add(Current);
            Previous = &Current;
            D0 = D1;
        }
    }

    static bool Append(const FFaceInfo& Info, const FPolygon& Ink, FProcMeshSection& Section)
    {
        const FSurfaceFace& Face = *Info.Face;
        const FVector2D* UV = Face.UV;
        const double Sign = Info.Area2 > 0. ? 1. : -1.;
        FPolygon A, B;
        ClipEdge(Ink, A, UV[0], UV[1], Sign);
        if (A.Num() < 3) return true;
        ClipEdge(A, B, UV[1], UV[2], Sign);
        if (B.Num() < 3) return true;
        ClipEdge(B, A, UV[2], UV[0], Sign);
        if (A.Num() < 3) return true;

        const int32 Base = Section.ProcVertexBuffer.Num();
        const int32 FirstIndex = Section.ProcIndexBuffer.Num();
        for (int32 K = 2; K < A.Num(); ++K)
        {
            const double FanArea = Cross(A[K-1].Point - A[0].Point, A[K].Point - A[0].Point);
            if (FMath::Abs(FanArea) <= MinArea2) continue;
            Section.ProcIndexBuffer.Add(Base);
            Section.ProcIndexBuffer.Add(Base + K - 1);
            Section.ProcIndexBuffer.Add(Base + K);
        }
        if (Section.ProcIndexBuffer.Num() == FirstIndex) return true;
        if (Base + A.Num() > MaxVertices) return false;

        const FVector AB = Face.P[1] - Face.P[0];
        const FVector AC = Face.P[2] - Face.P[0];
        const FVector Normal = FVector::CrossProduct(AB, AC).GetSafeNormal(1.e-18);
        const FProcMeshTangent Tangent(AB.GetSafeNormal(1.e-18), false);
        for (const FInkVertex& Corner : A)
        {
            const FVector2D D = Corner.Point - UV[0];
            const double U = Cross(D, UV[2] - UV[0]) / Info.Area2;
            const double V = Cross(UV[1] - UV[0], D) / Info.Area2;
            FProcMeshVertex& Vertex = Section.ProcVertexBuffer.AddDefaulted_GetRef();
            Vertex.Position = Face.P[0] + AB * U + AC * V;
            Vertex.Normal = Normal;
            Vertex.Tangent = Tangent;
            Vertex.UV0 = Corner.UV0;
            Vertex.UV1 = Corner.UV1;
            Vertex.UV2 = Corner.UV2;
            Section.SectionLocalBox += Vertex.Position;
        }
        return true;
    }
}

bool Clip(const TArray<FSurfaceFace>& Surface, const TArray<FInkVertex>& Ink,
    const TArray<int32>& InkIndices, FProcMeshSection& Out)
{
    using namespace ClipDetail;
    Out.Reset();
    if (Surface.IsEmpty() || Surface.Num() > 100000 || Ink.IsEmpty() || Ink.Num() > 600000 ||
        InkIndices.IsEmpty() || InkIndices.Num() % 3 || InkIndices.Num() > 600000) return false;

    FBox2D Bounds(ForceInit);
    TArray<FFaceInfo> Faces;
    Faces.Reserve(Surface.Num());
    for (const FSurfaceFace& Face : Surface)
    {
        FBox2D Box(ForceInit);
        for (int32 I = 0; I < 3; ++I)
        {
            if (Face.P[I].ContainsNaN() || Face.UV[I].ContainsNaN()) return false;
            Box += Face.UV[I];
        }
        const double Area = Cross(Face.UV[1] - Face.UV[0], Face.UV[2] - Face.UV[0]);
        if (FMath::Abs(Area) <= FMath::Max(MinArea2, 1.e-10 * Box.GetSize().SizeSquared())) continue;
        if (FVector::CrossProduct(Face.P[1] - Face.P[0], Face.P[2] - Face.P[0]).SizeSquared() <= 1.e-18) continue;
        Faces.Add({&Face, Box, Area});
        Bounds += Box;
    }
    if (Faces.IsEmpty()) return false;

    // Index the chart once. LastTriangle deduplicates faces spanning multiple cells.
    const int32 Side = FMath::Clamp(FMath::CeilToInt32(FMath::Sqrt(double(Faces.Num()))), 4, 96);
    const FVector2D Scale = FVector2D(Side, Side) / Bounds.GetSize();
    auto Cell = [&](FVector2D Point)
    {
        const FVector2D P = (Point - Bounds.Min) * Scale;
        return FIntPoint(FMath::FloorToInt32(FMath::Clamp(P.X, 0., double(Side - 1))),
                         FMath::FloorToInt32(FMath::Clamp(P.Y, 0., double(Side - 1))));
    };
    TArray<TArray<int32>> Grid;
    Grid.SetNum(Side * Side);
    int32 EntriesLeft = 1500000;
    for (int32 I = 0; I < Faces.Num(); ++I)
    {
        const FIntPoint Min = Cell(Faces[I].Box.Min), Max = Cell(Faces[I].Box.Max);
        EntriesLeft -= (Max.X - Min.X + 1) * (Max.Y - Min.Y + 1);
        if (EntriesLeft < 0) return false;
        for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
        for (int32 X = Min.X; X <= Max.X; ++X)
            Grid[Y * Side + X].Add(I);
    }

    FProcMeshSection Result;
    Result.bEnableCollision = false;
    Result.bSectionVisible = true;
    Result.ProcVertexBuffer.Reserve(FMath::Min(MaxVertices, InkIndices.Num()));
    Result.ProcIndexBuffer.Reserve(InkIndices.Num());
    int32 VisitsLeft = 8000000;
    FPolygon Triangle;
    for (int32 I = 0; I < InkIndices.Num(); I += 3)
    {
        Triangle.Reset();
        FBox2D Box(ForceInit);
        for (int32 J = 0; J < 3; ++J)
        {
            const int32 Index = InkIndices[I + J];
            if (!Ink.IsValidIndex(Index)) return false;
            const FInkVertex& V = Ink[Index];
            if (V.Point.ContainsNaN() || V.UV0.ContainsNaN() || V.UV1.ContainsNaN() || V.UV2.ContainsNaN()) return false;
            Box += V.Point;
            Triangle.Add(V);
        }
        if (!Box.Intersect(Bounds) || FMath::Abs(Cross(Triangle[1].Point - Triangle[0].Point,
            Triangle[2].Point - Triangle[0].Point)) <= MinArea2) continue;
        const FIntPoint Min = Cell(Box.Min), Max = Cell(Box.Max);
        for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
        for (int32 X = Min.X; X <= Max.X; ++X)
        {
            const TArray<int32>& Bucket = Grid[Y * Side + X];
            VisitsLeft -= 1 + Bucket.Num();
            if (VisitsLeft < 0) return false;
            for (int32 Index : Bucket)
            {
                FFaceInfo& Info = Faces[Index];
                if (Info.LastTriangle == I) continue;
                Info.LastTriangle = I;
                if (Box.Intersect(Info.Box) && !Append(Info, Triangle, Result)) return false;
            }
        }
    }
    if (Result.ProcIndexBuffer.IsEmpty()) return false;
    Out = MoveTemp(Result);
    return true;
}
}
