// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ShipPropulsionComponent.generated.h"

class UStaticMeshComponent;

namespace SpaciflyPhysicsUnits
{
	// 1 N = 1 kg*m/s^2 = 100 kg*cm/s^2 (Unreal force unit)
	constexpr float NewtonsToUE = 100.0f;

	// 1 N*m = 1 kg*m^2/s^2 = 10,000 kg*cm^2/s^2 (Unreal torque unit)
	constexpr float NewtonMetersToUE = 10000.0f;
}

/**
 * Executes raw 6-DOF thruster forces and torques directly onto the ship's simulated physics root.
 * Applies local-space commands, transforms them to world-space, and feeds Chaos physics in TG_PrePhysics.
 */
UCLASS(ClassGroup=(Spacifly), meta=(BlueprintSpawnableComponent))
class SPACIFLY_API UShipPropulsionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UShipPropulsionComponent();

	/** Target mesh component to apply physics forces and torques to */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Propulsion")
	TObjectPtr<UStaticMeshComponent> TargetMesh;

	/** Forward main thruster rating in Newtons (3 m/s^2 on 5,000 kg = 15,000 N) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Propulsion|Linear (Newtons)", meta = (ClampMin = "0.0"))
	float MaxForwardThrustN = 15000.0f;

	/** Reverse retro thruster rating in Newtons (~2 m/s^2 = 10,000 N) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Propulsion|Linear (Newtons)", meta = (ClampMin = "0.0"))
	float MaxReverseThrustN = 10000.0f;

	/** Lateral strafe thruster rating in Newtons (~1.5 m/s^2 = 7,500 N) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Propulsion|Linear (Newtons)", meta = (ClampMin = "0.0"))
	float MaxLateralThrustN = 7500.0f;

	/** Vertical thruster rating in Newtons (~1.5 m/s^2 = 7,500 N) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Propulsion|Linear (Newtons)", meta = (ClampMin = "0.0"))
	float MaxVerticalThrustN = 7500.0f;

	/** Pitch rotational torque rating in Newton-meters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Propulsion|Angular (N*m)", meta = (ClampMin = "0.0"))
	float MaxPitchTorqueNm = 25000.0f;

	/** Yaw rotational torque rating in Newton-meters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Propulsion|Angular (N*m)", meta = (ClampMin = "0.0"))
	float MaxYawTorqueNm = 25000.0f;

	/** Roll rotational torque rating in Newton-meters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Propulsion|Angular (N*m)", meta = (ClampMin = "0.0"))
	float MaxRollTorqueNm = 15000.0f;

	/** When RCS precision mode is active, scales all thrust and torque by this factor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Propulsion|RCS", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float RCSStrengthScale = 0.25f;

	/** Toggle RCS precision mode */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Propulsion|RCS")
	bool bRCSModeActive = false;

	/** Set current normalized linear thruster command [-1, 1] (X=Forward/Back, Y=Right/Left, Z=Up/Down) */
	UFUNCTION(BlueprintCallable, Category = "Propulsion")
	void SetLinearCommand(const FVector& InLinearCommand);

	/** Set current normalized angular thruster command [-1, 1] (X=Roll, Y=Pitch, Z=Yaw) */
	UFUNCTION(BlueprintCallable, Category = "Propulsion")
	void SetAngularCommand(const FVector& InAngularCommand);

	/** Toggle RCS precision mode */
	UFUNCTION(BlueprintCallable, Category = "Propulsion")
	void ToggleRCSMode();

	/** Gets current local-space linear force being applied this frame (in Newtons) */
	UFUNCTION(BlueprintPure, Category = "Propulsion")
	FVector GetCurrentAppliedForceN() const { return CurrentAppliedForceN; }

	/** Gets current local-space angular torque being applied this frame (in N*m) */
	UFUNCTION(BlueprintPure, Category = "Propulsion")
	FVector GetCurrentAppliedTorqueNm() const { return CurrentAppliedTorqueNm; }

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Cached normalized inputs */
	FVector LinearCommand = FVector::ZeroVector;
	FVector AngularCommand = FVector::ZeroVector;

	/** Telemetry cache */
	FVector CurrentAppliedForceN = FVector::ZeroVector;
	FVector CurrentAppliedTorqueNm = FVector::ZeroVector;
};
