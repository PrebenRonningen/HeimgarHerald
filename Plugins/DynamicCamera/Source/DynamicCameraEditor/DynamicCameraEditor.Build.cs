// Copyright Meteor Games. All Rights Reserved.

using UnrealBuildTool;

public class DynamicCameraEditor : ModuleRules
{
	public DynamicCameraEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		//bUseUnity = false;
		//bUsePrecompiled = false;
		//PrivatePCHHeaderFile = "Public/DynamicCameraEditorPCH.h";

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

			}
			);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Blutility",
				"DynamicCamera",
				"Core",
				"CoreUObject",
				"DeveloperSettings",
				"EditorScriptingUtilities",
				"EditorStyle",
				"Engine",
				"Projects",
				"PropertyEditor",
				"Slate",
				"SlateCore",
				"ToolMenus",
				"UMG",
				"UMGEditor",
				"UnrealEd",
			}
			);


		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{

			}
			);
	}
}