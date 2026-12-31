using UnrealBuildTool;
using System.Collections.Generic;

public class AtlasOrbitalUE5Target : TargetRules
{
    public AtlasOrbitalUE5Target(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("AtlasOrbitalUE5");
    }
}
