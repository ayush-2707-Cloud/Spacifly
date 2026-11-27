// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SpaciflyPlanetData.generated.h"

/**
 * Data asset defining planetary gravity, atmospheric density, and environmental hazards.
 * Central data asset for Spacifly data-driven worlds.
 */
UCLASS(BlueprintType)
class SPACIFLY_API USpaciflyPlanetData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	USpaciflyPlanetData();

	/** Human-readable planet name for UI and logs */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet Data")
	FText PlanetName;

	/** Gravity scale applied to character movement and physical bodies (default 1.0, clamped 0.1 to 3.0) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet Data|Physics", meta = (ClampMin = "0.1", ClampMax = "3.0", UIMin = "0.1", UIMax = "3.0"))
	float GravityScale = 1.0f;

	/** Atmospheric density (affects flight drag, sound propagation, and re-entry heating) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet Data|Atmosphere", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float AtmosphereDensity = 1.0f;

	/** Movement speed multiplier applied to on-foot exploration */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet Data|Locomotion", meta = (ClampMin = "0.1", UIMin = "0.1"))
	float MovementSpeedMultiplier = 1.0f;

	/** Jump velocity multiplier applied to on-foot exploration */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet Data|Locomotion", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float JumpVelocityMultiplier = 1.0f;

	/** True if the planet appears calm but harbors a latent environmental hazard */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet Data|Hazard")
	bool bHasHiddenHazard = false;

	/** Resource drain rate per second when exposed to the hidden hazard */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet Data|Hazard", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float HazardDrainPerSecond = 0.0f;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("PlanetData"), GetFName());
	}
};
