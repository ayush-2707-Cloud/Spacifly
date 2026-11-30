// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ship/FlightAssistComponent.h"
#include "Ship/ShipPropulsionComponent.h"
#include "Components/StaticMeshComponent.h"

UFlightAssistComponent::UFlightAssistComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UFlightAssistComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!TargetMesh)
	{
		TargetMesh = Cast<UStaticMeshComponent>(GetOwner()->GetRootComponent());
	}

	if (!PropulsionComponent)
	{
		PropulsionComponent = GetOwner()->FindComponentByClass<UShipPropulsionComponent>();
	}

	if (PropulsionComponent)
	{
		// Ensure assist computes commands before propulsion dispatches them to Chaos
		PropulsionComponent->AddTickPrerequisiteComponent(this);
	}
}

void UFlightAssistComponent::SetRawLinearInput(const FVector& InLinearInput)
{
	RawLinearInput.X = FMath::Clamp(InLinearInput.X, -1.0f, 1.0f);
	RawLinearInput.Y = FMath::Clamp(InLinearInput.Y, -1.0f, 1.0f);
	RawLinearInput.Z = FMath::Clamp(InLinearInput.Z, -1.0f, 1.0f);
}

void UFlightAssistComponent::SetRawAngularInput(const FVector& InAngularInput)
{
	RawAngularInput.X = FMath::Clamp(InAngularInput.X, -1.0f, 1.0f);
	RawAngularInput.Y = FMath::Clamp(InAngularInput.Y, -1.0f, 1.0f);
	RawAngularInput.Z = FMath::Clamp(InAngularInput.Z, -1.0f, 1.0f);
}

void UFlightAssistComponent::SetBrake(bool bInBraking)
{
	bBrakeActive = bInBraking;
}

void UFlightAssistComponent::ToggleAngularAssist()
{
	bAngularAssistActive = !bAngularAssistActive;
}

void UFlightAssistComponent::ToggleLinearAssist()
{
	bLinearAssistActive = !bLinearAssistActive;
}

FVector UFlightAssistComponent::GetLocalLinearVelocityMps() const
{
	if (!TargetMesh)
	{
		return FVector::ZeroVector;
	}

	if (!TargetMesh->IsSimulatingPhysics())
	{
		return RawLinearInput * 40.0f;
	}

	const FVector WorldVel = TargetMesh->GetPhysicsLinearVelocity();
	const FVector LocalVelCmS = TargetMesh->GetComponentTransform().InverseTransformVectorNoScale(WorldVel);
	return LocalVelCmS / 100.0f; // Convert cm/s to m/s
}

FVector UFlightAssistComponent::GetLocalAngularVelocityDeg() const
{
	if (!TargetMesh)
	{
		return FVector::ZeroVector;
	}

	if (!TargetMesh->IsSimulatingPhysics())
	{
		return RawAngularInput * 60.0f;
	}

	const FVector WorldAngularVelRad = TargetMesh->GetPhysicsAngularVelocityInRadians();
	const FVector LocalAngularVelRad = TargetMesh->GetComponentTransform().InverseTransformVectorNoScale(WorldAngularVelRad);
	return FVector(
		FMath::RadiansToDegrees(LocalAngularVelRad.X),
		FMath::RadiansToDegrees(LocalAngularVelRad.Y),
		FMath::RadiansToDegrees(LocalAngularVelRad.Z)
	);
}

float UFlightAssistComponent::GetSpeedMps() const
{
	if (!TargetMesh)
	{
		return 0.0f;
	}

	if (!TargetMesh->IsSimulatingPhysics())
	{
		return (RawLinearInput * 40.0f).Size();
	}

	return TargetMesh->GetPhysicsLinearVelocity().Size() / 100.0f;
}

void UFlightAssistComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!TargetMesh)
	{
		TargetMesh = Cast<UStaticMeshComponent>(GetOwner()->GetRootComponent());
	}

	if (!PropulsionComponent)
	{
		PropulsionComponent = GetOwner()->FindComponentByClass<UShipPropulsionComponent>();
	}

	if (!PropulsionComponent || !TargetMesh)
	{
		return;
	}

	// Synchronize assist modes and braking state
	PropulsionComponent->bAngularAssistActive = bAngularAssistActive;
	PropulsionComponent->bLinearAssistActive = bLinearAssistActive;
	PropulsionComponent->bActiveBraking = bBrakeActive;

	// Forward raw commands so propulsion's momentum-based physics engine executes the flight dynamics
	PropulsionComponent->SetLinearCommand(RawLinearInput);
	PropulsionComponent->SetAngularCommand(RawAngularInput);
}

FVector UFlightAssistComponent::ComputeAngularAssistCommand(float DeltaTime)
{
	if (!bAngularAssistActive)
	{
		// Assist OFF: Pure Newtonian angular inertia
		return RawAngularInput;
	}

	// Target angular rate in local space (rad/s)
	const FVector DesiredOmegaLocal(
		FMath::DegreesToRadians(RawAngularInput.X * MaxAngularVelocityDeg.X),
		FMath::DegreesToRadians(RawAngularInput.Y * MaxAngularVelocityDeg.Y),
		FMath::DegreesToRadians(RawAngularInput.Z * MaxAngularVelocityDeg.Z)
	);

	// Current angular rate in local space (rad/s)
	const FVector WorldAngularVelRad = TargetMesh->GetPhysicsAngularVelocityInRadians();
	const FVector CurrentOmegaLocal = TargetMesh->GetComponentTransform().InverseTransformVectorNoScale(WorldAngularVelRad);

	const FVector DeltaOmega = DesiredOmegaLocal - CurrentOmegaLocal;

	// First-order rate controller: Alpha = DeltaOmega / SettleTime
	const float SafeSettleTime = FMath::Max(0.02f, AngularSettleTime);
	FVector TargetAlpha = DeltaOmega / SafeSettleTime;

	// Clamp angular acceleration to prevent overshooting within this single timestep
	if (DeltaTime > 0.0001f)
	{
		TargetAlpha.X = FMath::Clamp(TargetAlpha.X, -FMath::Abs(DeltaOmega.X) / DeltaTime, FMath::Abs(DeltaOmega.X) / DeltaTime);
		TargetAlpha.Y = FMath::Clamp(TargetAlpha.Y, -FMath::Abs(DeltaOmega.Y) / DeltaTime, FMath::Abs(DeltaOmega.Y) / DeltaTime);
		TargetAlpha.Z = FMath::Clamp(TargetAlpha.Z, -FMath::Abs(DeltaOmega.Z) / DeltaTime, FMath::Abs(DeltaOmega.Z) / DeltaTime);
	}

	// Retrieve inertia tensor (kg*cm^2)
	FVector InertiaTensor = TargetMesh->GetInertiaTensor();
	if (InertiaTensor.X <= 0.0f || InertiaTensor.Y <= 0.0f || InertiaTensor.Z <= 0.0f)
	{
		const float MassKg = FMath::Max(100.0f, TargetMesh->GetMass());
		InertiaTensor = FVector(MassKg * 20000.0f, MassKg * 30000.0f, MassKg * 30000.0f);
	}

	// Torque in UE units (kg*cm^2/s^2)
	const FVector CommandedTorqueUE = InertiaTensor * TargetAlpha;

	// Convert to Newton-meters (1 N*m = 10,000 UE units)
	const FVector CommandedTorqueNm = CommandedTorqueUE / SpaciflyPhysicsUnits::NewtonMetersToUE;

	// Normalize by thruster torque authority and clamp to [-1, 1]
	FVector NormalizedCmd = FVector::ZeroVector;
	NormalizedCmd.X = CommandedTorqueNm.X / FMath::Max(1.0f, PropulsionComponent->MaxRollTorqueNm);
	NormalizedCmd.Y = CommandedTorqueNm.Y / FMath::Max(1.0f, PropulsionComponent->MaxPitchTorqueNm);
	NormalizedCmd.Z = CommandedTorqueNm.Z / FMath::Max(1.0f, PropulsionComponent->MaxYawTorqueNm);

	NormalizedCmd.X = FMath::Clamp(NormalizedCmd.X, -1.0f, 1.0f);
	NormalizedCmd.Y = FMath::Clamp(NormalizedCmd.Y, -1.0f, 1.0f);
	NormalizedCmd.Z = FMath::Clamp(NormalizedCmd.Z, -1.0f, 1.0f);

	return NormalizedCmd;
}

FVector UFlightAssistComponent::ComputeLinearAssistCommand(float DeltaTime)
{
	const bool bShouldCounterThrust = bBrakeActive || (bLinearAssistActive && RawLinearInput.IsNearlyZero(0.01f));
	const bool bShouldHoldVelocity = bLinearAssistActive && !RawLinearInput.IsNearlyZero(0.01f);

	if (!bShouldCounterThrust && !bShouldHoldVelocity)
	{
		// Pure Newtonian linear inertia pass-through
		return RawLinearInput;
	}

	const FVector WorldVel = TargetMesh->GetPhysicsLinearVelocity(); // cm/s
	const FVector CurrentVelLocal = TargetMesh->GetComponentTransform().InverseTransformVectorNoScale(WorldVel);

	// Desired local velocity in cm/s
	FVector DesiredVelLocal = FVector::ZeroVector;
	if (bShouldHoldVelocity)
	{
		DesiredVelLocal = RawLinearInput * (CruiseSpeedMps * 100.0f);
	}

	const FVector DeltaV = DesiredVelLocal - CurrentVelLocal;

	// First-order linear deceleration: Accel = DeltaV / SettleTime
	const float SafeSettleTime = FMath::Max(0.05f, LinearSettleTime);
	FVector TargetAccel = DeltaV / SafeSettleTime;

	// Clamp acceleration so one frame cannot overshoot target velocity
	if (DeltaTime > 0.0001f)
	{
		TargetAccel.X = FMath::Clamp(TargetAccel.X, -FMath::Abs(DeltaV.X) / DeltaTime, FMath::Abs(DeltaV.X) / DeltaTime);
		TargetAccel.Y = FMath::Clamp(TargetAccel.Y, -FMath::Abs(DeltaV.Y) / DeltaTime, FMath::Abs(DeltaV.Y) / DeltaTime);
		TargetAccel.Z = FMath::Clamp(TargetAccel.Z, -FMath::Abs(DeltaV.Z) / DeltaTime, FMath::Abs(DeltaV.Z) / DeltaTime);
	}

	const float MassKg = FMath::Max(10.0f, TargetMesh->GetMass());
	const FVector RequiredForceUE = MassKg * TargetAccel; // kg*cm/s^2

	// Convert to Newtons (1 N = 100 UE force units)
	const FVector RequiredForceN = RequiredForceUE / SpaciflyPhysicsUnits::NewtonsToUE;

	// Normalize by available thruster ratings and clamp
	FVector NormalizedCmd = FVector::ZeroVector;
	NormalizedCmd.X = (RequiredForceN.X >= 0.0f) 
		? (RequiredForceN.X / FMath::Max(1.0f, PropulsionComponent->MaxForwardThrustN))
		: (RequiredForceN.X / FMath::Max(1.0f, PropulsionComponent->MaxReverseThrustN));

	NormalizedCmd.Y = RequiredForceN.Y / FMath::Max(1.0f, PropulsionComponent->MaxLateralThrustN);
	NormalizedCmd.Z = RequiredForceN.Z / FMath::Max(1.0f, PropulsionComponent->MaxVerticalThrustN);

	NormalizedCmd.X = FMath::Clamp(NormalizedCmd.X, -1.0f, 1.0f);
	NormalizedCmd.Y = FMath::Clamp(NormalizedCmd.Y, -1.0f, 1.0f);
	NormalizedCmd.Z = FMath::Clamp(NormalizedCmd.Z, -1.0f, 1.0f);

	return NormalizedCmd;
}
