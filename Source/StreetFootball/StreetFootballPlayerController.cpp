// Player controller implementation.
#include "StreetFootballPlayerController.h"
#include "FootballerCharacter.h"
#include "BroadcastCameraActor.h"
#include "BallActor.h"
#include "Kismet/GameplayStatics.h"

// Shot charging: how long a full hold takes, and the power range it
// maps to. A tap fires at ~600, a full 1.5 s hold at ~2400. ShootBall
// clamps the result to 200..2500, so every charged shot stays inside
// its range.
static constexpr float ShotChargeMaxTime = 1.5f;
static constexpr float ShotChargeMinPower = 600.0f;
static constexpr float ShotChargeMaxPower = 2400.0f;

AStreetFootballPlayerController::AStreetFootballPlayerController()
	: ControlledFootballer(nullptr)
	, BroadcastCamera(nullptr)
	, BallActor(nullptr)
	, ShootChargeTime(0.0f)
	, bShootCharging(false)
{
	// Tick is needed to accumulate the shot charge while the Shoot
	// button is held.
	PrimaryActorTick.bCanEverTick = true;
}

void AStreetFootballPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// Find the ball in the level so switching can measure distance to it.
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ABallActor::StaticClass(), FoundActors);
	if (FoundActors.Num() > 0)
	{
		BallActor = Cast<ABallActor>(FoundActors[0]);
	}

	if (BroadcastCamera)
	{
		SetViewTargetWithBlend(BroadcastCamera, 1.0f);
	}
}

void AStreetFootballPlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Accumulate the shot charge while the Shoot button is held, up to
	// a full hold. Without this Tick the charge could never grow and
	// every shot would fire at the same power.
	if (bShootCharging)
	{
		ShootChargeTime = FMath::Min(ShootChargeTime + DeltaTime, ShotChargeMaxTime);
	}
}

void AStreetFootballPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!InputComponent)
	{
		return;
	}

	// Action and axis names must match DefaultInput.ini exactly.
	InputComponent->BindAction(TEXT("Pass"), IE_Pressed, this, &AStreetFootballPlayerController::OnPassPressed);
	InputComponent->BindAction(TEXT("ThroughBall"), IE_Pressed, this, &AStreetFootballPlayerController::OnThroughBallPressed);
	InputComponent->BindAction(TEXT("Shoot"), IE_Pressed, this, &AStreetFootballPlayerController::OnShootPressed);
	InputComponent->BindAction(TEXT("Shoot"), IE_Released, this, &AStreetFootballPlayerController::OnShootReleased);
	InputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &AStreetFootballPlayerController::OnSprintPressed);
	InputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &AStreetFootballPlayerController::OnSprintReleased);
	InputComponent->BindAction(TEXT("SwitchTackle"), IE_Pressed, this, &AStreetFootballPlayerController::OnSwitchTacklePressed);
	InputComponent->BindAction(TEXT("Pause"), IE_Pressed, this, &AStreetFootballPlayerController::OnPausePressed);
	InputComponent->BindAction(TEXT("WideView"), IE_Pressed, this, &AStreetFootballPlayerController::OnWideViewPressed);

	InputComponent->BindAxis(TEXT("MoveForward"), this, &AStreetFootballPlayerController::OnMoveForward);
	InputComponent->BindAxis(TEXT("MoveRight"), this, &AStreetFootballPlayerController::OnMoveRight);
}

void AStreetFootballPlayerController::SetControlledFootballer(AFootballerCharacter* NewFootballer)
{
	if (!NewFootballer || NewFootballer == ControlledFootballer)
	{
		return;
	}

	ControlledFootballer = NewFootballer;
	Possess(NewFootballer);
}

void AStreetFootballPlayerController::SwitchToNearestFootballer()
{
	if (TeamFootballers.Num() == 0)
	{
		return;
	}

	// With the ball, switch to the ball carrier; without it, switch to the
	// teammate nearest the ball.
	FVector ReferenceLocation = FVector::ZeroVector;
	if (BallActor)
	{
		ReferenceLocation = BallActor->GetActorLocation();
	}
	else if (ControlledFootballer)
	{
		ReferenceLocation = ControlledFootballer->GetActorLocation();
	}

	AFootballerCharacter* Best = nullptr;
	float BestDistanceSq = FLT_MAX;

	for (AFootballerCharacter* Footballer : TeamFootballers)
	{
		if (!Footballer || Footballer == ControlledFootballer)
		{
			continue;
		}

		const float DistanceSq = FVector::DistSquared(Footballer->GetActorLocation(), ReferenceLocation);
		if (DistanceSq < BestDistanceSq)
		{
			BestDistanceSq = DistanceSq;
			Best = Footballer;
		}
	}

	if (Best)
	{
		SetControlledFootballer(Best);
	}
}

void AStreetFootballPlayerController::OnPassPressed()
{
	if (!ControlledFootballer)
	{
		return;
	}

	ControlledFootballer->PassBall(ControlledFootballer->GetActorForwardVector());
}

void AStreetFootballPlayerController::OnThroughBallPressed()
{
	if (!ControlledFootballer)
	{
		return;
	}

	ControlledFootballer->ThroughBall(ControlledFootballer->GetActorForwardVector());
}

void AStreetFootballPlayerController::OnShootPressed()
{
	bShootCharging = true;
	ShootChargeTime = 0.0f;
}

void AStreetFootballPlayerController::OnShootReleased()
{
	if (!bShootCharging || !ControlledFootballer)
	{
		bShootCharging = false;
		return;
	}

	// Hold-to-charge: a tap is a weak shot (~600), a full 1.5 s hold
	// is a full-power shot (~2400). The charge was accumulated in Tick
	// while the button was held.
	const float ChargeFraction = GetShotChargeFraction();
	const float ShotPower = ShotChargeMinPower + (ShotChargeMaxPower - ShotChargeMinPower) * ChargeFraction;
	bShootCharging = false;
	ShootChargeTime = 0.0f;
	ControlledFootballer->ShootBall(ControlledFootballer->GetActorForwardVector(), ShotPower);
}

float AStreetFootballPlayerController::GetShotChargeFraction() const
{
	return FMath::Clamp(ShootChargeTime / ShotChargeMaxTime, 0.0f, 1.0f);
}

void AStreetFootballPlayerController::OnSprintPressed()
{
	if (ControlledFootballer)
	{
		ControlledFootballer->SetSprinting(true);
	}
}

void AStreetFootballPlayerController::OnSprintReleased()
{
	if (ControlledFootballer)
	{
		ControlledFootballer->SetSprinting(false);
	}
}

void AStreetFootballPlayerController::OnSwitchTacklePressed()
{
	if (!ControlledFootballer)
	{
		return;
	}

	if (ControlledFootballer->HasBall())
	{
		SwitchToNearestFootballer();
	}
	else
	{
		ControlledFootballer->Tackle();
	}
}

void AStreetFootballPlayerController::OnPausePressed()
{
	SetPause(true);
}

void AStreetFootballPlayerController::OnWideViewPressed()
{
	if (BroadcastCamera)
	{
		BroadcastCamera->ToggleWideView();
	}
}

void AStreetFootballPlayerController::OnMoveForward(float Value)
{
	if (!ControlledFootballer || FMath::IsNearlyZero(Value))
	{
		return;
	}

	// Movement is camera-relative on the ground plane: forward is the
	// camera's forward projected onto XY.
	const FRotator CameraRotation = GetControlRotation();
	const FVector Forward = FVector(CameraRotation.Vector().X, CameraRotation.Vector().Y, 0.0f).GetSafeNormal();
	ControlledFootballer->AddMovementInput(Forward, Value);
}

void AStreetFootballPlayerController::OnMoveRight(float Value)
{
	if (!ControlledFootballer || FMath::IsNearlyZero(Value))
	{
		return;
	}

	const FRotator CameraRotation = GetControlRotation();
	const FVector Right = FVector(-CameraRotation.Vector().Y, CameraRotation.Vector().X, 0.0f).GetSafeNormal();
	ControlledFootballer->AddMovementInput(Right, Value);
}
