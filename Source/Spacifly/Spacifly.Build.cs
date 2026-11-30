// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Spacifly : ModuleRules
{
	public Spacifly(ReadOnlyTargetRules Target) : base(Target)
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
			"SlateCore",
			"Niagara"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"Spacifly",
			"Spacifly/Public",
			"Spacifly/Public/Ship",
			"Spacifly/Public/World",
			"Spacifly/Variant_Platforming",
			"Spacifly/Variant_Platforming/Animation",
			"Spacifly/Variant_Combat",
			"Spacifly/Variant_Combat/AI",
			"Spacifly/Variant_Combat/Animation",
			"Spacifly/Variant_Combat/Gameplay",
			"Spacifly/Variant_Combat/Interfaces",
			"Spacifly/Variant_Combat/UI",
			"Spacifly/Variant_SideScrolling",
			"Spacifly/Variant_SideScrolling/AI",
			"Spacifly/Variant_SideScrolling/Gameplay",
			"Spacifly/Variant_SideScrolling/Interfaces",
			"Spacifly/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
