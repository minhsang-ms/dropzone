// Copyright Epic Games, Inc. All Rights Reserved.
// Copyright @ MGGames 2023

using UnrealBuildTool;
using System.Collections.Generic;

public class BoomerShooterEditorTarget : TargetRules
{
	public BoomerShooterEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("BoomerShooter");
	}
}



