using UnrealBuildTool;

public class KitchenSimTarget : TargetRules
{
    public KitchenSimTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("KitchenSim");
        // Source files are UTF-8 with Hebrew string literals in TEXT().
        if (Target.Platform == UnrealTargetPlatform.Win64)
        {
            AdditionalCompilerArguments = "/utf-8";
        }
    }
}
