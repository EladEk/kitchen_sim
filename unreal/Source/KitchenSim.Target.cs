using UnrealBuildTool;

public class KitchenSimTarget : TargetRules
{
    public KitchenSimTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("KitchenSim");
    }
}
