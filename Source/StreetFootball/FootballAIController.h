// AI controller for teammates and opponents: formation holding,
// forward runs, pressing, marking and goalkeeping.
#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "FootballAIController.generated.h"

class AFootballerCharacter;
class ABallActor;

UCLASS()
class STREETFOOTBALL_API AFootballAIController : public AAIController
{
	GENERATED_BODY()

public:
	AFootballAIController();

	// The footballer this controller drives.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|AI")
	AFootballerCharacter* ControlledFootballer;

	// Home position for this player's role (set by match setup).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|AI")
	FVector FormationPosition;

	// The ball in play (set by match setup).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|AI")
	ABallActor* BallActor;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	void HoldFormationPosition();

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	void MakeForwardRun();

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	void PressBallCarrier();

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	void MarkOpponent(AFootballerCharacter* Opponent);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	void PositionGoalkeeper();

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	void DiveForSave(FVector BallDirection);

protected:
	virtual void OnPossess(APawn* InPawn) override;

	AFootballerCharacter* GetFootballer() const;
};
