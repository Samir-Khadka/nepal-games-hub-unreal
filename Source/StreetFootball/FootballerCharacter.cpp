// Footballer implementation.
#include "FootballerCharacter.h"
#include "BallActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/StaticMeshComponent.h"

AFootballerCharacter::AFootballerCharacter()
	: TeamIndex(0)
	, ShirtNumber(1)
	, Pace(50)
	, Shooting(50)
	, Passing(50)
	, Dribbling(50)
	, Defending(50)
	, Goalkeeping(50)
	, Stamina(100.0f)
	, bIsSprinting(false)
	, bHasBall(false)
	, CurrentRole(TEXT("MF"))
	, Ball(nullptr)
{
	PrimaryActorTick.bCanEverTick = true;

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());

	UpdateMovementSpeed();
}

void AFootballerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsSprinting)
	{
		Stamina = FMath::Max(0.0f, Stamina - 8.0f * DeltaTime);
		if (Stamina <= 0.0f)
		{
			SetSprinting(false);
		}
	}
	else
	{
		Stamina = FMath::Min(100.0f, Stamina + 4.0f * DeltaTime);
	}
}

void AFootballerCharacter::UpdateMovementSpeed()
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		// Base walk speed scales with Pace (50 pace -> 600 cm/s).
		const float BaseSpeed = 300.0f + static_cast<float>(Pace) * 6.0f;
		Movement->MaxWalkSpeed = bIsSprinting ? BaseSpeed * 1.35f : BaseSpeed;
	}
}

void AFootballerCharacter::SetSprinting(bool bNewSprinting)
{
	// Cannot sprint on empty stamina.
	if (bNewSprinting && Stamina <= 0.0f)
	{
		return;
	}

	bIsSprinting = bNewSprinting;
	UpdateMovementSpeed();
}

bool AFootballerCharacter::HasBall() const
{
	return bHasBall;
}

void AFootballerCharacter::SetHasBall(bool bNewHasBall)
{
	bHasBall = bNewHasBall;
}

void AFootballerCharacter::PassBall(FVector Direction)
{
	if (!bHasBall || !Ball)
	{
		return;
	}

	// A short ground pass: moderate power, no upward lift.
	const FVector FlatDirection = FVector(Direction.X, Direction.Y, 0.0f).GetSafeNormal();
	Ball->Kick(FlatDirection, 700.0f);
	bHasBall = false;
}

void AFootballerCharacter::ThroughBall(FVector Direction)
{
	if (!bHasBall || !Ball)
	{
		return;
	}

	// A longer, faster pass played into space ahead.
	const FVector FlatDirection = FVector(Direction.X, Direction.Y, 0.0f).GetSafeNormal();
	Ball->Kick(FlatDirection, 1100.0f);
	bHasBall = false;
}

void AFootballerCharacter::ShootBall(FVector Direction, float Power)
{
	if (!bHasBall || !Ball)
	{
		return;
	}

	// A shot: strong power with a little upward lift.
	const float ClampedPower = FMath::Clamp(Power, 200.0f, 2500.0f);
	FVector ShotDirection = FVector(Direction.X, Direction.Y, 0.15f).GetSafeNormal();
	Ball->Kick(ShotDirection, ClampedPower);
	bHasBall = false;
}

void AFootballerCharacter::Tackle()
{
	if (bHasBall || !Ball)
	{
		return;
	}

	// A tackle is a short lunge toward the ball; the ball itself is only
	// won when the character gets close enough for match logic to award
	// possession (handled by the game mode / AI in later work).
	const FVector ToBall = (Ball->GetActorLocation() - GetActorLocation()).GetSafeNormal();
	LaunchCharacter(FVector(ToBall.X, ToBall.Y, 0.0f) * 500.0f, false, false);
}
