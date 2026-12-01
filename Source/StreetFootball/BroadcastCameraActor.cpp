// Broadcast camera implementation.
#include "BroadcastCameraActor.h"

ABroadcastCameraActor::ABroadcastCameraActor()
	: FollowTarget(nullptr)
	, CameraHeight(2200.0f)
	, CameraDistance(2800.0f)
	, bWideView(false)
	, SmoothedLocation(FVector::ZeroVector)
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

	// Elevated side view: offset to the side (Y) and up (Z), looking at
	// the ball. Wide view pulls further back and higher.
	const float Distance = bWideView ? CameraDistance * 1.4f : CameraDistance;
	const float Height = bWideView ? CameraHeight * 1.25f : CameraHeight;

	const FVector TargetLocation = FollowTarget->GetActorLocation();
	const FVector DesiredLocation = FVector(TargetLocation.X * 0.35f, TargetLocation.Y - Distance, TargetLocation.Z + Height);

	SmoothedLocation = FMath::VInterpTo(SmoothedLocation, DesiredLocation, DeltaTime, 3.0f);
	SetActorLocation(SmoothedLocation);

	const FVector LookDirection = (TargetLocation - SmoothedLocation).GetSafeNormal();
	SetActorRotation(LookDirection.Rotation());
}

void ABroadcastCameraActor::ToggleWideView()
{
	bWideView = !bWideView;
}
