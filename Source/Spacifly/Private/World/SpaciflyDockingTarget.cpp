// Copyright Epic Games, Inc. All Rights Reserved.

#include "World/SpaciflyDockingTarget.h"
#include "Components/StaticMeshComponent.h"

ASpaciflyDockingTarget::ASpaciflyDockingTarget()
{
	PrimaryActorTick.bCanEverTick = true;

	PylonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PylonMesh"));
	SetRootComponent(PylonMesh);

	PylonMesh->SetMobility(EComponentMobility::Movable);
	PylonMesh->SetSimulatePhysics(false); // Kinematic body
	PylonMesh->SetEnableGravity(false);
	PylonMesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
}

void ASpaciflyDockingTarget::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!RotationRate.IsNearlyZero())
	{
		const FRotator DeltaRotation = RotationRate * DeltaTime;
		// Sweep enabled so kinematic motion properly displaces colliding physics pawns/ships
		AddActorLocalRotation(DeltaRotation, true);
	}
}
