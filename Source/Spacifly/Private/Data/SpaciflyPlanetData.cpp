// Copyright Epic Games, Inc. All Rights Reserved.

#include "Data/SpaciflyPlanetData.h"

USpaciflyPlanetData::USpaciflyPlanetData()
	: PlanetName(NSLOCTEXT("Spacifly", "DefaultPlanetName", "Unknown World"))
	, GravityScale(1.0f)
	, AtmosphereDensity(1.0f)
	, MovementSpeedMultiplier(1.0f)
	, JumpVelocityMultiplier(1.0f)
	, bHasHiddenHazard(false)
	, HazardDrainPerSecond(0.0f)
{
}
