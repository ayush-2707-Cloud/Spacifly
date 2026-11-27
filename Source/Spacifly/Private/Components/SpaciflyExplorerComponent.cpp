// Copyright Epic Games, Inc. All Rights Reserved.

#include "Components/SpaciflyExplorerComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"

USpaciflyExplorerComponent::USpaciflyExplorerComponent()
{
	// Strict performance rule: zero Tick() overhead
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
		BaseMaxWalkSpeed = MoveComp->MaxWalkSpeed;
		BaseJumpZVelocity = MoveComp->JumpZVelocity;
		BaseGroundFriction = MoveComp->GroundFriction;
		BaseBrakingDecelerationWalking = MoveComp->BrakingDecelerationWalking;
		BaseAirControl = MoveComp->AirControl;
		BaseGravityScale = MoveComp->GravityScale;
		bHasCachedBaselines = true;
	}

	// Apply current planet physics if assigned prior to or at BeginPlay
	if (CurrentPlanetData)
	{
		ApplyPlanetPhysics(CurrentPlanetData);
	}

	// Start 1.0s telemetry timer for life support tracking without Tick()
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

	// Initial broadcast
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
		BaseMaxWalkSpeed = MoveComp->MaxWalkSpeed;
		BaseJumpZVelocity = MoveComp->JumpZVelocity;
		BaseGroundFriction = MoveComp->GroundFriction;
		BaseBrakingDecelerationWalking = MoveComp->BrakingDecelerationWalking;
		BaseAirControl = MoveComp->AirControl;
		BaseGravityScale = MoveComp->GravityScale;
		bHasCachedBaselines = true;
	}

	if (NewPlanetData)
	{
		// 1. Direct physical gravity & surface ground friction
		MoveComp->GravityScale = NewPlanetData->GravityScale;
		MoveComp->GroundFriction = NewPlanetData->GroundFriction;

		// 2. Smooth walk/sprint scaling: low-G gives longer bounding strides, high-G feels heavy
		MoveComp->MaxWalkSpeed = BaseMaxWalkSpeed / FMath::Pow(FMath::Max(NewPlanetData->GravityScale, 0.35f), 0.35f);

		// 3. Jump impulse tuning: GravityScale handles physical arc, subtle scalar maintains smooth animation frames
		MoveComp->JumpZVelocity = BaseJumpZVelocity * FMath::Clamp(FMath::Pow(NewPlanetData->GravityScale, 0.12f), 0.80f, 1.05f);

		// 4. Braking deceleration: low-G produces realistic drift/inertia, high-G stops abruptly
		MoveComp->BrakingDecelerationWalking = BaseBrakingDecelerationWalking * FMath::Clamp(NewPlanetData->GravityScale, 0.2f, 2.0f);
	}
	else
	{
		ResetToBaselinePhysics();
	}

	// Notify listeners (UI, HUD, Audio)
	OnPlanetChanged.Broadcast(CurrentPlanetData);
	OnSuitTelemetryUpdated.Broadcast(CurrentOxygen, MaxOxygen, CurrentPlanetData);
}

void USpaciflyExplorerComponent::ResetToBaselinePhysics()
{
	if (UCharacterMovementComponent* MoveComp = GetOwnerMovementComponent())
	{
		MoveComp->GravityScale = BaseGravityScale;
		MoveComp->MaxWalkSpeed = BaseMaxWalkSpeed;
		MoveComp->JumpZVelocity = BaseJumpZVelocity;
		MoveComp->GroundFriction = BaseGroundFriction;
		MoveComp->BrakingDecelerationWalking = BaseBrakingDecelerationWalking;
		MoveComp->AirControl = BaseAirControl;
	}
}

void USpaciflyExplorerComponent::RefillOxygen(float Amount)
{
	CurrentOxygen = FMath::Clamp(CurrentOxygen + Amount, 0.0f, MaxOxygen);
	OnSuitTelemetryUpdated.Broadcast(CurrentOxygen, MaxOxygen, CurrentPlanetData);
}

void USpaciflyExplorerComponent::UpdateSuitTelemetry()
{
	// Consume oxygen based on active planet's drain rate
	const float DrainRate = CurrentPlanetData ? CurrentPlanetData->OxygenDrainPerSecond : 0.2f;
	CurrentOxygen = FMath::Clamp(CurrentOxygen - DrainRate, 0.0f, MaxOxygen);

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
