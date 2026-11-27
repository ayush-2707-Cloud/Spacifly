// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TestCourseGenerator.generated.h"

class ASpaciflyDockingTarget;

/**
 * Procedural test course generator for the Chaos Flight Prototype.
 * Spawns ring gates, zero-G obstacle boxes, and the rotating docking target
 * entirely from editable properties, eliminating manual level layout work.
 */
UCLASS()
class SPACIFLY_API ATestCourseGenerator : public AActor
{
	GENERATED_BODY()

public:
	ATestCourseGenerator();

	/** Number of ring gates along the flight corridor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TestCourse|Gates", meta = (ClampMin = "1", ClampMax = "20"))
	int32 GateCount = 6;

	/** Distance (in cm) between consecutive gates along the X corridor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TestCourse|Gates", meta = (ClampMin = "500.0"))
	float GateSpacing = 2500.0f;

	/** Radius (in cm) of each ring gate opening */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TestCourse|Gates", meta = (ClampMin = "300.0"))
	float GateRadius = 700.0f;

	/** Number of floating zero-G obstacle boxes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TestCourse|Obstacles", meta = (ClampMin = "0", ClampMax = "50"))
	int32 ObstacleCount = 8;

	/** Lateral spread (in cm) of obstacle boxes around the corridor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TestCourse|Obstacles")
	float ObstacleSpread = 1200.0f;

	/** Whether to spawn the rotating kinematic docking target at the end */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TestCourse|Docking")
	bool bSpawnDockingPylon = true;

protected:
	virtual void BeginPlay() override;

private:
	void GenerateCourse();
	void BuildRingGate(const FVector& CenterLocation, int32 GateIndex);
	void SpawnObstacleBox(const FVector& Location, const FVector& Scale);
};
