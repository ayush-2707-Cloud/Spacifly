// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SpaciflyFlightHUD.generated.h"

class ASpaceShip;

/**
 * On-screen telemetry HUD for the Chaos Flight Prototype.
 * Renders real-time flight telemetry (speed in m/s, angular rates, thruster commands, assist states, FPS).
 */
UCLASS()
class SPACIFLY_API ASpaciflyFlightHUD : public AHUD
{
	GENERATED_BODY()

public:
	ASpaciflyFlightHUD();

	virtual void DrawHUD() override;

	/** Primary text scale for HUD telemetry */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FlightHUD")
	float TextScale = 1.3f;

protected:
	void DrawTelemetryRow(float& CurrentY, const FString& Label, const FString& Value, const FLinearColor& ValueColor);
};
