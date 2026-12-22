using UnrealBuildTool;

public class Kasinospill : ModuleRules
{
	public Kasinospill(ReadOnlyTargetRules Target) : base(Target)
	{
		bUseUnity = false;
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "ApplicationCore", "MeshDescription", "StaticMeshDescription" });

		// Skriftene leses som vanlige filer og må følge med i ferdig spill
		RuntimeDependencies.Add("$(ProjectDir)/Content/Skrift/...", StagedFileType.NonUFS);
	}
}
