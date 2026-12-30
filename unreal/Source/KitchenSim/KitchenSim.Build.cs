using UnrealBuildTool;

public class KitchenSim : ModuleRules
{
    public KitchenSim(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "Json", "ProceduralMeshComponent"
        });
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore" });
        // Source files are UTF-8 with Hebrew string literals in TEXT().
        if (target.Platform == UnrealTargetPlatform.Win64)
        {
            AdditionalCompilerArguments += " /utf-8";
        }
    }
}
