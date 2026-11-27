// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SpaceShip.generated.h"

class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UShipPropulsionComponent;
class UFlightAssistComponent;
class UShipTuningData;
class UInstancedStaticMeshComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

/**
 * 6-DOF Newtonian Physics Ship Pawn for Spacifly.
 * Pure Chaos-physics driven body with Zero damping, 5,000 kg mass, and Continuous Collision Detection.
 */
UCLASS()
class SPACIFLY_API ASpaceShip : public APawn
{
	GENERATED_BODY()

public:
	ASpaceShip();

	/** Root mesh simulating 6-DOF Chaos physics */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Components")
	TObjectPtr<UStaticMeshComponent> ShipMeshComponent;

	/** Direct thruster propulsion component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Components")
	TObjectPtr<UShipPropulsionComponent> PropulsionComponent;

	/** Fly-by-wire flight assist component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Components")
	TObjectPtr<UFlightAssistComponent> FlightAssistComponent;

	/** Optional centralized tuning data asset to override thruster & assist parameters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Tuning")
	TObjectPtr<UShipTuningData> TuningData;

	/** Local space dust component for peripheral velocity and drift cues */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Visuals")
	TObjectPtr<UInstancedStaticMeshComponent> SpaceDustComponent;

	/** Number of local dust motes (default 250) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Visuals", meta = (ClampMin = "50", ClampMax = "1000"))
	int32 SpaceDustCount = 250;

	/** Bounding half-extent of the dust mote volume in cm (5000 cm = 50 meters) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Visuals")
	float SpaceDustBoxRadius = 5000.0f;

	/** Spring arm for external chase camera (lag disabled for zero jitter) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	/** External third-person chase camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Camera")
	TObjectPtr<UCameraComponent> ChaseCamera;

	/** Internal first-person cockpit camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Camera")
	TObjectPtr<UCameraComponent> CockpitCamera;

	// Enhanced Input Assets
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship|Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship|Input")
	TObjectPtr<UInputAction> IA_ThrustTranslation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship|Input")
	TObjectPtr<UInputAction> IA_ThrustRotation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship|Input")
	TObjectPtr<UInputAction> IA_ToggleFlightAssist;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship|Input")
	TObjectPtr<UInputAction> IA_ToggleLinearAssist;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship|Input")
	TObjectPtr<UInputAction> IA_Brake;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship|Input")
	TObjectPtr<UInputAction> IA_ToggleRCS;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship|Input")
	TObjectPtr<UInputAction> IA_ToggleCamera;

	/** Toggle between Chase and Cockpit camera views */
	UFUNCTION(BlueprintCallable, Category = "Ship|Camera")
	void ToggleCameraView();

	/** Telemetry accessors for HUD */
	UFUNCTION(BlueprintPure, Category = "Ship|Telemetry")
	float GetSpeedMps() const;

	UFUNCTION(BlueprintPure, Category = "Ship|Telemetry")
	FVector GetLinearVelocityMps() const;

	UFUNCTION(BlueprintPure, Category = "Ship|Telemetry")
	FVector GetAngularVelocityDeg() const;

	UFUNCTION(BlueprintPure, Category = "Ship|Telemetry")
	bool IsAngularAssistActive() const;

	UFUNCTION(BlueprintPure, Category = "Ship|Telemetry")
	bool IsLinearAssistActive() const;

	UFUNCTION(BlueprintPure, Category = "Ship|Telemetry")
	bool IsBraking() const;

	UFUNCTION(BlueprintPure, Category = "Ship|Telemetry")
	bool IsRCSActive() const;

	UFUNCTION(BlueprintPure, Category = "Ship|Telemetry")
	bool IsCockpitView() const { return bCockpitViewActive; }

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

private:
	bool bCockpitViewActive = false;

	// Enhanced Input Callbacks
	void Input_ThrustTranslation(const FInputActionValue& Value);
	void Input_ThrustRotation(const FInputActionValue& Value);
	void Input_ToggleFlightAssist();
	void Input_ToggleLinearAssist();
	void Input_BrakeStarted();
	void Input_BrakeCompleted();
	void Input_ToggleRCS();

	// Direct Keyboard/Mouse Fallback Input Handlers (Immediate Playability)
	FVector RawKBTranslation = FVector::ZeroVector;
	FVector RawKBRotation = FVector::ZeroVector;

	// Space Dust Simulation Cache
	TArray<FVector> DustMoteRelativeLocations;
	FVector PreviousShipLocation = FVector::ZeroVector;
	void InitializeSpaceDust();
	void UpdateSpaceDust(float DeltaSeconds);

	void UpdateRawInputs();

	void KB_Forward(float Value);
	void KB_Right(float Value);
	void KB_Up(float Value);
	void KB_Pitch(float Value);
	void KB_Yaw(float Value);
	void KB_Roll(float Value);
};
