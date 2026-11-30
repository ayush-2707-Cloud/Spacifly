// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SpaciflyFlightGameMode.generated.h"

/**
 * Dedicated GameMode for Prototype A: Chaos Flight Test.
 * Defaults pawn to ASpaceShip, HUD to ASpaciflyFlightHUD, and auto-spawns ATestCourseGenerator.
 */
UCLASS()
class SPACIFLY_API ASpaciflyFlightGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASpaciflyFlightGameMode();

	virtual void BeginPlay() override;
	virtual AActor* FindPlayerStart_Implementation(AController* Player, const FString& IncomingName = TEXT("")) override;

	/** Console command callback for Spacifly.RunForceTest */
	static void ExecuteForceTest(const TArray<FString>& Args);
};
