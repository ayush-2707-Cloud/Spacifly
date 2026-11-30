// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ship/ShipPropulsionComponent.h"
#include "Components/StaticMeshComponent.h"

UShipPropulsionComponent::UShipPropulsionComponent()
{
	// Ticks in TG_PrePhysics so forces/torques are submitted before Chaos integrates the substeps
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UShipPropulsionComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!TargetMesh)
	{
		TargetMesh = Cast<UStaticMeshComponent>(GetOwner()->GetRootComponent());
	}
}

void UShipPropulsionComponent::SetLinearCommand(const FVector& InLinearCommand)
{
	LinearCommand.X = FMath::Clamp(InLinearCommand.X, -1.0f, 1.0f);
	LinearCommand.Y = FMath::Clamp(InLinearCommand.Y, -1.0f, 1.0f);
	LinearCommand.Z = FMath::Clamp(InLinearCommand.Z, -1.0f, 1.0f);
}

void UShipPropulsionComponent::SetAngularCommand(const FVector& InAngularCommand)
{
	AngularCommand.X = FMath::Clamp(InAngularCommand.X, -1.0f, 1.0f);
	AngularCommand.Y = FMath::Clamp(InAngularCommand.Y, -1.0f, 1.0f);
	AngularCommand.Z = FMath::Clamp(InAngularCommand.Z, -1.0f, 1.0f);
}

void UShipPropulsionComponent::ToggleRCSMode()
{
	bRCSModeActive = !bRCSModeActive;
}

void UShipPropulsionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!TargetMesh)
	{
		TargetMesh = Cast<UStaticMeshComponent>(GetOwner()->GetRootComponent());
	}

	if (!TargetMesh)
	{
		return;
	}

	const float PowerScale = bRCSModeActive ? RCSStrengthScale : 1.0f;

	// 1. Angular Acceleration & Deceleration (Authentic Spacecraft Rotational Weight)
	// Pitch, Yaw, Roll have distinct realistic rates: Roll 36 deg/s, Pitch & Yaw 28 deg/s
	const FVector TargetAngularRate(
		AngularCommand.X * MaxTurnRatesDegS.X * PowerScale, // Roll
		AngularCommand.Y * MaxTurnRatesDegS.Y * PowerScale, // Pitch
		AngularCommand.Z * MaxTurnRatesDegS.Z * PowerScale  // Yaw
	);

	if (!AngularCommand.IsNearlyZero(0.02f))
	{
		// Accelerate smoothly into turn at 16 deg/s^2 (takes ~1.75s to reach turn speed, not instant)
		CurrentAngularVelocityDegS = FMath::VInterpConstantTo(
			CurrentAngularVelocityDegS,
			TargetAngularRate,
			DeltaTime,
			AngularAccelerationDegS2 * PowerScale
		);
	}
	else if (bAngularAssistActive)
	{
		// Gyro stabilization counter-fires to damp rotation over ~2.3s
		CurrentAngularVelocityDegS = FMath::VInterpConstantTo(
			CurrentAngularVelocityDegS,
			FVector::ZeroVector,
			DeltaTime,
			AngularDecelerationDegS2 * PowerScale
		);
	}
	// If bAngularAssistActive is false, CurrentAngularVelocityDegS remains unchanged (pure Newtonian rotation drift)

	const FRotator DeltaRot(
		CurrentAngularVelocityDegS.Y * DeltaTime,
		CurrentAngularVelocityDegS.Z * DeltaTime,
		CurrentAngularVelocityDegS.X * DeltaTime
	);

	if (!DeltaRot.IsNearlyZero())
	{
		TargetMesh->AddLocalRotation(DeltaRot);
		if (TargetMesh->IsSimulatingPhysics())
		{
			TargetMesh->SetPhysicsAngularVelocityInDegrees(CurrentAngularVelocityDegS);
		}
	}
	else if (TargetMesh->IsSimulatingPhysics())
	{
		TargetMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	}

	// 2. Linear Acceleration & Deceleration (Authentic Heavy Spacecraft Spool-Up & Coasting)
	const float MaxCruiseSpeedCmS = (MaxCruiseSpeedMps * 100.0f) * PowerScale;
	const FVector TargetLocalVelCmS = LinearCommand * MaxCruiseSpeedCmS;

	float LinearRateCmS2 = LinearAccelerationMps2 * 100.0f; // Default forward/strafe spool-up (5 m/s^2)

	if (bActiveBraking)
	{
		// Active retro-brake (holding X or pulling S while moving): 8 m/s^2 (~6s to stop from 50 m/s)
		LinearRateCmS2 = LinearBrakeDecelerationMps2 * 100.0f;
	}
	else if (LinearCommand.IsNearlyZero(0.02f))
	{
		// Idle throttle / hands off keys:
		// - Linear Assist ON: auto-brake at 8 m/s^2
		// - Linear Assist OFF (space default): slow, graceful coasting at 2 m/s^2 (~25s to coast down)
		LinearRateCmS2 = (bLinearAssistActive ? LinearBrakeDecelerationMps2 : LinearDecelerationMps2) * 100.0f;
	}

	CurrentLinearVelocityCmS = FMath::VInterpConstantTo(
		CurrentLinearVelocityCmS,
		bActiveBraking ? FVector::ZeroVector : TargetLocalVelCmS,
		DeltaTime,
		LinearRateCmS2 * PowerScale
	);

	const FTransform& BodyTransform = TargetMesh->GetComponentTransform();
	const FVector WorldDelta = BodyTransform.TransformVectorNoScale(CurrentLinearVelocityCmS * DeltaTime);

	if (!WorldDelta.IsNearlyZero())
	{
		TargetMesh->AddWorldOffset(WorldDelta, true);
		if (TargetMesh->IsSimulatingPhysics())
		{
			TargetMesh->SetPhysicsLinearVelocity(BodyTransform.TransformVectorNoScale(CurrentLinearVelocityCmS));
		}
	}
	else if (TargetMesh->IsSimulatingPhysics())
	{
		TargetMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
	}

	// 3. Telemetry Cache
	CurrentAppliedForceN = (CurrentLinearVelocityCmS / 100.0f) * 300.0f;
	CurrentAppliedTorqueNm = CurrentAngularVelocityDegS * 50.0f;
}
