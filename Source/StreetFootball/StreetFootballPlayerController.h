// Player controller: classic input, possession and switching,
// and the broadcast camera view target.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "StreetFootballPlayerController.generated.h"

class AFootballerCharacter;
class ABroadcastCameraActor;
class ABallActor;

UCLASS()
class STREETFOOTBALL_API AStreetFootballPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AStreetFootballPlayerController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupInputComponent() override;

	// The footballer currently under the player's control.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Control")
	AFootballerCharacter* ControlledFootballer;

	// All footballers on the player's team, filled in by the match setup.
	UPROPERTY(BlueprintReadWrite, Category = "StreetFootball|Control")
	TArray<AFootballerCharacter*> TeamFootballers;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Camera")
	ABroadcastCameraActor* BroadcastCamera;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Control")
	void SetControlledFootballer(AFootballerCharacter* NewFootballer);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Control")
	void SwitchToNearestFootballer();

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Control")
	float GetShotChargeFraction() const;

	// Input handlers (classic input; action/axis names must match DefaultInput.ini).
	void OnPassPressed();
	void OnThroughBallPressed();
	void OnShootPressed();
	void OnShootReleased();
	void OnSprintPressed();
	void OnSprintReleased();
	void OnSwitchTacklePressed();
	void OnPausePressed();
	void OnWideViewPressed();
	void OnMoveForward(float Value);
	void OnMoveRight(float Value);

protected:
	// Ball the camera follows; used to pick the nearest footballer.
	UPROPERTY()
	ABallActor* BallActor;

	float ShootChargeTime;
	bool bShootCharging;
};
