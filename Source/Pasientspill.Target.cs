using UnrealBuildTool;

public class PasientspillTarget : TargetRules
{
	public PasientspillTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Pasientspill");
	}
}
