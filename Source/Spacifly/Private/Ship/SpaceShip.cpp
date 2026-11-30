// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ship/SpaceShip.h"
#include "Ship/ShipPropulsionComponent.h"
#include "Ship/FlightAssistComponent.h"
#include "Ship/ShipTuningData.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"

ASpaceShip::ASpaceShip()
{
	PrimaryActorTick.bCanEverTick = true;

	// 1. Root mesh: 6-DOF Newtonian body
	ShipMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShipMeshComponent"));
	SetRootComponent(ShipMeshComponent);
	ShipMeshComponent->SetMobility(EComponentMobility::Movable);

	// Load standard engine placeholder mesh so the pawn immediately has geometry & physics collision
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshAsset.Succeeded())
	{
		ShipMeshComponent->SetStaticMesh(CubeMeshAsset.Object);
		ShipMeshComponent->SetRelativeScale3D(FVector(3.0f, 1.5f, 0.8f)); // Symmetrical ship hull
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMatAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMatAsset.Succeeded())
	{
		ShipMeshComponent->SetMaterial(0, BaseMatAsset.Object);
	}

	ShipMeshComponent->SetEnableGravity(false);
	ShipMeshComponent->SetLinearDamping(0.0f);
	ShipMeshComponent->SetAngularDamping(0.0f);
	ShipMeshComponent->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);

	if (!HasAnyFlags(RF_ClassDefaultObject))
	{
		ShipMeshComponent->SetSimulatePhysics(true);
		ShipMeshComponent->SetMassOverrideInKg(NAME_None, 5000.0f, true);
		ShipMeshComponent->SetUseCCD(true);
	}

	// 2. Propulsion and Flight Assist components
	PropulsionComponent = CreateDefaultSubobject<UShipPropulsionComponent>(TEXT("PropulsionComponent"));
	FlightAssistComponent = CreateDefaultSubobject<UFlightAssistComponent>(TEXT("FlightAssistComponent"));

	// 3. Camera Setup: Jitter-free chase camera (no spring-arm lag, collision probe disabled to prevent ground clipping)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(ShipMeshComponent);
	CameraBoom->TargetArmLength = 4500.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 500.0f);
	CameraOrbitRotation = FRotator(-12.0f, 0.0f, 0.0f);
	CameraBoom->SetRelativeRotation(CameraOrbitRotation);
	CameraBoom->bDoCollisionTest = false; // Prevents camera from collapsing into hull or terrain
	CameraBoom->bEnableCameraLag = false;
	CameraBoom->bEnableCameraRotationLag = false;
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bInheritPitch = true;
	CameraBoom->bInheritYaw = true;
	CameraBoom->bInheritRoll = false; // Don't roll camera with ship banking to prevent disorienting horizon tilt

	ChaseCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ChaseCamera"));
	ChaseCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	ChaseCamera->bUsePawnControlRotation = false;

	// Use standard Histogram auto-exposure with gentle bias to preserve vibrant space nebulae without blowing out
	ChaseCamera->PostProcessSettings.bOverride_AutoExposureMethod = true;
	ChaseCamera->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
	ChaseCamera->PostProcessSettings.bOverride_AutoExposureBias = true;
	ChaseCamera->PostProcessSettings.AutoExposureBias = -0.5f;
	ChaseCamera->PostProcessSettings.bOverride_AutoExposureMinBrightness = false;
	ChaseCamera->PostProcessSettings.bOverride_AutoExposureMaxBrightness = false;

	CockpitCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("CockpitCamera"));
	CockpitCamera->SetupAttachment(ShipMeshComponent);
	CockpitCamera->SetRelativeLocation(FVector(160.0f, 0.0f, 40.0f));
	CockpitCamera->bUsePawnControlRotation = false;
	CockpitCamera->SetActive(false);

	CockpitCamera->PostProcessSettings.bOverride_AutoExposureMethod = true;
	CockpitCamera->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
	CockpitCamera->PostProcessSettings.bOverride_AutoExposureBias = true;
	CockpitCamera->PostProcessSettings.AutoExposureBias = -0.5f;
	CockpitCamera->PostProcessSettings.bOverride_AutoExposureMinBrightness = false;
	CockpitCamera->PostProcessSettings.AutoExposureMaxBrightness = false;

	// 4. Space Dust Motes: Peripheral velocity and zero-G drift cues
	SpaceDustComponent = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("SpaceDustComponent"));
	SpaceDustComponent->SetupAttachment(RootComponent);
	SpaceDustComponent->SetCastShadow(false);
	SpaceDustComponent->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	SpaceDustComponent->SetGenerateOverlapEvents(false);
	SpaceDustComponent->CanCharacterStepUpOn = ECB_No;

	if (UStaticMesh* SphereAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
	{
		SpaceDustComponent->SetStaticMesh(SphereAsset);
	}

	// 5. Default Niagara Trail VFX
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> ThrustVFXFinder(TEXT("/Game/Spacifly/VFX/NS_Spaceship_ThrustTrail.NS_Spaceship_ThrustTrail"));
	if (ThrustVFXFinder.Succeeded())
	{
		ThrustBeamNiagaraSystem = ThrustVFXFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> WingVFXFinder(TEXT("/Game/Spacifly/VFX/NS_Spaceship_WingRibbon.NS_Spaceship_WingRibbon"));
	if (WingVFXFinder.Succeeded())
	{
		WingRibbonNiagaraSystem = WingVFXFinder.Object;
	}

	// Automatically possess with local player 0 so flight controls work immediately
	AutoPossessPlayer = EAutoReceiveInput::Player0;
}

void ASpaceShip::BeginPlay()
{
	Super::BeginPlay();

	// Fallback mesh assignment if spawned dynamically or without CDO mesh
	if (ShipMeshComponent && !ShipMeshComponent->GetStaticMesh())
	{
		if (UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
		{
			ShipMeshComponent->SetStaticMesh(CubeMesh);
			ShipMeshComponent->SetRelativeScale3D(FVector(3.0f, 1.5f, 0.8f));
		}
	}

	if (ShipMeshComponent)
	{
		ShipMeshComponent->SetSimulatePhysics(true);
		ShipMeshComponent->SetMassOverrideInKg(NAME_None, 5000.0f, true);
		ShipMeshComponent->SetUseCCD(true);
		ShipMeshComponent->WakeAllRigidBodies();
	}

	if (ChaseCamera)
	{
		ChaseCamera->SetActive(!bCockpitViewActive);
	}

	// Apply centralized tuning data asset if assigned
	if (TuningData)
	{
		if (PropulsionComponent)
		{
			PropulsionComponent->MaxForwardThrustN = TuningData->MaxForwardThrustN;
			PropulsionComponent->MaxReverseThrustN = TuningData->MaxReverseThrustN;
			PropulsionComponent->MaxLateralThrustN = TuningData->MaxLateralThrustN;
			PropulsionComponent->MaxVerticalThrustN = TuningData->MaxVerticalThrustN;
			PropulsionComponent->MaxPitchTorqueNm = TuningData->MaxPitchTorqueNm;
			PropulsionComponent->MaxYawTorqueNm = TuningData->MaxYawTorqueNm;
			PropulsionComponent->MaxRollTorqueNm = TuningData->MaxRollTorqueNm;
			PropulsionComponent->RCSStrengthScale = TuningData->RCSStrengthScale;
		}

		if (FlightAssistComponent)
		{
			FlightAssistComponent->AngularSettleTime = TuningData->AngularSettleTime;
			FlightAssistComponent->LinearSettleTime = TuningData->LinearSettleTime;
			FlightAssistComponent->MaxAngularVelocityDeg = TuningData->MaxAngularVelocityDeg;
			FlightAssistComponent->CruiseSpeedMps = TuningData->CruiseSpeedMps;
		}
	}

	// Capture input immediately on play so keyboard and mouse are captured without requiring extra clicks
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		FInputModeGameOnly GameInputMode;
		GameInputMode.SetConsumeCaptureMouseDown(true);
		PlayerController->SetInputMode(GameInputMode);
		PlayerController->bShowMouseCursor = false;

		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}

	// Initialize camera orbit rotation from current SpringArm transform
	if (CameraBoom)
	{
		CameraBoom->bUsePawnControlRotation = false;
		CameraOrbitRotation = CameraBoom->GetRelativeRotation();
	}

	InitializeSpaceDust();
	InitializeNozzleConfigs();
	InitializeVFX();
	PreviousShipLocation = GetActorLocation();
}

void ASpaceShip::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateSpaceDust(DeltaSeconds);

	// Merge persistent key input with real-time hardware polling so W/S/A/D CANNOT be dropped or overwritten
	FVector Translation = RawKBTranslation;
	FVector Rotation = RawKBRotation;

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		// 1. Forward thrust (W)
		if (PC->IsInputKeyDown(EKeys::W))
		{
			Translation.X = FMath::Max(Translation.X, 1.0f);
		}

		// 2. Slow Down / Brake / Reverse (S)
		const float CurrentSpeedMps = GetSpeedMps();
		if (PC->IsInputKeyDown(EKeys::S))
		{
			if (CurrentSpeedMps > 0.5f)
			{
				if (FlightAssistComponent)
				{
					FlightAssistComponent->SetBrake(true);
				}
				Translation.X = 0.0f;
			}
			else
			{
				Translation.X = FMath::Min(Translation.X, -0.6f);
				if (FlightAssistComponent)
				{
					FlightAssistComponent->SetBrake(false);
				}
			}
		}
		else
		{
			if (FlightAssistComponent && !PC->IsInputKeyDown(EKeys::X))
			{
				FlightAssistComponent->SetBrake(false);
			}
		}

		// 3. Turn Left (A / Left Arrow) and Turn Right (D / Right Arrow) with responsive banking and strafe
		if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left))
		{
			Rotation.Z = FMath::Min(Rotation.Z, -1.0f);
			Rotation.X = FMath::Min(Rotation.X, -0.35f);
			Translation.Y = FMath::Min(Translation.Y, -0.4f);
		}
		if (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right))
		{
			Rotation.Z = FMath::Max(Rotation.Z, 1.0f);
			Rotation.X = FMath::Max(Rotation.X, 0.35f);
			Translation.Y = FMath::Max(Translation.Y, 0.4f);
		}

		// 4. Vertical translation: Space (Up), LeftControl / C (Down)
		if (PC->IsInputKeyDown(EKeys::SpaceBar)) Translation.Z = FMath::Max(Translation.Z, 1.0f);
		if (PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::C)) Translation.Z = FMath::Min(Translation.Z, -1.0f);

		// 5. Pitch up / down (Arrow keys Up/Down)
		if (PC->IsInputKeyDown(EKeys::Up)) Rotation.Y = -1.0f;
		if (PC->IsInputKeyDown(EKeys::Down)) Rotation.Y = 1.0f;

		// 6. Roll keys (Q / E)
		if (PC->IsInputKeyDown(EKeys::E)) Rotation.X = 1.0f;
		if (PC->IsInputKeyDown(EKeys::Q)) Rotation.X = -1.0f;
	}

	// Dynamic thrust-vectoring nozzle gimbals and physical rotational lag
	FVector LaggedRotation = Rotation;
	UpdateThrustVectoring(DeltaSeconds, Rotation, LaggedRotation);

	if (PropulsionComponent)
	{
		PropulsionComponent->SetLinearCommand(Translation);
		PropulsionComponent->SetAngularCommand(LaggedRotation);
	}

	if (FlightAssistComponent)
	{
		FlightAssistComponent->SetRawLinearInput(Translation);
		FlightAssistComponent->SetRawAngularInput(LaggedRotation);
	}

	// Update lavender exhaust beam & ribbon VFX
	const float ForwardThrottle = FMath::Clamp(Translation.X, 0.0f, 1.0f);
	UpdateVFX(DeltaSeconds, ForwardThrottle);
}

void ASpaceShip::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// 1. Enhanced Input bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (IA_ThrustTranslation)
		{
			EnhancedInputComponent->BindAction(IA_ThrustTranslation, ETriggerEvent::Triggered, this, &ASpaceShip::Input_ThrustTranslation);
			EnhancedInputComponent->BindAction(IA_ThrustTranslation, ETriggerEvent::Completed, this, &ASpaceShip::Input_ThrustTranslation);
		}

		if (IA_ThrustRotation)
		{
			EnhancedInputComponent->BindAction(IA_ThrustRotation, ETriggerEvent::Triggered, this, &ASpaceShip::Input_ThrustRotation);
			EnhancedInputComponent->BindAction(IA_ThrustRotation, ETriggerEvent::Completed, this, &ASpaceShip::Input_ThrustRotation);
		}

		if (IA_ToggleFlightAssist)
		{
			EnhancedInputComponent->BindAction(IA_ToggleFlightAssist, ETriggerEvent::Started, this, &ASpaceShip::Input_ToggleFlightAssist);
		}

		if (IA_ToggleLinearAssist)
		{
			EnhancedInputComponent->BindAction(IA_ToggleLinearAssist, ETriggerEvent::Started, this, &ASpaceShip::Input_ToggleLinearAssist);
		}

		if (IA_Brake)
		{
			EnhancedInputComponent->BindAction(IA_Brake, ETriggerEvent::Started, this, &ASpaceShip::Input_BrakeStarted);
			EnhancedInputComponent->BindAction(IA_Brake, ETriggerEvent::Completed, this, &ASpaceShip::Input_BrakeCompleted);
		}

		if (IA_ToggleRCS)
		{
			EnhancedInputComponent->BindAction(IA_ToggleRCS, ETriggerEvent::Started, this, &ASpaceShip::Input_ToggleRCS);
		}

		if (IA_ToggleCamera)
		{
			EnhancedInputComponent->BindAction(IA_ToggleCamera, ETriggerEvent::Started, this, &ASpaceShip::ToggleCameraView);
		}
	}

	// 2. Direct Hardware Key Bindings (guarantees toggles and flight keys work immediately without needing InputSettings)
	PlayerInputComponent->BindKey(EKeys::W, IE_Pressed, this, &ASpaceShip::OnWPressed);
	PlayerInputComponent->BindKey(EKeys::W, IE_Released, this, &ASpaceShip::OnWReleased);
	PlayerInputComponent->BindKey(EKeys::S, IE_Pressed, this, &ASpaceShip::OnSPressed);
	PlayerInputComponent->BindKey(EKeys::S, IE_Released, this, &ASpaceShip::OnSReleased);
	PlayerInputComponent->BindKey(EKeys::A, IE_Pressed, this, &ASpaceShip::OnAPressed);
	PlayerInputComponent->BindKey(EKeys::A, IE_Released, this, &ASpaceShip::OnAReleased);
	PlayerInputComponent->BindKey(EKeys::D, IE_Pressed, this, &ASpaceShip::OnDPressed);
	PlayerInputComponent->BindKey(EKeys::D, IE_Released, this, &ASpaceShip::OnDReleased);
	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ASpaceShip::OnSpacePressed);
	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Released, this, &ASpaceShip::OnSpaceReleased);
	PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Pressed, this, &ASpaceShip::OnCtrlPressed);
	PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Released, this, &ASpaceShip::OnCtrlReleased);

	PlayerInputComponent->BindKey(EKeys::F, IE_Pressed, this, &ASpaceShip::Input_ToggleFlightAssist);
	PlayerInputComponent->BindKey(EKeys::B, IE_Pressed, this, &ASpaceShip::Input_ToggleLinearAssist);
	PlayerInputComponent->BindKey(EKeys::X, IE_Pressed, this, &ASpaceShip::Input_BrakeStarted);
	PlayerInputComponent->BindKey(EKeys::X, IE_Released, this, &ASpaceShip::Input_BrakeCompleted);
	PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &ASpaceShip::Input_ToggleRCS);
	PlayerInputComponent->BindKey(EKeys::V, IE_Pressed, this, &ASpaceShip::ToggleCameraView);
	PlayerInputComponent->BindKey(EKeys::M, IE_Pressed, this, &ASpaceShip::SwitchLevel);

	// Mouse orbit camera controls
	PlayerInputComponent->BindAxisKey(EKeys::MouseX, this, &ASpaceShip::Input_MouseX);
	PlayerInputComponent->BindAxisKey(EKeys::MouseY, this, &ASpaceShip::Input_MouseY);
	PlayerInputComponent->BindKey(EKeys::MiddleMouseButton, IE_Pressed, this, &ASpaceShip::ResetCameraView);

	// 3. Fallback Legacy Axis/Action mappings (Keyboard only - Mouse is strictly reserved for Camera Orbit)
	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ASpaceShip::KB_Forward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ASpaceShip::KB_Right);
	PlayerInputComponent->BindAxis(TEXT("MoveUp"), this, &ASpaceShip::KB_Up);
	PlayerInputComponent->BindAxis(TEXT("Roll"), this, &ASpaceShip::KB_Roll);

	PlayerInputComponent->BindAction(TEXT("ToggleFlightAssist"), IE_Pressed, this, &ASpaceShip::Input_ToggleFlightAssist);
	PlayerInputComponent->BindAction(TEXT("ToggleLinearAssist"), IE_Pressed, this, &ASpaceShip::Input_ToggleLinearAssist);
	PlayerInputComponent->BindAction(TEXT("Brake"), IE_Pressed, this, &ASpaceShip::Input_BrakeStarted);
	PlayerInputComponent->BindAction(TEXT("Brake"), IE_Released, this, &ASpaceShip::Input_BrakeCompleted);
	PlayerInputComponent->BindAction(TEXT("ToggleRCS"), IE_Pressed, this, &ASpaceShip::Input_ToggleRCS);
	PlayerInputComponent->BindAction(TEXT("ToggleCamera"), IE_Pressed, this, &ASpaceShip::ToggleCameraView);
}

void ASpaceShip::Input_ThrustTranslation(const FInputActionValue& Value)
{
	if (FlightAssistComponent)
	{
		const FVector InputVec = Value.Get<FVector>();
		// X = Forward/Back, Y = Right/Left, Z = Up/Down
		FlightAssistComponent->SetRawLinearInput(InputVec);
	}
}

void ASpaceShip::Input_ThrustRotation(const FInputActionValue& Value)
{
	if (FlightAssistComponent)
	{
		const FVector InputVec = Value.Get<FVector>();
		// X = Roll, Y = Pitch, Z = Yaw
		FlightAssistComponent->SetRawAngularInput(InputVec);
	}
}

void ASpaceShip::Input_ToggleFlightAssist()
{
	if (FlightAssistComponent)
	{
		FlightAssistComponent->ToggleAngularAssist();
	}
}

void ASpaceShip::Input_ToggleLinearAssist()
{
	if (FlightAssistComponent)
	{
		FlightAssistComponent->ToggleLinearAssist();
	}
}

void ASpaceShip::Input_BrakeStarted()
{
	if (FlightAssistComponent)
	{
		FlightAssistComponent->SetBrake(true);
	}
}

void ASpaceShip::Input_BrakeCompleted()
{
	if (FlightAssistComponent)
	{
		FlightAssistComponent->SetBrake(false);
	}
}

void ASpaceShip::Input_ToggleRCS()
{
	if (PropulsionComponent)
	{
		PropulsionComponent->ToggleRCSMode();
	}
}

void ASpaceShip::ToggleCameraView()
{
	bCockpitViewActive = !bCockpitViewActive;

	if (ChaseCamera && CockpitCamera)
	{
		ChaseCamera->SetActive(!bCockpitViewActive);
		CockpitCamera->SetActive(bCockpitViewActive);
	}
}

void ASpaceShip::SwitchLevel()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FString CurrentMap = World->GetMapName();
	CurrentMap.RemoveFromStart(World->StreamingLevelsPrefix);

	if (CurrentMap.Contains(TEXT("ChaosFlightTest")) || CurrentMap.Contains(TEXT("Spaceship")))
	{
		UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/ThirdPerson/Lvl_ThirdPerson")));
	}
	else
	{
		UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Spacifly/Levels/ChaosFlightTest")));
	}
}

void ASpaceShip::UpdateRawInputs()
{
	if (PropulsionComponent)
	{
		PropulsionComponent->SetLinearCommand(RawKBTranslation);
		PropulsionComponent->SetAngularCommand(RawKBRotation);
	}

	if (FlightAssistComponent)
	{
		FlightAssistComponent->SetRawLinearInput(RawKBTranslation);
		FlightAssistComponent->SetRawAngularInput(RawKBRotation);
	}
}

void ASpaceShip::KB_Forward(float Value)
{
	if (FMath::Abs(Value) > 0.01f || FMath::Abs(RawKBTranslation.X) > 0.01f)
	{
		RawKBTranslation.X = Value;
		UpdateRawInputs();
	}
}

void ASpaceShip::KB_Right(float Value)
{
	if (FMath::Abs(Value) > 0.01f || FMath::Abs(RawKBTranslation.Y) > 0.01f)
	{
		RawKBTranslation.Y = Value;
		UpdateRawInputs();
	}
}

void ASpaceShip::KB_Up(float Value)
{
	if (FMath::Abs(Value) > 0.01f || FMath::Abs(RawKBTranslation.Z) > 0.01f)
	{
		RawKBTranslation.Z = Value;
		UpdateRawInputs();
	}
}

void ASpaceShip::KB_Pitch(float Value)
{
	if (FMath::Abs(Value) > 0.01f || FMath::Abs(RawKBRotation.Y) > 0.01f)
	{
		RawKBRotation.Y = Value;
		UpdateRawInputs();
	}
}

void ASpaceShip::KB_Yaw(float Value)
{
	if (FMath::Abs(Value) > 0.01f || FMath::Abs(RawKBRotation.Z) > 0.01f)
	{
		RawKBRotation.Z = Value;
		UpdateRawInputs();
	}
}

void ASpaceShip::KB_Roll(float Value)
{
	if (FMath::Abs(Value) > 0.01f || FMath::Abs(RawKBRotation.X) > 0.01f)
	{
		RawKBRotation.X = Value;
		UpdateRawInputs();
	}
}

float ASpaceShip::GetSpeedMps() const
{
	if (PropulsionComponent)
	{
		return PropulsionComponent->GetCurrentSpeedMps();
	}
	return 0.0f;
}

FVector ASpaceShip::GetLinearVelocityMps() const
{
	if (PropulsionComponent)
	{
		return PropulsionComponent->GetCurrentLinearVelocityMps();
	}
	return FVector::ZeroVector;
}

FVector ASpaceShip::GetAngularVelocityDeg() const
{
	if (PropulsionComponent)
	{
		return PropulsionComponent->GetCurrentAngularVelocityDegS();
	}
	return FVector::ZeroVector;
}

bool ASpaceShip::IsAngularAssistActive() const
{
	return FlightAssistComponent ? FlightAssistComponent->bAngularAssistActive : false;
}

bool ASpaceShip::IsLinearAssistActive() const
{
	return FlightAssistComponent ? FlightAssistComponent->bLinearAssistActive : false;
}

bool ASpaceShip::IsBraking() const
{
	return FlightAssistComponent ? FlightAssistComponent->bBrakeActive : false;
}

bool ASpaceShip::IsRCSActive() const
{
	return PropulsionComponent ? PropulsionComponent->bRCSModeActive : false;
}

void ASpaceShip::InitializeSpaceDust()
{
	if (!SpaceDustComponent)
	{
		return;
	}

	SpaceDustComponent->ClearInstances();
	DustMoteRelativeLocations.Empty();
	DustMoteRelativeLocations.Reserve(SpaceDustCount);

	const FVector MoteScale(0.04f, 0.04f, 0.04f); // ~4 cm specks

	for (int32 i = 0; i < SpaceDustCount; ++i)
	{
		const FVector RandomOffset(
			FMath::RandRange(-SpaceDustBoxRadius, SpaceDustBoxRadius),
			FMath::RandRange(-SpaceDustBoxRadius, SpaceDustBoxRadius),
			FMath::RandRange(-SpaceDustBoxRadius, SpaceDustBoxRadius)
		);

		DustMoteRelativeLocations.Add(RandomOffset);
		SpaceDustComponent->AddInstance(FTransform(FRotator::ZeroRotator, RandomOffset, MoteScale));
	}
}

void ASpaceShip::UpdateSpaceDust(float DeltaSeconds)
{
	if (!SpaceDustComponent || DustMoteRelativeLocations.Num() == 0)
	{
		return;
	}

	const FVector CurrentShipLocation = GetActorLocation();
	const FVector DeltaMove = CurrentShipLocation - PreviousShipLocation;
	PreviousShipLocation = CurrentShipLocation;

	const float BoxSize = SpaceDustBoxRadius * 2.0f;
	const FVector MoteScale(0.04f, 0.04f, 0.04f);

	for (int32 i = 0; i < DustMoteRelativeLocations.Num(); ++i)
	{
		FVector& Offset = DustMoteRelativeLocations[i];
		// Dust particles remain in world space, so relative offset moves opposite ship movement
		Offset -= DeltaMove;

		// Wrap around bounding box to recycle motes seamlessly
		if (Offset.X > SpaceDustBoxRadius) Offset.X -= BoxSize;
		else if (Offset.X < -SpaceDustBoxRadius) Offset.X += BoxSize;

		if (Offset.Y > SpaceDustBoxRadius) Offset.Y -= BoxSize;
		else if (Offset.Y < -SpaceDustBoxRadius) Offset.Y += BoxSize;

		if (Offset.Z > SpaceDustBoxRadius) Offset.Z -= BoxSize;
		else if (Offset.Z < -SpaceDustBoxRadius) Offset.Z += BoxSize;

		SpaceDustComponent->UpdateInstanceTransform(i, FTransform(FRotator::ZeroRotator, Offset, MoteScale), false, false);
	}

	SpaceDustComponent->MarkRenderStateDirty();
}

void ASpaceShip::Input_MouseX(float Value)
{
	if (FMath::Abs(Value) > 0.001f && CameraBoom)
	{
		CameraOrbitRotation.Yaw = FMath::Fmod(CameraOrbitRotation.Yaw + (Value * CameraMouseSensitivity), 360.0f);
		CameraBoom->SetRelativeRotation(CameraOrbitRotation);
	}
}

void ASpaceShip::Input_MouseY(float Value)
{
	if (FMath::Abs(Value) > 0.001f && CameraBoom)
	{
		const float InvertFactor = bInvertMouseY ? 1.0f : -1.0f;
		CameraOrbitRotation.Pitch = FMath::Clamp(CameraOrbitRotation.Pitch + (Value * CameraMouseSensitivity * InvertFactor), -80.0f, 80.0f);
		CameraBoom->SetRelativeRotation(CameraOrbitRotation);
	}
}

void ASpaceShip::ResetCameraView()
{
	CameraOrbitRotation = FRotator(-12.0f, 0.0f, 0.0f);
	if (CameraBoom)
	{
		CameraBoom->SetRelativeRotation(CameraOrbitRotation);
	}
}

FVector ASpaceShip::GetNormalizedGimbalDeflection() const
{
	if (MaxNozzleGimbalAngle <= 0.001f)
	{
		return FVector::ZeroVector;
	}

	return FVector(
		0.0f,
		FMath::Clamp(CurrentGimbalDeflection.Pitch / MaxNozzleGimbalAngle, -1.0f, 1.0f),
		FMath::Clamp(CurrentGimbalDeflection.Yaw / MaxNozzleGimbalAngle, -1.0f, 1.0f)
	);
}

void ASpaceShip::InitializeNozzleConfigs()
{
	// Auto-populate the 3 active rear nozzles and 2 deferred lower ventral nozzles if array is empty
	if (NozzleConfigs.Num() == 0)
	{
		FGimbalNozzleConfig MainConfig;
		MainConfig.Group = ENozzleGimbalGroup::RearMain;
		MainConfig.ComponentName = TEXT("Rear_Main_Nozzel");
		MainConfig.bActiveGimbal = true;
		MainConfig.MaxDeflectionAngle = MaxNozzleGimbalAngle;
		MainConfig.ExhaustOffset = FVector(-1200.0f, 0.0f, 0.0f);
		NozzleConfigs.Add(MainConfig);

		FGimbalNozzleConfig LeftConfig;
		LeftConfig.Group = ENozzleGimbalGroup::RearLeft;
		LeftConfig.ComponentName = TEXT("Left_rear_Nozzel");
		LeftConfig.bActiveGimbal = true;
		LeftConfig.MaxDeflectionAngle = MaxNozzleGimbalAngle;
		LeftConfig.ExhaustOffset = FVector(-1500.0f, 0.0f, 0.0f);
		NozzleConfigs.Add(LeftConfig);

		FGimbalNozzleConfig RightConfig;
		RightConfig.Group = ENozzleGimbalGroup::RearRight;
		RightConfig.ComponentName = TEXT("Right_rear_Nozzel");
		RightConfig.bActiveGimbal = true;
		RightConfig.MaxDeflectionAngle = MaxNozzleGimbalAngle;
		RightConfig.ExhaustOffset = FVector(-1500.0f, 0.0f, 0.0f);
		NozzleConfigs.Add(RightConfig);

		// Deferred lower ventral nozzles (registered with bActiveGimbal = false for milestone M2)
		FGimbalNozzleConfig LowerLeftConfig;
		LowerLeftConfig.Group = ENozzleGimbalGroup::VentralLower;
		LowerLeftConfig.ComponentName = TEXT("Lower_Left_Nozzel");
		LowerLeftConfig.bActiveGimbal = false;
		LowerLeftConfig.MaxDeflectionAngle = MaxNozzleGimbalAngle;
		LowerLeftConfig.ExhaustOffset = FVector(-720.0f, 0.0f, 0.0f);
		NozzleConfigs.Add(LowerLeftConfig);

		FGimbalNozzleConfig LowerRightConfig;
		LowerRightConfig.Group = ENozzleGimbalGroup::VentralLower;
		LowerRightConfig.ComponentName = TEXT("Lower_Right_Nozzel");
		LowerRightConfig.bActiveGimbal = false;
		LowerRightConfig.MaxDeflectionAngle = MaxNozzleGimbalAngle;
		LowerRightConfig.ExhaustOffset = FVector(-720.0f, 0.0f, 0.0f);
		NozzleConfigs.Add(LowerRightConfig);
	}

	TArray<USceneComponent*> AllSceneComps;
	GetComponents<USceneComponent>(AllSceneComps);

	for (FGimbalNozzleConfig& Config : NozzleConfigs)
	{
		if (!Config.NozzleComponent)
		{
			const FString TargetName = Config.ComponentName.ToString();
			for (USceneComponent* Comp : AllSceneComps)
			{
				if (!Comp || Comp == RootComponent) continue;

				const FString CompName = Comp->GetName();
				UStaticMeshComponent* SMC = Cast<UStaticMeshComponent>(Comp);
				const FString MeshName = (SMC && SMC->GetStaticMesh()) ? SMC->GetStaticMesh()->GetName() : TEXT("");

				const bool bMatchesName = CompName.Contains(TargetName, ESearchCase::IgnoreCase) ||
					MeshName.Contains(TargetName, ESearchCase::IgnoreCase);

				const bool bFuzzyLeft = TargetName.Contains(TEXT("Left")) && CompName.Contains(TEXT("left"), ESearchCase::IgnoreCase) && !CompName.Contains(TEXT("Lower"), ESearchCase::IgnoreCase) && (CompName.Contains(TEXT("Nozzel"), ESearchCase::IgnoreCase) || MeshName.Contains(TEXT("Nozzel"), ESearchCase::IgnoreCase));
				const bool bFuzzyRight = TargetName.Contains(TEXT("Right")) && CompName.Contains(TEXT("right"), ESearchCase::IgnoreCase) && !CompName.Contains(TEXT("Lower"), ESearchCase::IgnoreCase) && (CompName.Contains(TEXT("Nozzel"), ESearchCase::IgnoreCase) || MeshName.Contains(TEXT("Nozzel"), ESearchCase::IgnoreCase));
				const bool bFuzzyMain = TargetName.Contains(TEXT("Main")) && (CompName.Contains(TEXT("Nozzel"), ESearchCase::IgnoreCase) || MeshName.Contains(TEXT("Nozzel"), ESearchCase::IgnoreCase)) && !CompName.Contains(TEXT("left"), ESearchCase::IgnoreCase) && !CompName.Contains(TEXT("right"), ESearchCase::IgnoreCase);

				if (bMatchesName || bFuzzyLeft || bFuzzyRight || bFuzzyMain)
				{
					Config.NozzleComponent = Comp;
					Config.BaseRestLocation = Comp->GetRelativeLocation();
					Config.BaseRestRotation = Comp->GetRelativeRotation();

					// If PivotOffset not explicitly set, auto-derive from StaticMesh bounding box center
					if (Config.PivotOffset.IsNearlyZero() && SMC && SMC->GetStaticMesh())
					{
						Config.PivotOffset = SMC->GetStaticMesh()->GetBounds().Origin;
					}
					break;
				}
			}
		}
		else
		{
			Config.BaseRestLocation = Config.NozzleComponent->GetRelativeLocation();
			Config.BaseRestRotation = Config.NozzleComponent->GetRelativeRotation();

			if (Config.PivotOffset.IsNearlyZero())
			{
				if (UStaticMeshComponent* SMC = Cast<UStaticMeshComponent>(Config.NozzleComponent))
				{
					if (SMC->GetStaticMesh())
					{
						Config.PivotOffset = SMC->GetStaticMesh()->GetBounds().Origin;
					}
				}
			}
		}
	}
}

void ASpaceShip::UpdateThrustVectoring(float DeltaSeconds, const FVector& CommandedRotation, FVector& OutLaggedRotation)
{
	// CommandedRotation: X = Roll, Y = Pitch, Z = Yaw
	// Opposite Causality Law:
	// Pitch Up (Down Arrow key, CommandedRotation.Y > 0, Nose Up):
	//   Nozzle directs exhaust DOWNWARD (+Pitch rotation tilts exhaust toward -Z).
	// Pitch Down (Up Arrow key, CommandedRotation.Y < 0, Nose Down):
	//   Nozzle directs exhaust UPWARD (-Pitch rotation tilts exhaust toward +Z).
	float TargetPitch = CommandedRotation.Y * MaxNozzleGimbalAngle;
	if (bInvertNozzlePitch)
	{
		TargetPitch = -TargetPitch;
	}

	// Yaw Left (CommandedRotation.Z < 0, Turn Left): Nozzle directs exhaust RIGHT (-Yaw rotation tilts -X exhaust toward +Y)
	// Yaw Right (CommandedRotation.Z > 0, Turn Right): Nozzle directs exhaust LEFT (+Yaw rotation tilts -X exhaust toward -Y)
	float TargetYaw = CommandedRotation.Z * MaxNozzleGimbalAngle;
	if (bInvertNozzleYaw)
	{
		TargetYaw = -TargetYaw;
	}

	// Conical vector limit: Clamp combined Pitch + Yaw within 25-degree cone
	const float DeflectionMag = FMath::Sqrt(TargetPitch * TargetPitch + TargetYaw * TargetYaw);
	if (DeflectionMag > MaxNozzleGimbalAngle && DeflectionMag > 0.001f)
	{
		const float Scale = MaxNozzleGimbalAngle / DeflectionMag;
		TargetPitch *= Scale;
		TargetYaw *= Scale;
	}

	TargetGimbalDeflection = FRotator(TargetPitch, TargetYaw, 0.0f);

	// Phase 1: Smooth mechanical servo actuation (RInterpTo)
	CurrentGimbalDeflection = FMath::RInterpTo(CurrentGimbalDeflection, TargetGimbalDeflection, DeltaSeconds, NozzleGimbalInterpSpeed);

	// Apply rotation to active nozzles in-place around their mechanical gimbal center (PivotOffset)
	for (FGimbalNozzleConfig& Config : NozzleConfigs)
	{
		if (Config.bActiveGimbal && Config.NozzleComponent)
		{
			Config.CurrentDeflection = CurrentGimbalDeflection;

			// In-place rotation around the mesh's mechanical gimbal pivot:
			// Let P = PivotOffset (geometric center of nozzle in mesh space)
			// Shifting relative location by P - R(P) guarantees the pivot point stays completely stationary!
			const FVector P = Config.PivotOffset;
			const FVector RotatedP = CurrentGimbalDeflection.RotateVector(P);
			const FVector NewRelativeLocation = Config.BaseRestLocation + P - RotatedP;
			const FRotator NewRelativeRotation = Config.BaseRestRotation + CurrentGimbalDeflection;

			Config.NozzleComponent->SetRelativeLocationAndRotation(NewRelativeLocation, NewRelativeRotation);
		}
	}

	// Phase 2: Delayed Rotational Inertia
	// Scale applied angular torque by the current normalized deflection of the nozzles
	OutLaggedRotation = CommandedRotation;

	if (!FMath::IsNearlyZero(CommandedRotation.Z, 0.01f) && MaxNozzleGimbalAngle > 0.1f)
	{
		const float YawDeflectionRatio = FMath::Clamp(FMath::Abs(CurrentGimbalDeflection.Yaw) / MaxNozzleGimbalAngle, 0.0f, 1.0f);
		// Baseline 10% authority ramping to 100% as nozzles reach full deflection (~0.18s)
		const float LagFactor = FMath::Lerp(0.10f, 1.0f, YawDeflectionRatio);
		OutLaggedRotation.Z *= LagFactor;
	}

	if (!FMath::IsNearlyZero(CommandedRotation.Y, 0.01f) && MaxNozzleGimbalAngle > 0.1f)
	{
		const float PitchDeflectionRatio = FMath::Clamp(FMath::Abs(CurrentGimbalDeflection.Pitch) / MaxNozzleGimbalAngle, 0.0f, 1.0f);
		const float LagFactor = FMath::Lerp(0.10f, 1.0f, PitchDeflectionRatio);
		OutLaggedRotation.Y *= LagFactor;
	}
}

void ASpaceShip::InitializeVFX()
{
	if (!ThrustBeamNiagaraSystem)
	{
		ThrustBeamNiagaraSystem = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Spacifly/VFX/NS_Spaceship_ThrustTrail.NS_Spaceship_ThrustTrail"));
		if (!ThrustBeamNiagaraSystem)
		{
			ThrustBeamNiagaraSystem = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Variant_Platforming/VFX/NS_Jump_Trail.NS_Jump_Trail"));
		}
	}

	if (!WingRibbonNiagaraSystem)
	{
		WingRibbonNiagaraSystem = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Spacifly/VFX/NS_Spaceship_WingRibbon.NS_Spaceship_WingRibbon"));
		if (!WingRibbonNiagaraSystem)
		{
			WingRibbonNiagaraSystem = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Variant_Platforming/VFX/NS_Jump_Trail.NS_Jump_Trail"));
		}
	}

	// Spawn and attach beam ribbon emitters to the 3 active nozzles
	for (FGimbalNozzleConfig& Config : NozzleConfigs)
	{
		if (!Config.bActiveGimbal || !Config.NozzleComponent)
		{
			continue;
		}

		if (ThrustBeamNiagaraSystem)
		{
			const FVector BeamSpawnOffset = Config.PivotOffset + Config.ExhaustOffset;
			UNiagaraComponent* BeamComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
				ThrustBeamNiagaraSystem,
				Config.NozzleComponent,
				NAME_None,
				BeamSpawnOffset,
				FRotator(0.0f, 180.0f, 0.0f), // Orient backward along exhaust vector
				EAttachLocation::KeepRelativeOffset,
				false
			);

			if (BeamComp)
			{
				BeamComp->SetAutoActivate(true);
				BeamComp->Activate(true);

				// Radiant Lavender HDR color
				const FLinearColor LavenderColor = FLinearColor(0.85f, 0.35f, 1.0f, 1.0f) * 35.0f;
				BeamComp->SetColorParameter(TEXT("User.Color"), LavenderColor);
				BeamComp->SetColorParameter(TEXT("Color"), LavenderColor);
				BeamComp->SetVariableLinearColor(TEXT("User.Color"), LavenderColor);
				BeamComp->SetVariableLinearColor(TEXT("Color"), LavenderColor);

				if (Config.Group == ENozzleGimbalGroup::RearMain)
				{
					MainBeamVFX = BeamComp;
					MainBeamVFX->SetRelativeScale3D(FVector(MainNozzleTrailScale, MainNozzleTrailScale, MainNozzleTrailScale));
				}
				else if (Config.Group == ENozzleGimbalGroup::RearLeft)
				{
					LeftBeamVFX = BeamComp;
					LeftBeamVFX->SetRelativeScale3D(FVector(SideNozzleTrailScale, SideNozzleTrailScale, SideNozzleTrailScale));
				}
				else if (Config.Group == ENozzleGimbalGroup::RearRight)
				{
					RightBeamVFX = BeamComp;
					RightBeamVFX->SetRelativeScale3D(FVector(SideNozzleTrailScale, SideNozzleTrailScale, SideNozzleTrailScale));
				}
			}
		}
	}

	// Spawn wing trailing edge ribbons
	if (WingRibbonNiagaraSystem && ShipMeshComponent)
	{
		const TArray<FVector> WingOffsets = {
			FVector(-6500.0f, -4500.0f, 2350.0f), // Left wing upper trailing edge
			FVector(-6500.0f, -4500.0f, 2150.0f), // Left wing lower trailing edge
			FVector(-6500.0f,  4500.0f, 2350.0f), // Right wing upper trailing edge
			FVector(-6500.0f,  4500.0f, 2150.0f)  // Right wing lower trailing edge
		};

		for (const FVector& Offset : WingOffsets)
		{
			UNiagaraComponent* RibbonComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
				WingRibbonNiagaraSystem,
				ShipMeshComponent,
				NAME_None,
				Offset,
				FRotator(0.0f, 180.0f, 0.0f),
				EAttachLocation::KeepRelativeOffset,
				false
			);

			if (RibbonComp)
			{
				RibbonComp->SetAutoActivate(true);
				RibbonComp->Activate(true);
				RibbonComp->SetRelativeScale3D(FVector(WingRibbonTrailScale, WingRibbonTrailScale, WingRibbonTrailScale));

				const FLinearColor LavenderRibbon = FLinearColor(0.7f, 0.25f, 1.0f, 0.9f) * 20.0f;
				RibbonComp->SetColorParameter(TEXT("User.Color"), LavenderRibbon);
				RibbonComp->SetColorParameter(TEXT("Color"), LavenderRibbon);
				RibbonComp->SetVariableLinearColor(TEXT("User.Color"), LavenderRibbon);
				RibbonComp->SetVariableLinearColor(TEXT("Color"), LavenderRibbon);
				WingRibbonVFX.Add(RibbonComp);
			}
		}
	}
}

void ASpaceShip::UpdateVFX(float DeltaSeconds, float Throttle)
{
	const float TargetIntensity = FMath::Max(0.35f, Throttle); // Idle minimum glow of 35%
	const float ThrottlePuff = FMath::Lerp(0.85f, 1.35f, Throttle); // Dynamic scale puff on throttle

	const FLinearColor LavenderMain = FLinearColor(0.85f, 0.35f, 1.0f, 1.0f) * (45.0f * TargetIntensity);
	const FLinearColor LavenderWing = FLinearColor(0.7f, 0.25f, 1.0f, 0.9f) * (25.0f * TargetIntensity);

	if (MainBeamVFX && MainBeamVFX->IsActive())
	{
		MainBeamVFX->SetVariableLinearColor(TEXT("User.Color"), LavenderMain);
		MainBeamVFX->SetVariableLinearColor(TEXT("Color"), LavenderMain);
		MainBeamVFX->SetRelativeScale3D(FVector(MainNozzleTrailScale * ThrottlePuff, MainNozzleTrailScale, MainNozzleTrailScale));
	}
	if (LeftBeamVFX && LeftBeamVFX->IsActive())
	{
		LeftBeamVFX->SetVariableLinearColor(TEXT("User.Color"), LavenderMain);
		LeftBeamVFX->SetVariableLinearColor(TEXT("Color"), LavenderMain);
		LeftBeamVFX->SetRelativeScale3D(FVector(SideNozzleTrailScale * ThrottlePuff, SideNozzleTrailScale, SideNozzleTrailScale));
	}
	if (RightBeamVFX && RightBeamVFX->IsActive())
	{
		RightBeamVFX->SetVariableLinearColor(TEXT("User.Color"), LavenderMain);
		RightBeamVFX->SetVariableLinearColor(TEXT("Color"), LavenderMain);
		RightBeamVFX->SetRelativeScale3D(FVector(SideNozzleTrailScale * ThrottlePuff, SideNozzleTrailScale, SideNozzleTrailScale));
	}

	for (UNiagaraComponent* Ribbon : WingRibbonVFX)
	{
		if (Ribbon && Ribbon->IsActive())
		{
			Ribbon->SetVariableLinearColor(TEXT("User.Color"), LavenderWing);
			Ribbon->SetVariableLinearColor(TEXT("Color"), LavenderWing);
			Ribbon->SetRelativeScale3D(FVector(WingRibbonTrailScale * ThrottlePuff, WingRibbonTrailScale, WingRibbonTrailScale));
		}
	}
}
