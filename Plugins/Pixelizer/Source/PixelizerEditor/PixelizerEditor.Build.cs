using UnrealBuildTool;

public class PixelizerEditor : ModuleRules
{
	public PixelizerEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"PixelizerRuntime"
		});

		PrivateDependencyModuleNames.AddRange(new[]
		{
			"AppFramework",
			"AssetRegistry",
			"AssetTools",
			"EditorFramework",
			"InputCore",
			"LevelEditor",
			"MaterialEditor",
			"Projects",
			"PropertyEditor",
			"RenderCore",
			"Slate",
			"SlateCore",
			"ToolMenus",
			"UnrealEd"
		});
	}
}

