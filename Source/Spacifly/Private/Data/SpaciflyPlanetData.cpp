// Copyright Epic Games, Inc. All Rights Reserved.

#include "Data/SpaciflyPlanetData.h"

USpaciflyPlanetData::USpaciflyPlanetData()
	: PlanetName(NSLOCTEXT("Spacifly", "DefaultPlanetName", "Earth"))
	, GravityScale(1.0f)
	, AtmosphereDensity(1.0f)
	, GroundFriction(8.0f)
	, OxygenDrainPerSecond(0.5f)
	, bHasHiddenHazard(false)
{
}
