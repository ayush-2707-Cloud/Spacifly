// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ShipTuningData.generated.h"

/**
 * Centralized Data Asset holding all flight tuning parameters for Spacifly ships.
 * Allows designers to tune all 6-DOF thrusters and assist controllers in one single asset.
 */
UCLASS(BlueprintType)
class SPACIFLY_API UShipTuningData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// Linear Thrusters (Newtons)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Linear Thrust (Newtons)")
	float MaxForwardThrustN = 15000.0f; // 3 m/s^2 on 5,000 kg

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Linear Thrust (Newtons)")
	float MaxReverseThrustN = 10000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Linear Thrust (Newtons)")
	float MaxLateralThrustN = 7500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Linear Thrust (Newtons)")
	float MaxVerticalThrustN = 7500.0f;

	// Rotational Thrusters (Newton-meters)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Angular Torque (N*m)")
	float MaxPitchTorqueNm = 25000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Angular Torque (N*m)")
	float MaxYawTorqueNm = 25000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Angular Torque (N*m)")
	float MaxRollTorqueNm = 15000.0f;

	// RCS Mode
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RCS", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float RCSStrengthScale = 0.25f;

	// Flight Assist Controller
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight Assist", meta = (ClampMin = "0.05", ClampMax = "5.0"))
	float AngularSettleTime = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight Assist", meta = (ClampMin = "0.1", ClampMax = "10.0"))
	float LinearSettleTime = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight Assist")
	FVector MaxAngularVelocityDeg = FVector(120.0f, 90.0f, 90.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight Assist", meta = (ClampMin = "1.0"))
	float CruiseSpeedMps = 30.0f;
};
