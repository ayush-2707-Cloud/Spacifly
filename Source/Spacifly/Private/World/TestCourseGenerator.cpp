// Copyright Epic Games, Inc. All Rights Reserved.

#include "World/TestCourseGenerator.h"
#include "World/SpaciflyDockingTarget.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

ATestCourseGenerator::ATestCourseGenerator()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* RootComp = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(RootComp);
}

void ATestCourseGenerator::BeginPlay()
{
	Super::BeginPlay();

	GenerateCourse();
}

void ATestCourseGenerator::GenerateCourse()
{
	const FVector Origin = GetActorLocation();

	// 1. Generate sequential ring gates along positive X
	for (int32 i = 0; i < GateCount; ++i)
	{
		const FVector GateCenter = Origin + FVector((i + 1) * GateSpacing, 0.0f, 0.0f);
		BuildRingGate(GateCenter, i);
	}

	// 2. Generate floating zero-G obstacle boxes
	for (int32 i = 0; i < ObstacleCount; ++i)
	{
		const float Alpha = (float)(i + 1) / (float)(ObstacleCount + 1);
		const float AlongX = Alpha * (GateCount * GateSpacing);
		const float LateralY = ((i % 2 == 0) ? 1.0f : -1.0f) * FMath::RandRange(ObstacleSpread * 0.4f, ObstacleSpread);
		const float VerticalZ = FMath::RandRange(-400.0f, 400.0f);

		const FVector BoxLoc = Origin + FVector(AlongX, LateralY, VerticalZ);
		const FVector BoxScale(FMath::RandRange(2.0f, 4.0f), FMath::RandRange(2.0f, 4.0f), FMath::RandRange(2.0f, 4.0f));
		SpawnObstacleBox(BoxLoc, BoxScale);
	}

	// 3. Spawn the Kinematic Docking Target at the end of the course
	if (bSpawnDockingPylon)
	{
		const FVector PylonLoc = Origin + FVector((GateCount + 1) * GateSpacing, 0.0f, 0.0f);
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		if (ASpaciflyDockingTarget* DockingTarget = GetWorld()->SpawnActor<ASpaciflyDockingTarget>(ASpaciflyDockingTarget::StaticClass(), PylonLoc, FRotator::ZeroRotator, SpawnParams))
		{
			// Give the docking pylon an obvious visual cross/arm so the rotation is easy to see and match
			if (DockingTarget->PylonMesh)
			{
				if (UStaticMesh* CylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
				{
					DockingTarget->PylonMesh->SetStaticMesh(CylinderMesh);
					DockingTarget->PylonMesh->SetWorldScale3D(FVector(1.5f, 12.0f, 1.5f)); // Long rotating beam
				}
			}
		}
	}
}

void ATestCourseGenerator::BuildRingGate(const FVector& CenterLocation, int32 GateIndex)
{
	UStaticMesh* CylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (!CylinderMesh)
	{
		return;
	}

	// Create an 8-segment octagonal ring
	const int32 SegmentCount = 8;
	const float AngleStep = 360.0f / SegmentCount;
	const float SegmentLength = 2.0f * GateRadius * FMath::Sin(FMath::DegreesToRadians(AngleStep * 0.5f));

	for (int32 s = 0; s < SegmentCount; ++s)
	{
		const float MidAngleDeg = s * AngleStep;
		const float MidAngleRad = FMath::DegreesToRadians(MidAngleDeg);

		// Position on Y-Z plane facing down X
		const FVector Offset(0.0f, GateRadius * FMath::Cos(MidAngleRad), GateRadius * FMath::Sin(MidAngleRad));
		const FVector SegLocation = CenterLocation + Offset;

		UStaticMeshComponent* SegComp = NewObject<UStaticMeshComponent>(this);
		SegComp->RegisterComponent();
		SegComp->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
		SegComp->SetStaticMesh(CylinderMesh);
		SegComp->SetWorldLocation(SegLocation);

		// Orient tangent to circle on Y-Z plane
		const FRotator SegRot(MidAngleDeg + 90.0f, 0.0f, 0.0f);
		SegComp->SetWorldRotation(SegRot);
		SegComp->SetWorldScale3D(FVector(0.5f, 0.5f, SegmentLength / 100.0f));
		SegComp->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
}

void ATestCourseGenerator::SpawnObstacleBox(const FVector& Location, const FVector& Scale)
{
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!CubeMesh)
	{
		return;
	}

	UStaticMeshComponent* BoxComp = NewObject<UStaticMeshComponent>(this);
	BoxComp->RegisterComponent();
	BoxComp->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
	BoxComp->SetStaticMesh(CubeMesh);
	BoxComp->SetWorldLocation(Location);
	BoxComp->SetWorldScale3D(Scale);
	BoxComp->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	BoxComp->SetEnableGravity(false);
	BoxComp->SetSimulatePhysics(true);
	BoxComp->SetMassOverrideInKg(NAME_None, 2000.0f, true);
	BoxComp->SetLinearDamping(0.05f);
	BoxComp->SetAngularDamping(0.05f);
}
