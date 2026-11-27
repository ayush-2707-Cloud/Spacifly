// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ship/SpaceShip.h"
#include "Ship/ShipPropulsionComponent.h"
#include "Ship/FlightAssistComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"

ASpaceShip::ASpaceShip()
{
	PrimaryActorTick.bCanEverTick = true;

	// 1. Root mesh: 6-DOF Newtonian body
	ShipMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShipMeshComponent"));
	SetRootComponent(ShipMeshComponent);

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

	// 3. Camera Setup: Jitter-free chase camera (no spring-arm lag) + cockpit view
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(ShipMeshComponent);
	CameraBoom->TargetArmLength = 1200.0f;
	CameraBoom->SetRelativeRotation(FRotator(-10.0f, 0.0f, 0.0f));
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
	CockpitCamera->SetRelativeLocation(FVector(150.0f, 0.0f, 60.0f));
	CockpitCamera->bUsePawnControlRotation = false;
	CockpitCamera->SetActive(false);
}

void ASpaceShip::BeginPlay()
{
	Super::BeginPlay();

	// Add Enhanced Input Mapping Context to local player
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

	// 2. Direct Fallback Input Axis/Action mappings (works with standard UE input keys)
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
