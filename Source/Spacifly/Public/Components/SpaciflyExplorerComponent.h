// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/SpaciflyPlanetData.h"
#include "SpaciflyExplorerComponent.generated.h"

class ACharacter;
class UCharacterMovementComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlanetChanged, USpaciflyPlanetData*, NewPlanet);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnSuitTelemetryUpdated, float, CurrentOxygen, float, MaxOxygen, USpaciflyPlanetData*, ActivePlanet);

/**
 * Modular component managing planetary physics adaptation, EVA life support,
 * and suit telemetry for on-foot exploration.
 * Designed with zero Tick() overhead using event-driven updates and timers.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class SPACIFLY_API USpaciflyExplorerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USpaciflyExplorerComponent();

	/** Applies planetary physics parameters (gravity, speed, jump, friction) to the owner character */
	UFUNCTION(BlueprintCallable, Category = "Spacifly|Planet")
	void ApplyPlanetPhysics(USpaciflyPlanetData* NewPlanetData);

	/** Restores default baseline movement parameters */
	UFUNCTION(BlueprintCallable, Category = "Spacifly|Planet")
	void ResetToBaselinePhysics();

	/** Replenishes suit oxygen reserves (e.g. inside ship airlock) */
	UFUNCTION(BlueprintCallable, Category = "Spacifly|LifeSupport")
	void RefillOxygen(float Amount);

	/** Currently active planet data affecting the character */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Spacifly|Planet")
	TObjectPtr<USpaciflyPlanetData> CurrentPlanetData;

	/** Broadcast whenever the player enters a new planetary gravity zone */
	UPROPERTY(BlueprintAssignable, Category = "Spacifly|Planet")
	FOnPlanetChanged OnPlanetChanged;

	/** Broadcast whenever suit telemetry (oxygen level) updates */
	UPROPERTY(BlueprintAssignable, Category = "Spacifly|Telemetry")
	FOnSuitTelemetryUpdated OnSuitTelemetryUpdated;

	/** Maximum oxygen capacity of the exploration suit */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spacifly|LifeSupport", meta = (ClampMin = "10.0", UIMin = "10.0"))
	float MaxOxygen = 100.0f;

	/** Current remaining suit oxygen */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Spacifly|LifeSupport")
	float CurrentOxygen = 100.0f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 1.0-second timer callback handling oxygen consumption without Tick() */
	void UpdateSuitTelemetry();

private:
	/** Cached baseline character movement parameters */
	float BaseMaxWalkSpeed = 500.0f;
	float BaseJumpZVelocity = 500.0f;
	float BaseGroundFriction = 8.0f;
	float BaseBrakingDecelerationWalking = 2000.0f;
	float BaseAirControl = 0.35f;
	float BaseGravityScale = 1.0f;
	bool bHasCachedBaselines = false;

	/** Handle for the 1.0-second telemetry timer */
	FTimerHandle TelemetryTimerHandle;

	/** Helper to obtain owner character and movement component safely */
	UCharacterMovementComponent* GetOwnerMovementComponent() const;
};
