// Copyright Meteor Games. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class HeimgarHeraldTarget : TargetRules
{
	public HeimgarHeraldTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;

		// Add Main Project Module
		ExtraModuleNames.Add("HeimgarHerald");

		// Add other Project Modules
		ExtraModuleNames.AddRange(new string[]
		{
			"HH_Core",
			"HH_Utils",
			"HH_World"
		});
	}

}
