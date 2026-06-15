using UnrealBuildTool;
using System.Collections.Generic;

public class CarnivalTarget : TargetRules
{
    public CarnivalTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Carnival");
    }
}
