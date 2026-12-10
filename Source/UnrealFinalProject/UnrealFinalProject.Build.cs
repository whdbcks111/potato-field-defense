using UnrealBuildTool;

public class UnrealFinalProject : ModuleRules
{
	public UnrealFinalProject(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "UMG" });
		PrivateDependencyModuleNames.AddRange(new[] { "EnhancedInput", "InputCore", "SlateCore" });
	}
}
