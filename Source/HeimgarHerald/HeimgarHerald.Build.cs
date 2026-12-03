// Copyright Meteor Games. All Rights Reserved.

using UnrealBuildTool;

public class HeimgarHerald : ModuleRules
{
	public HeimgarHerald(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Project Modules
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"HH_Core",
			"HH_Utils",
			"HH_World",
		});

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"ApplicationCore",
			"CommonInput",
			"Core",
			"CoreUObject",
			"DeveloperSettings",
			"Engine",
			"EnhancedInput",
			"GameplayTags",
			"InputCore",
			"Niagara",
			"NaniteBuilder",
			"NiagaraCore",
			"NiagaraBlueprintNodes",
			"ModularGameplay",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"CommonUI",
			"Chaos",
			"PhysicsCore",
			"RenderCore",
			"Slate",
			"SlateCore",
			"SlateIM",
			"SlateIMBlueprint",
			"SlateIMEngine",
			"SlateIMInGame",
			"UMG",
		});

		if (Target.Type == TargetType.Editor)
		{
			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"UnrealEd",
				"UMGEditor",
				"UMGWidgetPreview",
			});
		}

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
