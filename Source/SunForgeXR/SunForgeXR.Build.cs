using UnrealBuildTool;

public class SunForgeXR : ModuleRules
{
    public SunForgeXR(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.Add("Core");
        if (Target.Platform != UnrealTargetPlatform.Android) return;
        PrivateDependencyModuleNames.AddRange(new[] {
            "CoreUObject", "Engine", "HeadMountedDisplay", "XRBase",
            "AugmentedReality", "InputCore", "OpenXRHMD", "RHI", "RenderCore"
        });
        AddEngineThirdPartyPrivateStaticDependencies(Target, "OpenXR");
    }
}

