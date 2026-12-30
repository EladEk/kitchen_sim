using UnrealBuildTool;

public class KitchenSimEditorTarget : TargetRules
{
    public KitchenSimEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("KitchenSim");
    }
}
