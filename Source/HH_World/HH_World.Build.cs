using UnrealBuildTool;

public class HH_World : ModuleRules
{
	public HH_World(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		ShortName = "Heimgar Herald";

		PublicDefinitions.Add("HH_API=HEIMGARHERALD_API");

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"HH_Core",
			"Core",
			"CoreUObject",
			"Engine",
			"ModularGameplay",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
		});

		if (Target.Type == TargetType.Editor)
		{
			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"UnrealEd",
			});
		}
	}
}
