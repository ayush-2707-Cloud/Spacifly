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

ASpaceShip::ASpaceShip()
{
	PrimaryActorTick.bCanEverTick = true;

	// 1. Root mesh: 6-DOF Newtonian body
	ShipMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShipMeshComponent"));
	SetRootComponent(ShipMeshComponent);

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

	ShipMeshComponent->SetSimulatePhysics(true);
	ShipMeshComponent->SetEnableGravity(false);
	ShipMeshComponent->SetLinearDamping(0.0f);
	ShipMeshComponent->SetAngularDamping(0.0f);
	ShipMeshComponent->SetMassOverrideInKg(NAME_None, 5000.0f, true);
	ShipMeshComponent->SetUseCCD(true);
	ShipMeshComponent->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);

	// 2. Propulsion and Flight Assist components
	PropulsionComponent = CreateDefaultSubobject<UShipPropulsionComponent>(TEXT("PropulsionComponent"));
	FlightAssistComponent = CreateDefaultSubobject<UFlightAssistComponent>(TEXT("FlightAssistComponent"));

	// 3. Camera Setup: Jitter-free chase camera (no spring-arm lag, collision probe disabled to prevent ground clipping)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(ShipMeshComponent);
	CameraBoom->TargetArmLength = 1000.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 250.0f);
	CameraBoom->SetRelativeRotation(FRotator(-12.0f, 0.0f, 0.0f));
	CameraBoom->bDoCollisionTest = false; // Prevents camera from collapsing into hull or terrain
	CameraBoom->bEnableCameraLag = false;
	CameraBoom->bEnableCameraRotationLag = false;
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bInheritPitch = true;
	CameraBoom->bInheritYaw = true;
	CameraBoom->bInheritRoll = true;

	ChaseCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ChaseCamera"));
	ChaseCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	ChaseCamera->bUsePawnControlRotation = false;

	CockpitCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("CockpitCamera"));
	CockpitCamera->SetupAttachment(ShipMeshComponent);
	CockpitCamera->SetRelativeLocation(FVector(160.0f, 0.0f, 40.0f));
	CockpitCamera->bUsePawnControlRotation = false;
	CockpitCamera->SetActive(false);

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
		ShipMeshComponent->WakeAllRigidBodies();

		// Ensure ship spawns in open air floating above ground, not embedded in floor
		const FVector CurrentLoc = GetActorLocation();
		if (CurrentLoc.Z < 400.0f)
		{
			SetActorLocation(FVector(CurrentLoc.X, CurrentLoc.Y, 600.0f), false, nullptr, ETeleportType::TeleportPhysics);
		}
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

	// Add Enhanced Input Mapping Context to local player if provided
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}

	InitializeSpaceDust();
	PreviousShipLocation = GetActorLocation();
}

void ASpaceShip::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateSpaceDust(DeltaSeconds);

	// Direct hardware keyboard/mouse polling (guarantees immediate flight control without requiring input asset setup)
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		FVector Translation = FVector::ZeroVector;
		if (PC->IsInputKeyDown(EKeys::W)) Translation.X += 1.0f;
		if (PC->IsInputKeyDown(EKeys::S)) Translation.X -= 1.0f;
		if (PC->IsInputKeyDown(EKeys::D)) Translation.Y += 1.0f;
		if (PC->IsInputKeyDown(EKeys::A)) Translation.Y -= 1.0f;
		if (PC->IsInputKeyDown(EKeys::SpaceBar)) Translation.Z += 1.0f;
		if (PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::C)) Translation.Z -= 1.0f;

		FVector Rotation = FVector::ZeroVector;

		// Mouse pitch/yaw
		float MouseX = 0.0f, MouseY = 0.0f;
		PC->GetInputMouseDelta(MouseX, MouseY);
		if (FMath::Abs(MouseX) > 0.001f || FMath::Abs(MouseY) > 0.001f)
		{
			Rotation.Z += FMath::Clamp(MouseX * 0.15f, -1.0f, 1.0f); // Yaw
			Rotation.Y -= FMath::Clamp(MouseY * 0.15f, -1.0f, 1.0f); // Pitch
		}

		// Arrow key fallback for pitch/yaw
		if (PC->IsInputKeyDown(EKeys::Up)) Rotation.Y -= 1.0f;
		if (PC->IsInputKeyDown(EKeys::Down)) Rotation.Y += 1.0f;
		if (PC->IsInputKeyDown(EKeys::Right)) Rotation.Z += 1.0f;
		if (PC->IsInputKeyDown(EKeys::Left)) Rotation.Z -= 1.0f;

		// Roll keys (Q / E)
		if (PC->IsInputKeyDown(EKeys::E)) Rotation.X += 1.0f;
		if (PC->IsInputKeyDown(EKeys::Q)) Rotation.X -= 1.0f;

		if (FlightAssistComponent)
		{
			FlightAssistComponent->SetRawLinearInput(Translation);
			FlightAssistComponent->SetRawAngularInput(Rotation);
		}
	}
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

	// 2. Direct Hardware Key Bindings (guarantees toggles work immediately without needing InputSettings)
	PlayerInputComponent->BindKey(EKeys::F, IE_Pressed, this, &ASpaceShip::Input_ToggleFlightAssist);
	PlayerInputComponent->BindKey(EKeys::B, IE_Pressed, this, &ASpaceShip::Input_ToggleLinearAssist);
	PlayerInputComponent->BindKey(EKeys::X, IE_Pressed, this, &ASpaceShip::Input_BrakeStarted);
	PlayerInputComponent->BindKey(EKeys::X, IE_Released, this, &ASpaceShip::Input_BrakeCompleted);
	PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &ASpaceShip::Input_ToggleRCS);
	PlayerInputComponent->BindKey(EKeys::V, IE_Pressed, this, &ASpaceShip::ToggleCameraView);

	// 3. Fallback Legacy Axis/Action mappings
	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ASpaceShip::KB_Forward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ASpaceShip::KB_Right);
	PlayerInputComponent->BindAxis(TEXT("MoveUp"), this, &ASpaceShip::KB_Up);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &ASpaceShip::KB_Yaw);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &ASpaceShip::KB_Pitch);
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

void ASpaceShip::UpdateRawInputs()
{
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
	return FlightAssistComponent ? FlightAssistComponent->GetSpeedMps() : 0.0f;
}

FVector ASpaceShip::GetLinearVelocityMps() const
{
	return FlightAssistComponent ? FlightAssistComponent->GetLocalLinearVelocityMps() : FVector::ZeroVector;
}

FVector ASpaceShip::GetAngularVelocityDeg() const
{
	return FlightAssistComponent ? FlightAssistComponent->GetLocalAngularVelocityDeg() : FVector::ZeroVector;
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
