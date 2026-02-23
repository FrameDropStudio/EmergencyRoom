// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class LODEditorTarget : TargetRules
{
	public LODEditorTarget( TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
	  	DefaultBuildSettings = BuildSettingsVersion.V6;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
		ExtraModuleNames.Add("LOD");
		ExtraModuleNames.Add("LODEditor");
	}
}
