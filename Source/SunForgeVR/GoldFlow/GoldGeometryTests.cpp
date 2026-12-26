#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GoldClip.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSunForgeGoldSurfaceTest, "SunForge.GoldFlow.Surface",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSunForgeGoldSurfaceTest::RunTest(const FString& Parameters)
{
    using namespace GoldFlow;

    // A 20 cm tabletop folds down at X=7. Its two seam endpoints are duplicated
    // on the vertical face. A separate sheet sits just 1 cm below the seed.
    const TArray<FVector> Points = {
        {-13,-12,0}, {7,-12,0}, {7,12,0}, {-13,12,0},
        {7,-12,0}, {7,-12,-20}, {7,12,-20}, {7,12,0},
        {-8,-6,-1}, {4,-5,-1}, {-2,4,-1}
    };
    const auto Chart = [](const FVector& P) { return FVector2D(P.X - P.Z, P.Y); };
    const auto MakeInk = [](double U, double V)
    {
        return FInkVertex{{U,V}, {U / 25., (V + 1.) / 3.}, {V - U, 2. * U + V}, {3. + V, 8. - U}};
    };
    const TArray<FInkVertex> Ribbon = {MakeInk(-5,-1), MakeInk(20,-1), MakeInk(20,2), MakeInk(-5,2)};
    const TArray<int32> InkIndices = {0,1,2, 0,2,3};
    TArray<FSurfaceFace> Patch;
    FProcMeshSection Section;
    constexpr double Eps = .001;

    for (bool bReversed : {false, true})
    {
        // Reverse the whole vertical patch independently of the seed's winding.
        const TArray<int32> Faces = bReversed
            ? TArray<int32>{0,1,2, 0,2,3, 4,6,5, 4,7,6, 8,9,10}
            : TArray<int32>{0,1,2, 0,2,3, 4,5,6, 4,6,7, 8,9,10};
        Patch.Reset();
        if (!TestTrue(TEXT("Unfold across a welded right angle"), Unfold(Points, Faces, FVector::ZeroVector,
            FVector::XAxisVector, FVector::YAxisVector, 50., Patch))) return false;
        TestEqual(TEXT("Only the connected faces are reachable"), Patch.Num(), 4);
        for (const FSurfaceFace& Face : Patch)
        {
            for (int32 J = 0; J < 3; ++J)
            {
                const FVector& P = Face.P[J];
                TestTrue(TEXT("No jump to the nearby sheet"), FMath::Abs(P.Z) < Eps || FMath::Abs(P.X-7.) < Eps);
                TestTrue(TEXT("Both windings preserve signed distance across the seam"),
                    Face.UV[J].Equals(Chart(P), Eps));
            }
        }

        if (!TestTrue(TEXT("Clip a 3 cm wide ribbon"), Clip(Patch, Ribbon, InkIndices, Section))) return false;
        const auto& Vertices = Section.ProcVertexBuffer;
        const auto& Indices = Section.ProcIndexBuffer;
        if (!TestEqual(TEXT("Complete output triangles"), Indices.Num() % 3, 0)) return false;
        for (const FProcMeshVertex& Vertex : Vertices)
        {
            const FVector2D UV = Chart(Vertex.Position);
            const FInkVertex Expected = MakeInk(UV.X, UV.Y);
            TestTrue(TEXT("Clipped points stay inside the ribbon"), UV.X >= -5. - Eps && UV.X <= 20. + Eps &&
                UV.Y >= -1. - Eps && UV.Y <= 2. + Eps);
            TestTrue(TEXT("All UV channels remain continuous at new vertices"), Vertex.UV0.Equals(Expected.UV0, Eps)
                && Vertex.UV1.Equals(Expected.UV1, Eps) && Vertex.UV2.Equals(Expected.UV2, Eps));
        }

        double Area[2] = {}, SeamLength[2] = {};
        for (int32 I = 0; I < Indices.Num(); I += 3)
        {
            FVector P[3];
            bool bTop = true, bSide = true;
            for (int32 J = 0; J < 3; ++J)
            {
                const uint32 Index = Indices[I+J];
                if (!TestTrue(TEXT("Valid output index"), Index < uint32(Vertices.Num()))) return false;
                P[J] = Vertices[Index].Position;
                bTop &= FMath::Abs(P[J].Z) < Eps;
                bSide &= FMath::Abs(P[J].X-7.) < Eps;
            }
            TestTrue(TEXT("No triangle bridges open space"), bTop != bSide);
            const int32 Plane = bTop ? 0 : 1;
            const double Size = .5 * FVector::CrossProduct(P[1]-P[0], P[2]-P[0]).Size();
            TestTrue(TEXT("Positive triangle area"), Size > UE_DOUBLE_SMALL_NUMBER);
            Area[Plane] += Size;
            for (int32 J = 0; J < 3; ++J)
            {
                const FVector& A = P[J];
                const FVector& B = P[(J+1)%3];
                if (FMath::Abs(Chart(A).X-7.) < Eps && FMath::Abs(Chart(B).X-7.) < Eps)
                    SeamLength[Plane] += FMath::Abs(A.Y-B.Y);
            }
        }
        TestEqual(TEXT("Top coverage, 12 x 3 cm"), Area[0], 36., Eps);
        TestEqual(TEXT("Side coverage, 13 x 3 cm"), Area[1], 39., Eps);
        TestEqual(TEXT("Top reaches the entire crease"), SeamLength[0], 3., Eps);
        TestEqual(TEXT("Side reaches the entire crease"), SeamLength[1], 3., Eps);
    }

    TestFalse(TEXT("Degenerate ink"), Clip(Patch, Ribbon, {0,0,1}, Section));
    TestTrue(TEXT("Rejected ink clears prior geometry"),
        Section.ProcIndexBuffer.IsEmpty() && Section.ProcVertexBuffer.IsEmpty());
    TestFalse(TEXT("Empty chart"), Clip({}, Ribbon, InkIndices, Section));
    TestFalse(TEXT("Empty ink"), Clip(Patch, {}, {}, Section));
    // A 1 mm gap exceeds the half-millimetre weld tolerance.
    TArray<FVector> Separated = Points;
    Separated[4].Z = Separated[7].Z = -.1;
    TestTrue(TEXT("The seed remains valid beside a gap"), Unfold(Separated, {0,1,2, 0,2,3, 4,5,6, 4,6,7},
        FVector::ZeroVector, FVector::XAxisVector, FVector::YAxisVector, 50., Patch));
    TestEqual(TEXT("The gap stops propagation"), Patch.Num(), 2);
    TestFalse(TEXT("Zero-area surface"), Unfold(Points, {0,0,1}, FVector::ZeroVector,
        FVector::XAxisVector, FVector::YAxisVector, 50., Patch));
    TestFalse(TEXT("Empty mesh"), Unfold({}, {}, FVector::ZeroVector,
        FVector::XAxisVector, FVector::YAxisVector, 50., Patch));
    return !HasAnyErrors();
}

#endif
