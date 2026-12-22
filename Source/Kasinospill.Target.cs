using UnrealBuildTool;

public class KasinospillTarget : TargetRules
{
	public KasinospillTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Kasinospill");
	}
}
