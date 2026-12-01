// StreetFootball game target (Windows, UE 5.8).
using UnrealBuildTool;
using System.Collections.Generic;

public class StreetFootballTarget : TargetRules
{
	public StreetFootballTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		ExtraModuleNames.AddRange(new string[] { "StreetFootball" });
	}
}
