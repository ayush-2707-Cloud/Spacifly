// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SpaciflyPlanetData.generated.h"

/**
 * Data asset defining planetary gravity, atmospheric density, surface friction, and life-support drain.
 * Central data asset for Spacifly data-driven worlds.
 */
UCLASS(BlueprintType)
class SPACIFLY_API USpaciflyPlanetData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	USpaciflyPlanetData();

	/** Human-readable planet or celestial body name for HUD display and telemetry logs */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet Data")
	FText PlanetName;

	/** Surface gravity scale relative to 1.0 Earth gravity (g) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet Data|Physics", meta = (ClampMin = "0.1", ClampMax = "3.0", UIMin = "0.1", UIMax = "3.0"))
	float GravityScale = 1.0f;

	/** Atmospheric density (affects aerodynamic drag and sound damping) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet Data|Atmosphere", meta = (ClampMin = "0.0", ClampMax = "5.0", UIMin = "0.0", UIMax = "5.0"))
	float AtmosphereDensity = 1.0f;

	/** Surface ground friction (low in low-G dust/ice, high in heavy rocky soil) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet Data|Physics", meta = (ClampMin = "0.5", ClampMax = "15.0", UIMin = "0.5", UIMax = "15.0"))
	float GroundFriction = 8.0f;

	/** Suit oxygen consumption rate per second while exposed to this planet's surface environment */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet Data|LifeSupport", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float OxygenDrainPerSecond = 0.5f;

	/** True if the planet appears calm but harbors a latent environmental hazard */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet Data|Hazard")
	bool bHasHiddenHazard = false;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("PlanetData"), GetFName());
	}
};
