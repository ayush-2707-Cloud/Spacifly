// Copyright Epic Games, Inc. All Rights Reserved.

#include "World/SpaciflyOrbitalPlanet.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"

ASpaciflyOrbitalPlanet::ASpaciflyOrbitalPlanet()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* RootComp = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(RootComp);

	SurfaceMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SurfaceMesh"));
	SurfaceMesh->SetupAttachment(RootComp);
	SurfaceMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	SurfaceMesh->SetCastShadow(false);

	AtmosphereMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AtmosphereMesh"));
	AtmosphereMesh->SetupAttachment(RootComp);
	AtmosphereMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	AtmosphereMesh->SetCastShadow(false);

	if (UStaticMesh* SphereAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
	{
		SurfaceMesh->SetStaticMesh(SphereAsset);
		AtmosphereMesh->SetStaticMesh(SphereAsset);
	}
}

void ASpaciflyOrbitalPlanet::BeginPlay()
{
	Super::BeginPlay();

	// Auto-locate primary sunlight source if not explicitly set
	if (!SunLightSource)
	{
		SunLightSource = Cast<ADirectionalLight>(UGameplayStatics::GetActorOfClass(GetWorld(), ADirectionalLight::StaticClass()));
	}

	// Apply scales
	SurfaceMesh->SetWorldScale3D(FVector(PlanetScale));
	AtmosphereMesh->SetWorldScale3D(FVector(PlanetScale * AtmosphereScaleMultiplier));

	// Create dynamic materials if base materials are present
	if (SurfaceMesh->GetMaterial(0))
	{
		SurfaceDynamicMaterial = SurfaceMesh->CreateAndSetMaterialInstanceDynamic(0);
		if (SurfaceDynamicMaterial)
		{
			SurfaceDynamicMaterial->SetVectorParameterValue(TEXT("BaseColor"), PlanetColor);
		}
	}

	if (AtmosphereMesh->GetMaterial(0))
	{
		AtmosphereDynamicMaterial = AtmosphereMesh->CreateAndSetMaterialInstanceDynamic(0);
		if (AtmosphereDynamicMaterial)
		{
			AtmosphereDynamicMaterial->SetVectorParameterValue(TEXT("AtmosphereColor"), AtmosphereColor);
			AtmosphereDynamicMaterial->SetScalarParameterValue(TEXT("FresnelPower"), AtmosphereFresnelPower);
		}
	}

	UpdateSunTerminator();
}

void ASpaciflyOrbitalPlanet::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Slow axial rotation of the planet surface
	if (SurfaceMesh && !FMath::IsNearlyZero(RotationSpeedDegPerSec))
	{
		SurfaceMesh->AddLocalRotation(FRotator(0.0f, RotationSpeedDegPerSec * DeltaTime, 0.0f));
	}

	UpdateSunTerminator();
}

void ASpaciflyOrbitalPlanet::UpdateSunTerminator()
{
	if (!SunLightSource)
	{
		return;
	}

	const FVector SunForwardVector = SunLightSource->GetActorForwardVector();

	if (SurfaceDynamicMaterial)
	{
		SurfaceDynamicMaterial->SetVectorParameterValue(TEXT("SunDirection"), SunForwardVector);
	}

	if (AtmosphereDynamicMaterial)
	{
		AtmosphereDynamicMaterial->SetVectorParameterValue(TEXT("SunDirection"), SunForwardVector);
	}
}
