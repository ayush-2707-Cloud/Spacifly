// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SpaciflyFlightGameMode.generated.h"

/**
 * Dedicated GameMode for Prototype A: Chaos Flight Test.
 * Defaults pawn to ASpaceShip and HUD to ASpaciflyFlightHUD.
 */
UCLASS()
class SPACIFLY_API ASpaciflyFlightGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASpaciflyFlightGameMode();
};
