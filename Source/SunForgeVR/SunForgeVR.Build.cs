using UnrealBuildTool;

public class SunForgeVR : ModuleRules
{
    public SunForgeVR(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] { "HeadMountedDisplay", "InputCore", "XRBase", "MediaAssets", "AudioMixer", "RHI", "ProceduralMeshComponent" });
        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.AddRange(new[] { "AssetRegistry", "MeshDescription", "StaticMeshDescription", "UnrealEd" });
        }
        if (Target.Platform == UnrealTargetPlatform.Android || Target.Platform == UnrealTargetPlatform.Win64)
        {
            PrivateDependencyModuleNames.Add("SunForgeXR");
        }
        if (Target.Platform == UnrealTargetPlatform.Android)
        {
            PrivateDependencyModuleNames.Add("AndroidPermission");
            AdditionalPropertiesForReceipt.Add("AndroidPlugin",
                System.IO.Path.Combine(ModuleDirectory, "SunForgePico_UPL.xml"));
        }
    }
}
