using UnrealBuildTool;

public class ProximityVoiceRuntime : ModuleRules
{
    public ProximityVoiceRuntime(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "OnlineSubsystem",
            "OnlineSubsystemUtils",
            "Voice",
            "AudioCaptureCore",
            "AudioMixer"
        });

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "NetCore",
            "DeveloperSettings",
            "EngineSettings"
        });
    }
}
