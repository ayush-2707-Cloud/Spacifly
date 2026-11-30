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
class UNiagaraComponent;
class UNiagaraSystem;
class UMaterialInstanceDynamic;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

UENUM(BlueprintType)
enum class ENozzleGimbalGroup : uint8
{
	RearMain     UMETA(DisplayName = "Rear Main Nozzle"),
	RearLeft     UMETA(DisplayName = "Rear Left Nozzle"),
	RearRight    UMETA(DisplayName = "Rear Right Nozzle"),
	VentralLower UMETA(DisplayName = "Ventral Lower Nozzle (Deferred)")
};

USTRUCT(BlueprintType)
struct FGimbalNozzleConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nozzle")
	ENozzleGimbalGroup Group = ENozzleGimbalGroup::RearMain;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nozzle")
	FName ComponentName = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Nozzle")
	TObjectPtr<USceneComponent> NozzleComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Nozzle")
	FVector BaseRestLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Nozzle")
	FRotator BaseRestRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nozzle")
	FVector PivotOffset = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Nozzle")
	FRotator CurrentDeflection = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nozzle")
	bool bActiveGimbal = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nozzle")
	float MaxDeflectionAngle = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nozzle")
	FVector ExhaustOffset = FVector(-60.0f, 0.0f, 0.0f);
};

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

	/** Sensitivity for mouse orbit camera */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera", meta = (ClampMin = "0.05", ClampMax = "5.0"))
	float CameraMouseSensitivity = 0.25f;

	/** Invert vertical pitch axis for mouse orbit camera */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	bool bInvertMouseY = false;

	/** Current relative orbit rotation of the chase camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Camera")
	FRotator CameraOrbitRotation = FRotator(-12.0f, 0.0f, 0.0f);

	/** Reset chase camera to directly behind ship */
	UFUNCTION(BlueprintCallable, Category = "Ship|Camera")
	void ResetCameraView();

	/** Mouse axis input handlers for orbiting camera */
	UFUNCTION(BlueprintCallable, Category = "Ship|Camera")
	void Input_MouseX(float Value);

	UFUNCTION(BlueprintCallable, Category = "Ship|Camera")
	void Input_MouseY(float Value);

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

	/** Switch between Spaceship Flight level and Gravity Field Exploration level */
	UFUNCTION(BlueprintCallable, Category = "Ship|Level")
	void SwitchLevel();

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

	/** Configured nozzle gimbals */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Nozzles")
	TArray<FGimbalNozzleConfig> NozzleConfigs;

	/** Maximum angular deflection for active rear nozzles (default 25 degrees) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Nozzles", meta = (ClampMin = "5.0", ClampMax = "45.0"))
	float MaxNozzleGimbalAngle = 25.0f;

	/** Mechanical gimbal servo interpolation speed (higher = faster response) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Nozzles", meta = (ClampMin = "5.0", ClampMax = "40.0"))
	float NozzleGimbalInterpSpeed = 16.0f;

	/** Current deflection angles of the rear gimbals relative to rest */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Nozzles")
	FRotator CurrentGimbalDeflection = FRotator::ZeroRotator;

	/** Target deflection angles commanded by input */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|Nozzles")
	FRotator TargetGimbalDeflection = FRotator::ZeroRotator;

	/** Invert Pitch direction for nozzle vectoring (default false: Pitch Up tilts nozzles down) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Nozzles")
	bool bInvertNozzlePitch = false;

	/** Invert Yaw direction for nozzle vectoring (default false: Yaw Left tilts nozzles right) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Nozzles")
	bool bInvertNozzleYaw = false;

	/** Niagara system for primary lavender engine exhaust beam */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|VFX")
	TObjectPtr<UNiagaraSystem> ThrustBeamNiagaraSystem;

	/** Niagara system for trailing edge wing ribbon trails */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|VFX")
	TObjectPtr<UNiagaraSystem> WingRibbonNiagaraSystem;

	/** Scale multiplier for the main central nozzle exhaust trail (default 55.0 to match 25m nozzle bore) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|VFX", meta = (ClampMin = "1.0", ClampMax = "200.0"))
	float MainNozzleTrailScale = 55.0f;

	/** Scale multiplier for the left/right nozzle exhaust trails (default 36.0 to match 16m nozzle bore) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|VFX", meta = (ClampMin = "1.0", ClampMax = "200.0"))
	float SideNozzleTrailScale = 36.0f;

	/** Scale multiplier for the wing ribbon trails (default 22.0 to match 184m wingspan) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|VFX", meta = (ClampMin = "1.0", ClampMax = "100.0"))
	float WingRibbonTrailScale = 22.0f;

	/** Niagara component for central main thruster */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|VFX")
	TObjectPtr<UNiagaraComponent> MainBeamVFX;

	/** Niagara component for left thruster */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|VFX")
	TObjectPtr<UNiagaraComponent> LeftBeamVFX;

	/** Niagara component for right thruster */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|VFX")
	TObjectPtr<UNiagaraComponent> RightBeamVFX;

	/** Niagara components for wing trailing edges */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship|VFX")
	TArray<TObjectPtr<UNiagaraComponent>> WingRibbonVFX;

	/** Current normalized deflection vector: X = Roll (0), Y = Pitch deflection (-1..1), Z = Yaw deflection (-1..1) */
	UFUNCTION(BlueprintPure, Category = "Ship|Nozzles")
	FVector GetNormalizedGimbalDeflection() const;

	/** Helper to initialize or re-bind nozzle scene components and default configs */
	UFUNCTION(BlueprintCallable, Category = "Ship|Nozzles")
	void InitializeNozzleConfigs();

	/** Helper to update nozzle rotation transforms and rotational lag in Tick */
	void UpdateThrustVectoring(float DeltaSeconds, const FVector& CommandedRotation, FVector& OutLaggedRotation);

	/** Helper to initialize Niagara exhaust beam and wing ribbons */
	void InitializeVFX();

	/** Helper to update Niagara parameters (throttle, colors) in Tick */
	void UpdateVFX(float DeltaSeconds, float Throttle);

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

	// Direct Hardware Key Handlers
	void OnWPressed() { RawKBTranslation.X = 1.0f; UpdateRawInputs(); }
	void OnWReleased() { if (RawKBTranslation.X > 0.0f) { RawKBTranslation.X = 0.0f; UpdateRawInputs(); } }
	void OnSPressed() { RawKBTranslation.X = -1.0f; UpdateRawInputs(); }
	void OnSReleased() { if (RawKBTranslation.X < 0.0f) { RawKBTranslation.X = 0.0f; UpdateRawInputs(); } }
	void OnAPressed() { RawKBTranslation.Y = -1.0f; RawKBRotation.Z = -1.0f; RawKBRotation.X = -0.35f; UpdateRawInputs(); }
	void OnAReleased() { if (RawKBTranslation.Y < 0.0f) { RawKBTranslation.Y = 0.0f; RawKBRotation.Z = 0.0f; RawKBRotation.X = 0.0f; UpdateRawInputs(); } }
	void OnDPressed() { RawKBTranslation.Y = 1.0f; RawKBRotation.Z = 1.0f; RawKBRotation.X = 0.35f; UpdateRawInputs(); }
	void OnDReleased() { if (RawKBTranslation.Y > 0.0f) { RawKBTranslation.Y = 0.0f; RawKBRotation.Z = 0.0f; RawKBRotation.X = 0.0f; UpdateRawInputs(); } }
	void OnSpacePressed() { RawKBTranslation.Z = 1.0f; UpdateRawInputs(); }
	void OnSpaceReleased() { if (RawKBTranslation.Z > 0.0f) { RawKBTranslation.Z = 0.0f; UpdateRawInputs(); } }
	void OnCtrlPressed() { RawKBTranslation.Z = -1.0f; UpdateRawInputs(); }
	void OnCtrlReleased() { if (RawKBTranslation.Z < 0.0f) { RawKBTranslation.Z = 0.0f; UpdateRawInputs(); } }
};
