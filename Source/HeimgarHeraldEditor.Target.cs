// Copyright Meteor Games. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class HeimgarHeraldEditorTarget : TargetRules
{
	public HeimgarHeraldEditorTarget( TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;

		ExtraModuleNames.Add("HeimgarHerald");
		ExtraModuleNames.AddRange(new string[]
		{
			"HH_Core",
			"HH_Utils",
			"HH_World"
		});
	}
}
