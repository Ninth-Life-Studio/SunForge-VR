#pragma once

#if WITH_EDITOR
class UProceduralMeshComponent;

namespace SunForgeGate
{
    enum class EStonePart { Steps, Landing, Terrace, Plinth };
    void BuildStone(UProceduralMeshComponent* Mesh, EStonePart Part);
    void BuildFrame(UProceduralMeshComponent* Mesh);
}
#endif
