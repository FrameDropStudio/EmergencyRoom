using UnrealBuildTool;

public class LODEditor : ModuleRules
{
	public LODEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core",
			"CoreUObject",
			"Engine"
		});

		PrivateDependencyModuleNames.AddRange(new[]
		{
			"UMG",
			"UMGEditor",
			"Slate",
			"SlateCore",
			"Json",
			"JsonUtilities",
			"UnrealEd"
		});
	}
}

