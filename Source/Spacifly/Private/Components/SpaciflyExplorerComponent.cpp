// Copyright Epic Games, Inc. All Rights Reserved.

#include "Components/SpaciflyExplorerComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"

USpaciflyExplorerComponent::USpaciflyExplorerComponent()
{
	// Strict performance rule: zero Tick() usage
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	MaxOxygen = 100.0f;
	CurrentOxygen = 100.0f;
}

void USpaciflyExplorerComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentOxygen = MaxOxygen;

	// Cache baseline movement values from character movement component
	if (UCharacterMovementComponent* MoveComp = GetOwnerMovementComponent())
	{
		BaselineMaxWalkSpeed = MoveComp->MaxWalkSpeed;
		BaselineJumpZVelocity = MoveComp->JumpZVelocity;
		BaselineGroundFriction = MoveComp->GroundFriction;
		BaselineBrakingDecelerationWalking = MoveComp->BrakingDecelerationWalking;
		BaselineGravityScale = MoveComp->GravityScale;
		bHasCachedBaselines = true;
	}

	// Apply current planet physics if assigned prior to or at BeginPlay
	if (CurrentPlanetData)
	{
		ApplyPlanetPhysics(CurrentPlanetData);
	}

	// Start 1.0s telemetry timer for oxygen and hazard tracking without Tick()
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			TelemetryTimerHandle,
			this,
			&USpaciflyExplorerComponent::UpdateSuitTelemetry,
			1.0f,
			true
		);
	}

	// Initial telemetry broadcast
	OnSuitTelemetryUpdated.Broadcast(CurrentOxygen, MaxOxygen, CurrentPlanetData);
}

void USpaciflyExplorerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TelemetryTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void USpaciflyExplorerComponent::ApplyPlanetPhysics(USpaciflyPlanetData* NewPlanetData)
{
	CurrentPlanetData = NewPlanetData;

	UCharacterMovementComponent* MoveComp = GetOwnerMovementComponent();
	if (!MoveComp)
	{
		return;
	}

	if (!bHasCachedBaselines)
	{
		BaselineMaxWalkSpeed = MoveComp->MaxWalkSpeed;
		BaselineJumpZVelocity = MoveComp->JumpZVelocity;
		BaselineGroundFriction = MoveComp->GroundFriction;
		BaselineBrakingDecelerationWalking = MoveComp->BrakingDecelerationWalking;
		BaselineGravityScale = MoveComp->GravityScale;
		bHasCachedBaselines = true;
	}

	if (NewPlanetData)
	{
		// Apply planet gravity, walk speed and jump multipliers
		MoveComp->GravityScale = NewPlanetData->GravityScale;
		MoveComp->MaxWalkSpeed = BaselineMaxWalkSpeed * FMath::Max(0.1f, NewPlanetData->MovementSpeedMultiplier);
		MoveComp->JumpZVelocity = BaselineJumpZVelocity * FMath::Max(0.0f, NewPlanetData->JumpVelocityMultiplier);

		// Heavier ground friction and braking deceleration in proportion to planet gravity
		const float WeightFactor = FMath::Clamp(NewPlanetData->GravityScale, 0.5f, 3.0f);
		MoveComp->GroundFriction = BaselineGroundFriction * WeightFactor;
		MoveComp->BrakingDecelerationWalking = BaselineBrakingDecelerationWalking * WeightFactor;
	}
	else
	{
		ResetToBaselinePhysics();
	}

	// Broadcast updated state
	OnSuitTelemetryUpdated.Broadcast(CurrentOxygen, MaxOxygen, CurrentPlanetData);
}

void USpaciflyExplorerComponent::ResetToBaselinePhysics()
{
	if (UCharacterMovementComponent* MoveComp = GetOwnerMovementComponent())
	{
		MoveComp->GravityScale = BaselineGravityScale;
		MoveComp->MaxWalkSpeed = BaselineMaxWalkSpeed;
		MoveComp->JumpZVelocity = BaselineJumpZVelocity;
		MoveComp->GroundFriction = BaselineGroundFriction;
		MoveComp->BrakingDecelerationWalking = BaselineBrakingDecelerationWalking;
	}
}

void USpaciflyExplorerComponent::RefillOxygen(float Amount)
{
	CurrentOxygen = FMath::Clamp(CurrentOxygen + Amount, 0.0f, MaxOxygen);
	OnSuitTelemetryUpdated.Broadcast(CurrentOxygen, MaxOxygen, CurrentPlanetData);
}

void USpaciflyExplorerComponent::UpdateSuitTelemetry()
{
	// Base suit life support drain per second (0.1/s) plus any planet hazard drain
	float TotalDrain = 0.1f;

	if (CurrentPlanetData && CurrentPlanetData->bHasHiddenHazard)
	{
		TotalDrain += CurrentPlanetData->HazardDrainPerSecond;
	}

	CurrentOxygen = FMath::Clamp(CurrentOxygen - TotalDrain, 0.0f, MaxOxygen);

	OnSuitTelemetryUpdated.Broadcast(CurrentOxygen, MaxOxygen, CurrentPlanetData);
}

UCharacterMovementComponent* USpaciflyExplorerComponent::GetOwnerMovementComponent() const
{
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		return Character->GetCharacterMovement();
	}
	return nullptr;
}
