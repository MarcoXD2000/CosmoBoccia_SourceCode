// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class CosmoBoccia : ModuleRules
{
	public CosmoBoccia(ReadOnlyTargetRules Target) : base(Target)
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
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"CosmoBoccia",
			"CosmoBoccia/Variant_Platforming",
			"CosmoBoccia/Variant_Platforming/Animation",
			"CosmoBoccia/Variant_Combat",
			"CosmoBoccia/Variant_Combat/AI",
			"CosmoBoccia/Variant_Combat/Animation",
			"CosmoBoccia/Variant_Combat/Gameplay",
			"CosmoBoccia/Variant_Combat/Interfaces",
			"CosmoBoccia/Variant_Combat/UI",
			"CosmoBoccia/Variant_SideScrolling",
			"CosmoBoccia/Variant_SideScrolling/AI",
			"CosmoBoccia/Variant_SideScrolling/Gameplay",
			"CosmoBoccia/Variant_SideScrolling/Interfaces",
			"CosmoBoccia/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
