// Broadcast camera: elevated side view that tracks the ball.
#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "BroadcastCameraActor.generated.h"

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

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Camera")
	void ToggleWideView();

protected:
	FVector SmoothedLocation;
};
