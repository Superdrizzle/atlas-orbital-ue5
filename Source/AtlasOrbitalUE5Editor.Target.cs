using UnrealBuildTool;
using System.Collections.Generic;

public class AtlasOrbitalUE5EditorTarget : TargetRules
{
    public AtlasOrbitalUE5EditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("AtlasOrbitalUE5");
    }
}
