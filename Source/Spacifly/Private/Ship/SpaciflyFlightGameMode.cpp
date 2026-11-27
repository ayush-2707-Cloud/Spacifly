// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ship/SpaciflyFlightGameMode.h"
#include "Ship/SpaceShip.h"
#include "Ship/SpaciflyFlightHUD.h"

ASpaciflyFlightGameMode::ASpaciflyFlightGameMode()
{
	DefaultPawnClass = ASpaceShip::StaticClass();
	HUDClass = ASpaciflyFlightHUD::StaticClass();
}
