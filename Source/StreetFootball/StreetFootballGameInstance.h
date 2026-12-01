// Game instance: carries the match setup (teams, formation, length,
// difficulty) from the menu into the match level.
#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "StreetFootballGameInstance.generated.h"

UCLASS()
class STREETFOOTBALL_API UStreetFootballGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UStreetFootballGameInstance();

	// Team row names, matching the TeamInfo DataTable (see TeamData.h).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Match Setup")
	FName SelectedHomeTeam;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Match Setup")
	FName SelectedAwayTeam;

	// e.g. "4-4-2", "4-3-3", "3-5-2".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Match Setup")
	FString SelectedFormation;

	// Length of one half, in minutes.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Match Setup", meta = (ClampMin = "1", ClampMax = "45"))
	int32 MatchHalfLengthMinutes;

	// 0 = Amateur, 1 = Professional, 2 = World Class.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Match Setup", meta = (ClampMin = "0", ClampMax = "2"))
	int32 Difficulty;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match Setup")
	FName GetSelectedHomeTeam() const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match Setup")
	FName GetSelectedAwayTeam() const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match Setup")
	FString GetSelectedFormation() const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match Setup")
	int32 GetMatchHalfLengthMinutes() const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match Setup")
	int32 GetDifficulty() const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match Setup")
	void SetSelectedHomeTeam(FName InTeam);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match Setup")
	void SetSelectedAwayTeam(FName InTeam);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match Setup")
	void SetSelectedFormation(const FString& InFormation);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match Setup")
	void SetMatchHalfLengthMinutes(int32 InMinutes);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match Setup")
	void SetDifficulty(int32 InDifficulty);
};
