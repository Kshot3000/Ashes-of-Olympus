using UnrealBuildTool;

public class AshesTests : ModuleRules
{
	public AshesTests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "AshesOfOlympus" });
	}
}
