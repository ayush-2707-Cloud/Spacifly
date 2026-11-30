// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ship/SpaciflyFlightHUD.h"
#include "Ship/SpaceShip.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"

ASpaciflyFlightHUD::ASpaciflyFlightHUD()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ASpaciflyFlightHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	ASpaceShip* Ship = Cast<ASpaceShip>(GetOwningPawn());
	if (!Ship)
	{
		return;
	}

	float CurrentY = 40.0f;
	const float LeftMargin = 50.0f;

	// Header
	FCanvasTextItem HeaderItem(FVector2D(LeftMargin, CurrentY), FText::FromString(TEXT("--- SPACIFLY CHAOS FLIGHT TELEMETRY ---")), GEngine->GetMediumFont(), FLinearColor::White);
	HeaderItem.Scale = FVector2D(TextScale * 1.1f, TextScale * 1.1f);
	Canvas->DrawItem(HeaderItem);
	CurrentY += 35.0f;

	// FPS
	const float DeltaSeconds = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.0f;
	const float FPS = (DeltaSeconds > 0.0f) ? (1.0f / DeltaSeconds) : 0.0f;
	DrawTelemetryRow(CurrentY, TEXT("ENGINE FPS:"), FString::Printf(TEXT("%.1f FPS (%.2f ms)"), FPS, DeltaSeconds * 1000.0f), (FPS >= 55.0f) ? FLinearColor::Green : FLinearColor::Yellow);

	// Velocity
	const FVector LocalVelMps = Ship->GetLinearVelocityMps();
	const float SpeedMps = Ship->GetSpeedMps();
	DrawTelemetryRow(CurrentY, TEXT("TOTAL SPEED:"), FString::Printf(TEXT("%.2f m/s"), SpeedMps), FLinearColor(0.0f, 1.0f, 1.0f));
	DrawTelemetryRow(CurrentY, TEXT("LOCAL VELOCITY:"), FString::Printf(TEXT("Fwd: %+.1f m/s | Right: %+.1f m/s | Up: %+.1f m/s"), LocalVelMps.X, LocalVelMps.Y, LocalVelMps.Z), FLinearColor::White);

	// Angular Rates
	const FVector AngularDeg = Ship->GetAngularVelocityDeg();
	DrawTelemetryRow(CurrentY, TEXT("ROTATION RATES:"), FString::Printf(TEXT("Roll: %+.1f deg/s | Pitch: %+.1f deg/s | Yaw: %+.1f deg/s"), AngularDeg.X, AngularDeg.Y, AngularDeg.Z), FLinearColor::White);

	// Assist Modes
	const bool bAngularAssist = Ship->IsAngularAssistActive();
	DrawTelemetryRow(CurrentY, TEXT("ANGULAR ASSIST [F]:"), bAngularAssist ? TEXT("ACTIVE (STABILIZED)") : TEXT("OFF (NEWTONIAN DRIFT)"), bAngularAssist ? FLinearColor::Green : FLinearColor(1.0f, 0.4f, 0.1f));

	const bool bLinearAssist = Ship->IsLinearAssistActive();
	DrawTelemetryRow(CurrentY, TEXT("LINEAR ASSIST [B]:"), bLinearAssist ? TEXT("ACTIVE (AUTO-BRAKE)") : TEXT("OFF (NEWTONIAN DRIFT)"), bLinearAssist ? FLinearColor::Green : FLinearColor::Gray);

	const bool bBraking = Ship->IsBraking();
	DrawTelemetryRow(CurrentY, TEXT("RETRO BRAKE [X]:"), bBraking ? TEXT("ENGAGED (COUNTER-THRUST)") : TEXT("IDLE"), bBraking ? FLinearColor::Yellow : FLinearColor::Gray);

	const bool bRCS = Ship->IsRCSActive();
	DrawTelemetryRow(CurrentY, TEXT("THRUSTER MODE [R]:"), bRCS ? TEXT("RCS PRECISION (25% POWER)") : TEXT("MAIN PROPULSION (100%)"), bRCS ? FLinearColor(0.2f, 0.8f, 1.0f) : FLinearColor::White);

	const bool bCockpit = Ship->IsCockpitView();
	DrawTelemetryRow(CurrentY, TEXT("CAMERA [V]:"), bCockpit ? TEXT("FIRST-PERSON COCKPIT") : TEXT("EXTERNAL CHASE"), FLinearColor::White);

	// Controls Help
	CurrentY += 20.0f;
	FCanvasTextItem ControlsItem(FVector2D(LeftMargin, CurrentY), FText::FromString(TEXT("CONTROLS: W/S (Throttle), A/D (Strafe), Space/Ctrl (Vertical), Mouse/Arrows (Pitch/Yaw), Q/E (Roll)")), GEngine->GetSmallFont(), FLinearColor(0.7f, 0.7f, 0.7f));
	ControlsItem.Scale = FVector2D(TextScale, TextScale);
	Canvas->DrawItem(ControlsItem);

	// Level Switcher Prompt Banner at top-right
	const float ScreenWidth = Canvas->ClipX;
	const float ButtonWidth = 440.0f;
	const float ButtonHeight = 40.0f;
	const float ButtonX = FMath::Max(100.0f, ScreenWidth - ButtonWidth - 40.0f);
	const float ButtonY = 30.0f;

	FCanvasTileItem ButtonBox(FVector2D(ButtonX, ButtonY), FVector2D(ButtonWidth, ButtonHeight), FLinearColor(0.04f, 0.12f, 0.28f, 0.9f));
	Canvas->DrawItem(ButtonBox);

	FCanvasTextItem SwitchPrompt(
		FVector2D(ButtonX + 15.0f, ButtonY + 10.0f),
		FText::FromString(TEXT("[M] SWITCH LEVEL -> GRAVITY FIELD AREA")),
		GEngine->GetMediumFont(),
		FLinearColor(0.2f, 1.0f, 0.6f)
	);
	SwitchPrompt.Scale = FVector2D(TextScale, TextScale);
	Canvas->DrawItem(SwitchPrompt);
}

void ASpaciflyFlightHUD::DrawTelemetryRow(float& CurrentY, const FString& Label, const FString& Value, const FLinearColor& ValueColor)
{
	const float LeftMargin = 50.0f;
	const float ValueMargin = 270.0f;

	FCanvasTextItem LabelItem(FVector2D(LeftMargin, CurrentY), FText::FromString(Label), GEngine->GetMediumFont(), FLinearColor(0.75f, 0.75f, 0.75f));
	LabelItem.Scale = FVector2D(TextScale, TextScale);
	Canvas->DrawItem(LabelItem);

	FCanvasTextItem ValueItem(FVector2D(ValueMargin, CurrentY), FText::FromString(Value), GEngine->GetMediumFont(), ValueColor);
	ValueItem.Scale = FVector2D(TextScale, TextScale);
	Canvas->DrawItem(ValueItem);

	CurrentY += 26.0f;
}
