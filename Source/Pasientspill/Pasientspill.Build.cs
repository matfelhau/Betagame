using UnrealBuildTool;

public class Pasientspill : ModuleRules
{
	public Pasientspill(ReadOnlyTargetRules Target) : base(Target)
	{
		bUseUnity = false;
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "ApplicationCore" });

		// Pasientene og skriftene leses som vanlige filer og må følge med i ferdig spill.
		RuntimeDependencies.Add("$(ProjectDir)/Content/Kasus/...", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Content/Skrift/...", StagedFileType.NonUFS);
	}
}
