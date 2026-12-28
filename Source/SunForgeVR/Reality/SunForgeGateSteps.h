#pragma once

class UProceduralMeshComponent;
class UStaticMesh;
class UMaterialInterface;

namespace SunForgeGate
{
    /** Null ColumnMaterial selects the legacy dragon-only meshes on procedural shafts. */
    void BuildSteps(UProceduralMeshComponent* Mesh,UStaticMesh* NearMesh,UStaticMesh* FarMesh,
                    UMaterialInterface* ColumnMaterial);
    /** Fixed jambs and lintel in threshold coordinates. The leaves pivot independently. */
    void BuildFrame(UProceduralMeshComponent* Mesh);
}
