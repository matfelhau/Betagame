using System.IO;
using UnrealBuildTool;

public class Betagame : ModuleRules
{
	public Betagame(ReadOnlyTargetRules Target) : base(Target)
	{
		bUseUnity = false;
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "RenderCore", "RHI", "ProceduralMeshComponent" });

		// Skrifter, bilder og lyder leses som vanlige filer og må følge med i ferdig spill.
		RuntimeDependencies.Add("$(ProjectDir)/Content/Maskin/...", StagedFileType.NonUFS);
	}
}
