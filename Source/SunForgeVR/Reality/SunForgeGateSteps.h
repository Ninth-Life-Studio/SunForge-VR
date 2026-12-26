#pragma once

class UProceduralMeshComponent;

namespace SunForgeGate
{
    /** Creates one static, collision-free path in the frame of the open gate. */
    void BuildSteps(UProceduralMeshComponent* Mesh);
    /** Fixed jambs and lintel in threshold coordinates. The leaves pivot independently. */
    void BuildFrame(UProceduralMeshComponent* Mesh);
}
