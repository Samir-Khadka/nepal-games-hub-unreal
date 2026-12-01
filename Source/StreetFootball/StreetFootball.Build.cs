// StreetFootball module build rules (UE 5.8).
using UnrealBuildTool;

public class StreetFootball : ModuleRules
{
	public StreetFootball(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			// EnhancedInput is listed for a future migration to Enhanced Input.
			// The gameplay code in this module currently uses classic input
			// (BindAction / BindAxis in AStreetFootballPlayerController),
			// so EnhancedInput is not required by any code below yet.
			"EnhancedInput",
			"UMG",
			"AIModule",
			"GameplayTasks",
			"NavigationSystem"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore"
		});
	}
}
