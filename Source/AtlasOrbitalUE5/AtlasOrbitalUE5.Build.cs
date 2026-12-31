using UnrealBuildTool;

public class AtlasOrbitalUE5 : ModuleRules
{
    public AtlasOrbitalUE5(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core", "CoreUObject", "Engine", "InputCore",
            "UMG", "Slate", "SlateCore", "Json", "JsonUtilities",
            "ProceduralMeshComponent", "HTTP"
        });
    }
}
