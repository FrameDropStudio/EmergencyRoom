// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class LOD : ModuleRules
{
	public LOD(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
                PublicDependencyModuleNames.AddRange(new string[] {
                        "Core",
                        "CoreUObject",
                        "Engine",
                        "InputCore",
                        "EnhancedInput",
                        "OnlineSubsystem",
                        "OnlineSubsystemUtils",
                        "ProximityVoiceRuntime",
                        "PreLoadScreen",
                        "LiveLinkAnimationCore"
                });

                PrivateDependencyModuleNames.AddRange(new string[] { "EnhancedInput",
                        "AnimGraphRuntime",
                        "CableComponent",
                        "GameplayAbilities",
                        "GameplayTasks",
                        "GameplayTags",
                        "UMG",
                        "AIModule",
                        "Niagara",
                        "GameplayMessageRuntime",
                        "EngineSettings",
                        "RenderCore",
                        "Networking",
                        "Sockets",
                        "NavigationSystem",
                        "CommonUI",
                        "DeveloperSettings",
                        "CommonInput",
                        "PropertyPath",
                        "OnlineSubsystemSteam",
                        "AdvancedSteamSessions",
                        "AdvancedSessions", 
                        "PreLoadScreen",
                });
				
				if (Target.Platform == UnrealTargetPlatform.Win64)
				{
					PrivateDependencyModuleNames.AddRange(new string[]
					{
						"DLSSBlueprint",
						"StreamlineBlueprint",
						"StreamlineDLSSGBlueprint",
						"StreamlineReflexBlueprint",
					});
				}
                

		// Uncomment if you are using Slate UI
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		//PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
