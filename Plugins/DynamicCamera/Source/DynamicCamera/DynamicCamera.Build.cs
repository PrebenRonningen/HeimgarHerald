// Copyright Meteor Games. All Rights Reserved.

using UnrealBuildTool;

public class DynamicCamera : ModuleRules
{
	public DynamicCamera(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		//bUseUnity = false;
		//bUsePrecompiled = false;
		//PrivatePCHHeaderFile = "Public/DynamicCameraPCH.h";

		PublicIncludePaths.AddRange(
			new string[]
			{

			}
			);


		PrivateIncludePaths.AddRange(
			new string[]
			{

			}
			);


		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"GameplayTags",
				"ModularGameplay"
			}
			);
			
		
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"ApplicationCore",
				"Core",
				"CoreUObject",
				"DeveloperSettings",
				"Engine",
				"Slate",
				"SlateCore",
				"UMG",
			}
			);
			
			if (Target.bBuildEditor)
			{
				PrivateDependencyModuleNames.Add("UnrealEd");
			}

		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{

			}
			);
	}
}
