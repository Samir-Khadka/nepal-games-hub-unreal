// AI controller implementation.
#include "FootballAIController.h"
#include "FootballerCharacter.h"
#include "BallActor.h"
#include "NavigationSystem.h"

// Goal-line X for each team on the 105 m pitch (10500 cm long).
// Team 0 defends -5250, team 1 defends +5250. Keep in step with
// AStreetFootballGameMode and the formation slots in tests/verify_logic.py.
static float GetOwnGoalX(int32 TeamIndex)
{
	return (TeamIndex == 0) ? -5250.0f : 5250.0f;
}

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

void AFootballAIController::HoldDefensiveLine()
{
	AFootballerCharacter* Footballer = GetFootballer();
	if (!Footballer || !BallActor)
	{
		return;
	}

	// The defensive line sits goal-side of the ball, so the back line
	// moves up and drops as a unit instead of each defender chasing
	// the ball on their own. The line never drops deeper than 800 cm
	// in front of our own goal line.
	const float GoalX = GetOwnGoalX(Footballer->TeamIndex);
	const float AttackDirection = (Footballer->TeamIndex == 0) ? 1.0f : -1.0f;
	const float BallX = BallActor->GetActorLocation().X;
	float LineX = BallX - AttackDirection * 1200.0f;
	const float DeepestX = GoalX + AttackDirection * 800.0f;
	LineX = (Footballer->TeamIndex == 0) ? FMath::Max(LineX, DeepestX) : FMath::Min(LineX, DeepestX);

	// Hold the player's lateral (Y) slot in the formation.
	MoveToLocation(FVector(LineX, FormationPosition.Y, Footballer->GetActorLocation().Z), 50.0f);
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
	AFootballerCharacter* Footballer = GetFootballer();
	if (!Footballer || !Opponent)
	{
		return;
	}

	// Stand goal-side of the opponent: on the line from the opponent
	// to our goal, a step (150 cm) toward our goal, so the marker is
	// always between the attacker and the goal — not just next to them.
	const float GoalX = GetOwnGoalX(Footballer->TeamIndex);
	const FVector GoalCentre(GoalX, 0.0f, 0.0f);
	const FVector OpponentLocation = Opponent->GetActorLocation();
	const FVector ToGoal = (GoalCentre - OpponentLocation).GetSafeNormal();
	const FVector MarkSpot = OpponentLocation + ToGoal * 150.0f;
	MoveToLocation(FVector(MarkSpot.X, MarkSpot.Y, Footballer->GetActorLocation().Z), 50.0f);
}

void AFootballAIController::TakeCornerPosition(bool bAttacking)
{
	AFootballerCharacter* Footballer = GetFootballer();
	if (!Footballer || !BallActor)
	{
		return;
	}

	const float AttackDirection = (Footballer->TeamIndex == 0) ? 1.0f : -1.0f;
	const float OpponentGoalX = AttackDirection * 5250.0f;
	const float OwnGoalX = -AttackDirection * 5250.0f;
	const FVector BallLocation = BallActor->GetActorLocation();
	// The corner is taken from the side the ball is on.
	const float CornerSide = (BallLocation.Y >= 0.0f) ? 1.0f : -1.0f;

	FVector Spot = FormationPosition;
	if (bAttacking)
	{
		// Attackers: defenders attack the near post, forwards the far
		// post, midfielders wait on the edge of the box (16.5 m deep).
		if (Footballer->CurrentRole == TEXT("DF"))
		{
			Spot = FVector(OpponentGoalX - AttackDirection * 300.0f, CornerSide * 300.0f, 0.0f);
		}
		else if (Footballer->CurrentRole == TEXT("FW"))
		{
			Spot = FVector(OpponentGoalX - AttackDirection * 400.0f, -CornerSide * 350.0f, 0.0f);
		}
		else
		{
			Spot = FVector(OpponentGoalX - AttackDirection * 1650.0f, 0.0f, 0.0f);
		}
	}
	else
	{
		// Defenders: cover the posts and hold a zonal line on the
		// six-yard box; everyone else drops into the box.
		if (Footballer->CurrentRole == TEXT("DF"))
		{
			Spot = FVector(OwnGoalX + AttackDirection * 300.0f, CornerSide * 250.0f, 0.0f);
		}
		else
		{
			Spot = FVector(OwnGoalX + AttackDirection * 900.0f, FormationPosition.Y * 0.5f, 0.0f);
		}
	}

	MoveToLocation(FVector(Spot.X, Spot.Y, Footballer->GetActorLocation().Z), 50.0f);
}

void AFootballAIController::TakeFreeKickPosition(bool bAttacking)
{
	AFootballerCharacter* Footballer = GetFootballer();
	if (!Footballer || !BallActor)
	{
		return;
	}

	const float AttackDirection = (Footballer->TeamIndex == 0) ? 1.0f : -1.0f;
	const float OpponentGoalX = AttackDirection * 5250.0f;
	const float OwnGoalX = -AttackDirection * 5250.0f;
	const FVector BallLocation = BallActor->GetActorLocation();

	FVector Spot = FormationPosition;
	if (bAttacking)
	{
		// Attackers: forwards wait on the edge of the box for a
		// knock-down, midfielders support just behind the ball,
		// defenders hold their shape.
		if (Footballer->CurrentRole == TEXT("FW"))
		{
			Spot = FVector(OpponentGoalX - AttackDirection * 1800.0f, BallLocation.Y * 0.5f, 0.0f);
		}
		else if (Footballer->CurrentRole == TEXT("MF"))
		{
			Spot = FVector(BallLocation.X + AttackDirection * 600.0f, FormationPosition.Y, 0.0f);
		}
	}
	else
	{
		// Defenders: form a wall between the ball and our goal, 900 cm
		// from the ball; everyone else marks up in the box.
		if (Footballer->CurrentRole == TEXT("DF"))
		{
			const FVector OwnGoalCentre(OwnGoalX, 0.0f, 0.0f);
			const FVector ToOwnGoal = (OwnGoalCentre - BallLocation).GetSafeNormal();
			Spot = BallLocation + ToOwnGoal * 900.0f;
		}
		else
		{
			Spot = FVector(BallLocation.X - AttackDirection * 600.0f, FormationPosition.Y, 0.0f);
		}
	}

	MoveToLocation(FVector(Spot.X, Spot.Y, Footballer->GetActorLocation().Z), 50.0f);
}

void AFootballAIController::PositionGoalkeeper()
{
	AFootballerCharacter* Footballer = GetFootballer();
	if (!Footballer || !BallActor)
	{
		return;
	}

	// Stand on the line between the ball and the centre of our goal.
	// The keeper also tracks the ball across the goal (the spot's Y
	// follows the ball, clamped to the goal mouth) and steps further
	// out when the ball is close, narrowing the angle: 150 cm out on
	// the line, up to 400 cm out when the ball is inside 1500 cm.
	const float GoalX = GetOwnGoalX(Footballer->TeamIndex);
	const FVector GoalCentre(GoalX, 0.0f, 0.0f);
	const FVector BallLocation = BallActor->GetActorLocation();
	const FVector ToBall = (BallLocation - GoalCentre).GetSafeNormal();
	const float DistanceToBall = FVector::Dist(BallLocation, GoalCentre);
	const float StepOut = FMath::Clamp(150.0f + (1500.0f - DistanceToBall) * 0.25f, 150.0f, 400.0f);
	const FVector KeeperSpot = GoalCentre + ToBall * StepOut;
	// Goal mouth is 732 cm wide; keep the keeper inside it.
	const float ClampedY = FMath::Clamp(KeeperSpot.Y, -350.0f, 350.0f);
	MoveToLocation(FVector(KeeperSpot.X, ClampedY, Footballer->GetActorLocation().Z), 30.0f);
}

bool AFootballAIController::ShouldDiveForSave(FVector BallVelocity) const
{
	AFootballerCharacter* Footballer = GetFootballer();
	if (!Footballer || !BallActor)
	{
		return false;
	}

	// Dive only when the ball is actually travelling toward our goal,
	// fast enough to beat a keeper standing still, and close enough
	// to be a real threat.
	const float GoalX = GetOwnGoalX(Footballer->TeamIndex);
	const FVector BallLocation = BallActor->GetActorLocation();
	const float ToGoalX = GoalX - BallLocation.X;

	if (FMath::IsNearlyZero(BallVelocity.X) || FMath::Sign(ToGoalX) != FMath::Sign(BallVelocity.X))
	{
		return false;
	}

	const float SpeedTowardGoal = FMath::Abs(BallVelocity.X);
	return SpeedTowardGoal > 600.0f && FMath::Abs(ToGoalX) < 3000.0f;
}

void AFootballAIController::DiveForSave(FVector BallDirection)
{
	AFootballerCharacter* Footballer = GetFootballer();
	if (!Footballer || !BallActor)
	{
		return;
	}

	// Only dive when the ball is actually coming at our goal; a
	// standing keeper covers a slow or wide ball without diving.
	if (!ShouldDiveForSave(BallActor->GetBallVelocity()))
	{
		return;
	}

	// Dive sideways in the direction the ball is travelling.
	const FVector DiveDirection = FVector(0.0f, BallDirection.Y, 0.35f).GetSafeNormal();
	Footballer->LaunchCharacter(DiveDirection * 900.0f, false, false);
}
