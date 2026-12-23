using UnrealBuildTool;

public class SunForgeVR : ModuleRules
{
    public SunForgeVR(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] { "HeadMountedDisplay", "InputCore", "XRBase" });
        if (Target.Platform == UnrealTargetPlatform.Android)
        {
            AdditionalPropertiesForReceipt.Add("AndroidPlugin",
                System.IO.Path.Combine(ModuleDirectory, "SunForgePico_UPL.xml"));
        }
    }
}
