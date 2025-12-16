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
                });

                PrivateDependencyModuleNames.AddRange(new string[] { "EnhancedInput",
                        "AnimGraphRuntime",
                        "GameplayAbilities",
                        "GameplayTasks",
                        "GameplayTags",
                        "UMG",
                        "Slate",
                        "SlateCore",
                        "AIModule",
                        "Niagara",
                        "GameplayMessageRuntime",
                        "EngineSettings",
                        "Networking",
                        "Sockets",
                        "NavigationSystem",
                        "CommonUI"
                });

                if (Target.bBuildDeveloperTools || Target.Configuration != UnrealTargetConfiguration.Shipping)
                {
                        PrivateDependencyModuleNames.AddRange(new string[]
                        {
                                "Gauntlet",
                                "AutomationController",
                                "FunctionalTesting"
                        });
                }

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
