// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class MageVsZombies : ModuleRules
{
	public MageVsZombies(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"Niagara"
		});

		PrivateDependencyModuleNames.Add("SlateCore");

		PublicIncludePaths.AddRange(new string[] {
			"MageVsZombies",
			"MageVsZombies/Variant_Platforming",
			"MageVsZombies/Variant_Platforming/Animation",
			"MageVsZombies/Variant_Combat",
			"MageVsZombies/Variant_Combat/AI",
			"MageVsZombies/Variant_Combat/Animation",
			"MageVsZombies/Variant_Combat/Gameplay",
			"MageVsZombies/Variant_Combat/Interfaces",
			"MageVsZombies/Variant_Combat/UI",
			"MageVsZombies/Variant_SideScrolling",
			"MageVsZombies/Variant_SideScrolling/AI",
			"MageVsZombies/Variant_SideScrolling/Gameplay",
			"MageVsZombies/Variant_SideScrolling/Interfaces",
			"MageVsZombies/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
