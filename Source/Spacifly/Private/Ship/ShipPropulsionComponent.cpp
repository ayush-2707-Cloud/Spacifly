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

	if (!TargetMesh || !TargetMesh->IsSimulatingPhysics())
	{
		return;
	}

	const float PowerScale = bRCSModeActive ? RCSStrengthScale : 1.0f;

	// 1. Compute Local-Space Linear Force (Newtons)
	FVector LocalForceN = FVector::ZeroVector;
	LocalForceN.X = (LinearCommand.X >= 0.0f) ? (LinearCommand.X * MaxForwardThrustN) : (LinearCommand.X * MaxReverseThrustN);
	LocalForceN.Y = LinearCommand.Y * MaxLateralThrustN;
	LocalForceN.Z = LinearCommand.Z * MaxVerticalThrustN;
	LocalForceN *= PowerScale;

	// 2. Compute Local-Space Angular Torque (Newton-meters)
	FVector LocalTorqueNm = FVector::ZeroVector;
	LocalTorqueNm.X = AngularCommand.X * MaxRollTorqueNm;
	LocalTorqueNm.Y = AngularCommand.Y * MaxPitchTorqueNm;
	LocalTorqueNm.Z = AngularCommand.Z * MaxYawTorqueNm;
	LocalTorqueNm *= PowerScale;

	CurrentAppliedForceN = LocalForceN;
	CurrentAppliedTorqueNm = LocalTorqueNm;

	// 3. Convert Local Forces and Torques to World Space
	const FTransform& BodyTransform = TargetMesh->GetComponentTransform();
	const FVector WorldForceUE = BodyTransform.TransformVectorNoScale(LocalForceN * SpaciflyPhysicsUnits::NewtonsToUE);
	const FVector WorldTorqueUE = BodyTransform.TransformVectorNoScale(LocalTorqueNm * SpaciflyPhysicsUnits::NewtonMetersToUE);

	// 4. Apply to simulated body (bAllowSubstepping = true distributes force across substeps in Chaos)
	if (!WorldForceUE.IsNearlyZero())
	{
		TargetMesh->AddForce(WorldForceUE, NAME_None, false);
	}

	if (!WorldTorqueUE.IsNearlyZero())
	{
		TargetMesh->AddTorqueInRadians(WorldTorqueUE, NAME_None, false);
	}
}
