// Broadcast camera implementation.
#include "BroadcastCameraActor.h"
#include "BallActor.h"

// Seconds a goal celebration holds the push-in before the camera
// returns to the state it was in before the goal.
static constexpr float GoalCelebrationDuration = 3.0f;

// Final third of the 105 m pitch (10500 cm long): inside 3500 cm of
// either goal line the camera zooms in on the attack.
static constexpr float FinalThirdDistance = 3500.0f;

// Ball speed above which the camera pulls back a little so fast play
// stays in frame.
static constexpr float FastBallSpeed = 1500.0f;

ABroadcastCameraActor::ABroadcastCameraActor()
	: FollowTarget(nullptr)
	, CameraHeight(2200.0f)
	, CameraDistance(2800.0f)
	, bWideView(false)
	, CurrentCameraState(ECameraState::OpenPlay)
	, SmoothedLocation(FVector::ZeroVector)
	, PreviousCameraState(ECameraState::OpenPlay)
	, CelebrationTimerSeconds(0.0f)
{
	PrimaryActorTick.bCanEverTick = true;
	SmoothedLocation = GetActorLocation();
}

void ABroadcastCameraActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!FollowTarget)
	{
		return;
	}

	// A goal celebration holds the push-in for ~3 s, then hands back
	// to the state the camera was in before the goal.
	if (CurrentCameraState == ECameraState::GoalCelebration)
	{
		CelebrationTimerSeconds -= DeltaTime;
		if (CelebrationTimerSeconds <= 0.0f)
		{
			CurrentCameraState = PreviousCameraState;
		}
	}

	// Distance, height and smoothing speed depend on the state.
	// Open Play also zooms dynamically with the ball (see below).
	float Distance = CameraDistance;
	float Height = CameraHeight;
	float InterpSpeed = 3.0f;

	switch (CurrentCameraState)
	{
	case ECameraState::Wide:
		// Wide pulls further back and higher to show the whole pitch.
		Distance = CameraDistance * 1.4f;
		Height = CameraHeight * 1.25f;
		InterpSpeed = 2.5f;
		break;
	case ECameraState::SetPiece:
		// Set pieces frame tighter and a little higher, and move
		// slower so the setup stays readable.
		Distance = CameraDistance * 0.9f;
		Height = CameraHeight * 1.1f;
		InterpSpeed = 2.0f;
		break;
	case ECameraState::GoalCelebration:
		// Push in on the goal quickly and hold.
		Distance = CameraDistance * 0.6f;
		Height = CameraHeight * 0.75f;
		InterpSpeed = 4.0f;
		break;
	case ECameraState::OpenPlay:
	default:
		// Dynamic zoom in open play: pull in when the ball is in the
		// final third, pull back a little when it is travelling fast
		// so the play stays in frame.
		if (const ABallActor* Ball = Cast<ABallActor>(FollowTarget))
		{
			const FVector BallLocation = Ball->GetActorLocation();
			if (FMath::Abs(BallLocation.X) > FinalThirdDistance)
			{
				Distance *= 0.85f;
				Height *= 0.9f;
			}
			if (Ball->GetBallVelocity().Size() > FastBallSpeed)
			{
				Distance *= 1.1f;
			}
		}
		InterpSpeed = 3.0f;
		break;
	}

	// Elevated side view: offset to the side (Y) and up (Z), looking at
	// the ball.
	const FVector TargetLocation = FollowTarget->GetActorLocation();
	const FVector DesiredLocation = FVector(TargetLocation.X * 0.35f, TargetLocation.Y - Distance, TargetLocation.Z + Height);

	SmoothedLocation = FMath::VInterpTo(SmoothedLocation, DesiredLocation, DeltaTime, InterpSpeed);
	SetActorLocation(SmoothedLocation);

	const FVector LookDirection = (TargetLocation - SmoothedLocation).GetSafeNormal();
	SetActorRotation(LookDirection.Rotation());
}

void ABroadcastCameraActor::ToggleWideView()
{
	bWideView = !bWideView;
	// The wide toggle and the camera state stay in step: wide on
	// means the Wide state, wide off means Open Play. A goal
	// celebration keeps its own state until it ends, then returns to
	// the state it interrupted — so the toggle never cancels a
	// celebration mid-flight.
	if (CurrentCameraState != ECameraState::GoalCelebration)
	{
		CurrentCameraState = bWideView ? ECameraState::Wide : ECameraState::OpenPlay;
	}
	else
	{
		PreviousCameraState = bWideView ? ECameraState::Wide : ECameraState::OpenPlay;
	}
}

void ABroadcastCameraActor::SetCameraState(ECameraState NewState)
{
	CurrentCameraState = NewState;
	bWideView = (NewState == ECameraState::Wide);
}

void ABroadcastCameraActor::StartGoalCelebration()
{
	if (CurrentCameraState == ECameraState::GoalCelebration)
	{
		// A second goal during a celebration just holds it longer.
		CelebrationTimerSeconds = GoalCelebrationDuration;
		return;
	}

	PreviousCameraState = CurrentCameraState;
	CurrentCameraState = ECameraState::GoalCelebration;
	CelebrationTimerSeconds = GoalCelebrationDuration;
}
