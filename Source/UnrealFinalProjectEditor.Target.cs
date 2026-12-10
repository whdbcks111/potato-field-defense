using UnrealBuildTool;

public class UnrealFinalProjectEditorTarget : TargetRules
{
	public UnrealFinalProjectEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("UnrealFinalProject");
	}
}
