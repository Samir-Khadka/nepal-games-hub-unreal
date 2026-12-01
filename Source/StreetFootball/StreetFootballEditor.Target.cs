// StreetFootball editor target (UE 5.8).
using UnrealBuildTool;
using System.Collections.Generic;

public class StreetFootballEditorTarget : TargetRules
{
	public StreetFootballEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		ExtraModuleNames.AddRange(new string[] { "StreetFootball" });
	}
}
