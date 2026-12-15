// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class PokemonSolarus : ModuleRules
{
	public PokemonSolarus(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"DeveloperSettings",
			"Engine",
			"InputCore",
			"UMG"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"EnhancedInput",
			"Json",
			"Paper2D",
			"Slate",
			"SlateCore"
		});
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "RenderCore", "ImageCore", "UMGEditor", "UnrealEd" });
		}
	}
}
