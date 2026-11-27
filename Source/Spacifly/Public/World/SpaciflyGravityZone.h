// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SpaciflyGravityZone.generated.h"

class UBoxComponent;
class USpaciflyPlanetData;

/**
 * Trigger volume actor defining a localized planetary gravity zone in levels.
 * Automatically adapts player character movement physics when overlapped.
 */
UCLASS()
class SPACIFLY_API ASpaciflyGravityZone : public AActor
{
	GENERATED_BODY()

public:
	ASpaciflyGravityZone();

	/** Box component detecting character entry/exit */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> TriggerBox;

	/** Planetary profile applied to characters entering this zone */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Planet")
	TObjectPtr<USpaciflyPlanetData> PlanetData;

protected:
	virtual void BeginPlay() override;

	/** Called when another actor overlaps this zone */
	UFUNCTION()
	void OnTriggerBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);
};
