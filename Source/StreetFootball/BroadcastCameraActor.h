// Broadcast camera: elevated side view that tracks the ball, with
// open-play, set-piece, goal-celebration and wide states.
#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "BroadcastCameraActor.generated.h"

UENUM(BlueprintType)
enum class ECameraState : uint8
{
	OpenPlay		UMETA(DisplayName = "Open Play"),
	SetPiece	UMETA(DisplayName = "Set Piece"),
	GoalCelebration	UMETA(DisplayName = "Goal Celebration"),
	Wide		UMETA(DisplayName = "Wide")
};

UCLASS()
class STREETFOOTBALL_API ABroadcastCameraActor : public ACameraActor
{
	GENERATED_BODY()

public:
	ABroadcastCameraActor();

	virtual void Tick(float DeltaTime) override;

	// The actor the camera follows (normally the ball).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Camera")
	AActor* FollowTarget;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Camera")
	float CameraHeight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Camera")
	float CameraDistance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Camera")
	bool bWideView;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Camera")
	ECameraState CurrentCameraState;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Camera")
	void ToggleWideView();

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Camera")
	void SetCameraState(ECameraState NewState);

	// Push in on the goal for ~3 seconds, then return to the state
	// the camera was in before the goal.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Camera")
	void StartGoalCelebration();

protected:
	FVector SmoothedLocation;

	// State the camera returns to after a goal celebration.
	ECameraState PreviousCameraState;

	// Seconds left in the current goal celebration.
	float CelebrationTimerSeconds;
};
