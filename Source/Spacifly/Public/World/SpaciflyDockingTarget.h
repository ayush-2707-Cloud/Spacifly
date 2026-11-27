// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SpaciflyDockingTarget.generated.h"

class UStaticMeshComponent;

/**
 * Kinematic rotating docking target pylon.
 * Rotates via swept kinematic movement (bSweep = true) so physics contact with ships
 * properly transfers impulse and pushes contacting bodies without tunneling or jitter.
 */
UCLASS()
class SPACIFLY_API ASpaciflyDockingTarget : public AActor
{
	GENERATED_BODY()

public:
	ASpaciflyDockingTarget();

	/** Root static mesh representing the docking pylon / ring */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DockingTarget")
	TObjectPtr<UStaticMeshComponent> PylonMesh;

	/** Continuous rotation rate in degrees per second (Pitch, Yaw, Roll) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DockingTarget", meta = (ClampMin = "-360.0", ClampMax = "360.0"))
	FRotator RotationRate = FRotator(0.0f, 15.0f, 0.0f);

protected:
	virtual void Tick(float DeltaTime) override;
};
