using UnrealBuildTool;

public class KasinospillEditorTarget : TargetRules
{
	public KasinospillEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Kasinospill");
	}
}
