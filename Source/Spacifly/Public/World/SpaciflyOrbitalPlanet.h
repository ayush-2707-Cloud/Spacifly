// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SpaciflyOrbitalPlanet.generated.h"

class UStaticMeshComponent;
class ADirectionalLight;

/**
 * Hero orbital planet actor with dual-shell rendering:
 * 1. Inner planetary surface shell (continents, ocean specular, rotating cloud layer).
 * 2. Outer atmospheric rim shell (Fresnel limb glow illuminated on the sunlit hemisphere).
 */
UCLASS()
class SPACIFLY_API ASpaciflyOrbitalPlanet : public AActor
{
	GENERATED_BODY()

public:
	ASpaciflyOrbitalPlanet();

	/** Inner surface mesh representing the planetary terrain and oceans */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Planet|Components")
	TObjectPtr<UStaticMeshComponent> SurfaceMesh;

	/** Outer atmosphere shell for Fresnel limb glow */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Planet|Components")
	TObjectPtr<UStaticMeshComponent> AtmosphereMesh;

	/** Optional directional light acting as the primary star/sun */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Lighting")
	TObjectPtr<ADirectionalLight> SunLightSource;

	/** Planet radius scale */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Appearance", meta = (ClampMin = "10.0"))
	float PlanetScale = 2000.0f;

	/** Atmosphere thickness factor relative to surface */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Appearance", meta = (ClampMin = "1.005", ClampMax = "1.1"))
	float AtmosphereScaleMultiplier = 1.018f;

	/** Base planetary surface tint */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Appearance")
	FLinearColor PlanetColor = FLinearColor(0.12f, 0.35f, 0.65f, 1.0f); // Aurelia deep ocean blue

	/** Atmosphere limb glow color */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Appearance")
	FLinearColor AtmosphereColor = FLinearColor(0.2f, 0.7f, 1.0f, 1.0f); // Pale cyan glow

	/** Atmosphere Fresnel limb exponent (higher = thinner, crisper limb) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Appearance", meta = (ClampMin = "1.0", ClampMax = "10.0"))
	float AtmosphereFresnelPower = 4.5f;

	/** Axial rotation rate in degrees per second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Motion")
	float RotationSpeedDegPerSec = 0.05f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SurfaceDynamicMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> AtmosphereDynamicMaterial;

	void UpdateSunTerminator();
};
