// AI controller for teammates and opponents: formation holding,
// defensive line, forward runs, pressing, goal-side marking, set
// pieces and goalkeeping.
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

	// Defenders shift as a unit, holding a line goal-side of the ball.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	void HoldDefensiveLine();

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	void MakeForwardRun();

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	void PressBallCarrier();

	// Mark an opponent goal-side: between the opponent and our goal.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	void MarkOpponent(AFootballerCharacter* Opponent);

	// Take a position for a corner (attacking or defending).
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	void TakeCornerPosition(bool bAttacking);

	// Take a position for a free kick (attacking or defending).
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	void TakeFreeKickPosition(bool bAttacking);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	void PositionGoalkeeper();

	// True when the ball is travelling toward our goal fast enough
	// that the keeper should dive for it.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	bool ShouldDiveForSave(FVector BallVelocity) const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|AI")
	void DiveForSave(FVector BallDirection);

protected:
	virtual void OnPossess(APawn* InPawn) override;

	AFootballerCharacter* GetFootballer() const;
};
