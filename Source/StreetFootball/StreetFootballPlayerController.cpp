// Player controller implementation.
#include "StreetFootballPlayerController.h"
#include "FootballerCharacter.h"
#include "BroadcastCameraActor.h"
#include "BallActor.h"
#include "Kismet/GameplayStatics.h"

AStreetFootballPlayerController::AStreetFootballPlayerController()
	: ControlledFootballer(nullptr)
	, BroadcastCamera(nullptr)
	, BallActor(nullptr)
	, ShootChargeTime(0.0f)
	, bShootCharging(false)
{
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

	// Charge time is tracked simply here; a held shot is stronger.
	// The release itself fires the shot at a fixed base power scaled by
	// how long the button was held is left to the HUD/charge UI in future
	// work — the shot below uses a standard power.
	bShootCharging = false;
	ShootChargeTime = 0.0f;
	ControlledFootballer->ShootBall(ControlledFootballer->GetActorForwardVector(), 1200.0f);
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
