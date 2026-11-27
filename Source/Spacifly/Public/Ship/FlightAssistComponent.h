// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FlightAssistComponent.generated.h"

class UStaticMeshComponent;
class UShipPropulsionComponent;

/**
 * Fly-by-wire controller layer. Sits strictly between player inputs and UShipPropulsionComponent.
 * Assist OFF: Pass-through raw inputs (pure Newtonian inertia drift).
 * Assist ON: Treats rotational inputs as target angular rates; applies first-order rate damping with overshoot clamping.
 * Linear Assist & Retro-Braking: Actively fires thrusters opposite current local velocity to arrest linear drift.
 */
UCLASS(ClassGroup=(Spacifly), meta=(BlueprintSpawnableComponent))
class SPACIFLY_API UFlightAssistComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFlightAssistComponent();

	/** Target mesh simulating Chaos physics */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FlightAssist")
	TObjectPtr<UStaticMeshComponent> TargetMesh;

	/** Propulsion component receiving the resolved thruster commands */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FlightAssist")
	TObjectPtr<UShipPropulsionComponent> PropulsionComponent;

	/** Whether rotational flight assist (rate stabilization and damping) is active */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FlightAssist|Modes")
	bool bAngularAssistActive = true;

	/** Whether linear flight assist (auto-braking linear drift when no translation input is given) is active */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FlightAssist|Modes")
	bool bLinearAssistActive = false;

	/** Whether active retro-braking is being commanded */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FlightAssist|Modes")
	bool bBrakeActive = false;

	/** Desired settle time (in seconds) to damp angular rotation to target rate. Kp ~ I / SettleTime */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FlightAssist|Tuning", meta = (ClampMin = "0.05", ClampMax = "5.0"))
	float AngularSettleTime = 0.4f;

	/** Maximum commanded turn rate per axis (Roll, Pitch, Yaw) in degrees per second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FlightAssist|Tuning")
	FVector MaxAngularVelocityDeg = FVector(120.0f, 90.0f, 90.0f);

	/** Desired settle time (in seconds) for linear retro-braking to arrest ship velocity to zero */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FlightAssist|Tuning", meta = (ClampMin = "0.1", ClampMax = "10.0"))
	float LinearSettleTime = 1.5f;

	/** Desired cruise speed (in m/s) when Linear Assist is active and linear input is applied */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FlightAssist|Tuning", meta = (ClampMin = "1.0"))
	float CruiseSpeedMps = 30.0f;

	/** Input from player: translation (-1 to 1 per axis: X=Fwd, Y=Right, Z=Up) */
	UFUNCTION(BlueprintCallable, Category = "FlightAssist|Input")
	void SetRawLinearInput(const FVector& InLinearInput);

	/** Input from player: rotation (-1 to 1 per axis: X=Roll, Y=Pitch, Z=Yaw) */
	UFUNCTION(BlueprintCallable, Category = "FlightAssist|Input")
	void SetRawAngularInput(const FVector& InAngularInput);

	/** Set active braking state */
	UFUNCTION(BlueprintCallable, Category = "FlightAssist|Input")
	void SetBrake(bool bInBraking);

	/** Toggle rotational flight assist mode */
	UFUNCTION(BlueprintCallable, Category = "FlightAssist|Modes")
	void ToggleAngularAssist();

	/** Toggle linear flight assist mode */
	UFUNCTION(BlueprintCallable, Category = "FlightAssist|Modes")
	void ToggleLinearAssist();

	/** Telemetry: current local-space linear velocity in m/s */
	UFUNCTION(BlueprintPure, Category = "FlightAssist|Telemetry")
	FVector GetLocalLinearVelocityMps() const;

	/** Telemetry: current local-space angular velocity in deg/s */
	UFUNCTION(BlueprintPure, Category = "FlightAssist|Telemetry")
	FVector GetLocalAngularVelocityDeg() const;

	/** Telemetry: current world-space speed in m/s */
	UFUNCTION(BlueprintPure, Category = "FlightAssist|Telemetry")
	float GetSpeedMps() const;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	FVector RawLinearInput = FVector::ZeroVector;
	FVector RawAngularInput = FVector::ZeroVector;

	/** Computes normalized angular command via first-order controller with overshoot clamping */
	FVector ComputeAngularAssistCommand(float DeltaTime);

	/** Computes normalized linear command for braking or linear rate holding */
	FVector ComputeLinearAssistCommand(float DeltaTime);
};
