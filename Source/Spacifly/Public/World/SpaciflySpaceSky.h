// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SpaciflySpaceSky.generated.h"

class UStaticMeshComponent;

/**
 * Deep-space procedural sky sphere.
 * Centers on the active player camera with zero parallax drift and renders an unlit,
 * high-contrast void (#020306) with multi-scale stars and galactic dust.
 */
UCLASS()
class SPACIFLY_API ASpaciflySpaceSky : public AActor
{
	GENERATED_BODY()

public:
	ASpaciflySpaceSky();

	/** Inverted sky sphere mesh */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpaceSky")
	TObjectPtr<UStaticMeshComponent> SkyMesh;

	/** Base deep-void color (#020306) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpaceSky|Appearance")
	FLinearColor VoidBaseColor = FLinearColor(0.008f, 0.012f, 0.024f, 1.0f);

	/** Starfield brightness multiplier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpaceSky|Appearance", meta = (ClampMin = "0.0", ClampMax = "20.0"))
	float StarBrightness = 3.5f;

	/** Scale radius of the sky sphere */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpaceSky|Appearance")
	float SkyRadius = 500000.0f; // 5 km radius

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
};
