// Game mode: match flow, score and match clock.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "StreetFootballGameMode.generated.h"

UENUM(BlueprintType)
enum class EMatchPhase : uint8
{
	PreMatch	UMETA(DisplayName = "Pre-Match"),
	FirstHalf	UMETA(DisplayName = "First Half"),
	HalfTime	UMETA(DisplayName = "Half Time"),
	SecondHalf	UMETA(DisplayName = "Second Half"),
	FullTime	UMETA(DisplayName = "Full Time"),
	Shootout	UMETA(DisplayName = "Shootout")
};

UCLASS()
class STREETFOOTBALL_API AStreetFootballGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AStreetFootballGameMode();

	virtual void Tick(float DeltaTime) override;

	// Length of one half, in seconds. Default 180 (3 minutes).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Match")
	float HalfLengthSeconds;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	EMatchPhase CurrentPhase;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	int32 HomeScore;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	int32 AwayScore;

	// Seconds elapsed in the current half.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	float MatchClockSeconds;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	void StartMatch();

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	void StartSecondHalf();

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	void ScoreGoal(bool bHomeTeam);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	void EndMatch();

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	void StartShootout();

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	FString GetMatchClockText() const;

protected:
	void EndFirstHalf();
	void EndSecondHalf();
};
