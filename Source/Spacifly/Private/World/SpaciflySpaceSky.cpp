// Copyright Epic Games, Inc. All Rights Reserved.

#include "World/SpaciflySpaceSky.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"

ASpaciflySpaceSky::ASpaciflySpaceSky()
{
	PrimaryActorTick.bCanEverTick = true;

	SkyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SkyMesh"));
	SetRootComponent(SkyMesh);

	SkyMesh->SetCastShadow(false);
	SkyMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	SkyMesh->SetGenerateOverlapEvents(false);
	SkyMesh->CanCharacterStepUpOn = ECB_No;

	// Invert scale so inner faces of standard engine sphere face inward
	const float SphereScale = SkyRadius / 100.0f;
	SkyMesh->SetRelativeScale3D(FVector(-SphereScale, -SphereScale, -SphereScale));

	if (UStaticMesh* SphereAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
	{
		SkyMesh->SetStaticMesh(SphereAsset);
	}
}

void ASpaciflySpaceSky::BeginPlay()
{
	Super::BeginPlay();

	// Ensure scale matches SkyRadius
	const float SphereScale = SkyRadius / 100.0f;
	SkyMesh->SetWorldScale3D(FVector(-SphereScale, -SphereScale, -SphereScale));
}

void ASpaciflySpaceSky::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Anchor sky sphere directly to active player camera to prevent parallax translation
	if (APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0))
	{
		SetActorLocation(CameraManager->GetCameraLocation());
	}
}
