using UnrealBuildTool;

public class SunForgeVREditorTarget : TargetRules
{
    public SunForgeVREditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("SunForgeVR");
    }
}
