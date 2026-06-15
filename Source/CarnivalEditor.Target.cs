using UnrealBuildTool;
using System.Collections.Generic;

public class CarnivalEditorTarget : TargetRules
{
    public CarnivalEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Carnival");
    }
}
