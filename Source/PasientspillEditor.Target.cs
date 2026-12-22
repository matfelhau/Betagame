using UnrealBuildTool;

public class PasientspillEditorTarget : TargetRules
{
	public PasientspillEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Pasientspill");
	}
}
