// Game instance: carries the match setup (teams, formation, length,
// difficulty) from the menu into the match level, plus the
// competition setup (league / tournament / Legends mode).
#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "CompetitionManager.h"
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

	// True when this match is a knockout tie: a draw after the second
	// half goes to extra time, then a shootout, instead of ending as
	// a draw. False for league matches.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Match Setup")
	bool bKnockoutMatch;

	// Competition in play, e.g. "FIFA World Cup", "UEFA Champions
	// League", "League Season". Empty when no competition is set.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	FString SelectedCompetition;

	// National team code for tournament play, e.g. "NEP".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	FName SelectedNationalTeam;

	// True when the home team is the Legends XI (see SelectLegendsTeam).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	bool bLegendsMode;

	// Competition engine for league tables, groups and knockout
	// rounds. Created in the constructor.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Competition")
	UCompetitionManager* CompetitionManager;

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
	bool IsKnockoutMatch() const;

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

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match Setup")
	void SetKnockoutMatch(bool bInKnockout);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	FString GetSelectedCompetition() const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	FName GetSelectedNationalTeam() const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	bool IsLegendsMode() const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	UCompetitionManager* GetCompetitionManager() const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	void SetSelectedCompetition(const FString& InCompetition);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	void SetSelectedNationalTeam(FName InTeam);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	void SetLegendsMode(bool bInLegendsMode);

	// Start a league season: reset the competition and build the
	// round-robin fixtures for these teams.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	void StartLeagueSeason(const TArray<FString>& TeamNames);

	// Start a World Cup style tournament: reset the competition and
	// split these national teams into groups of 4. The team count
	// must divide into groups of 4, or no groups are made.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	void StartWorldCupStyleTournament(const TArray<FString>& NationalTeams);

	// Start a Champions League style tournament: reset the competition
	// and split these clubs into groups of 4. The club count must
	// divide into groups of 4, or no groups are made.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	void StartChampionsLeagueStyleTournament(const TArray<FString>& ClubNames);

	// Pick the Legends XI as the home team and turn Legends mode on.
	// The Legends XI roster comes from legends.csv via the editor
	// (see FLegendRow in TeamData.h).
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	void SelectLegendsTeam();
};
