// AI controller implementation.
#include "FootballAIController.h"
#include "FootballerCharacter.h"
#include "BallActor.h"
#include "NavigationSystem.h"

AFootballAIController::AFootballAIController()
	: ControlledFootballer(nullptr)
	, FormationPosition(FVector::ZeroVector)
	, BallActor(nullptr)
{
}

void AFootballAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	ControlledFootballer = Cast<AFootballerCharacter>(InPawn);
}

AFootballerCharacter* AFootballAIController::GetFootballer() const
{
	if (ControlledFootballer)
	{
		return ControlledFootballer;
	}

	return Cast<AFootballerCharacter>(GetPawn());
}

void AFootballAIController::HoldFormationPosition()
{
	AFootballerCharacter* Footballer = GetFootballer();
	if (!Footballer)
	{
		return;
	}

	MoveToLocation(FormationPosition, 50.0f);
}

void AFootballAIController::MakeForwardRun()
{
	AFootballerCharacter* Footballer = GetFootballer();
	if (!Footballer)
	{
		return;
	}

	// Run ahead of the current position, toward the opponent's goal.
	// Team 0 attacks +X, team 1 attacks -X.
	const float AttackDirection = (Footballer->TeamIndex == 0) ? 1.0f : -1.0f;
	const FVector RunTarget = Footballer->GetActorLocation() + FVector(AttackDirection * 1200.0f, 0.0f, 0.0f);
	MoveToLocation(RunTarget, 50.0f);
}

void AFootballAIController::PressBallCarrier()
{
	AFootballerCharacter* Footballer = GetFootballer();
	if (!Footballer || !BallActor)
	{
		return;
	}

	MoveToActor(BallActor, 80.0f);
}

void AFootballAIController::MarkOpponent(AFootballerCharacter* Opponent)
{
	if (!Opponent)
	{
		return;
	}

	// Stay goal-side of the opponent: between the opponent and our goal.
	MoveToActor(Opponent, 120.0f);
}

void AFootballAIController::PositionGoalkeeper()
{
	AFootballerCharacter* Footballer = GetFootballer();
	if (!Footballer || !BallActor)
	{
		return;
	}

	// Stand on the line between the ball and the centre of our goal,
	// a short distance in front of the goal line.
	const float GoalX = (Footballer->TeamIndex == 0) ? -5250.0f : 5250.0f;
	const FVector GoalCentre(GoalX, 0.0f, 0.0f);
	const FVector BallLocation = BallActor->GetActorLocation();
	const FVector ToBall = (BallLocation - GoalCentre).GetSafeNormal();
	const FVector KeeperSpot = GoalCentre + ToBall * 150.0f;
	MoveToLocation(FVector(KeeperSpot.X, KeeperSpot.Y, Footballer->GetActorLocation().Z), 30.0f);
}

void AFootballAIController::DiveForSave(FVector BallDirection)
{
	AFootballerCharacter* Footballer = GetFootballer();
	if (!Footballer)
	{
		return;
	}

	// Dive sideways in the direction the ball is travelling.
	const FVector DiveDirection = FVector(0.0f, BallDirection.Y, 0.35f).GetSafeNormal();
	Footballer->LaunchCharacter(DiveDirection * 900.0f, false, false);
}
