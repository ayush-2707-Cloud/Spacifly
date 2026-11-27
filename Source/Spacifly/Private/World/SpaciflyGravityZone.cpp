// Copyright Epic Games, Inc. All Rights Reserved.

#include "World/SpaciflyGravityZone.h"
#include "Components/BoxComponent.h"
#include "Components/SpaciflyExplorerComponent.h"
#include "Data/SpaciflyPlanetData.h"

ASpaciflyGravityZone::ASpaciflyGravityZone()
{
	// Strict performance rule: zero Tick() overhead
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	RootComponent = TriggerBox;

	TriggerBox->SetBoxExtent(FVector(1000.f, 1000.f, 500.f));
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionObjectType(ECC_WorldDynamic);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Overlap);
	TriggerBox->SetGenerateOverlapEvents(true);
}

void ASpaciflyGravityZone::BeginPlay()
{
	Super::BeginPlay();

	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ASpaciflyGravityZone::OnTriggerBeginOverlap);
}

void ASpaciflyGravityZone::OnTriggerBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this)
	{
		return;
	}

	if (USpaciflyExplorerComponent* ExplorerComp = OtherActor->FindComponentByClass<USpaciflyExplorerComponent>())
	{
		if (PlanetData)
		{
			ExplorerComp->ApplyPlanetPhysics(PlanetData);
		}
	}
}
