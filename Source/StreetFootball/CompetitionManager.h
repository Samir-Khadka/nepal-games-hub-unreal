// Competition engine: league tables, group stages and knockout
// rounds. Pure logic — no engine dependencies beyond CoreMinimal and
// UObject — so a later test harness can mirror it. The game instance
// owns one of these and drives it from the menu setup.
#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "CompetitionManager.generated.h"

// One fixture: a home team and an away team.
USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FCompetitionFixture
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	FString HomeTeam;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	FString AwayTeam;

	FCompetitionFixture()
		: HomeTeam(TEXT(""))
		, AwayTeam(TEXT(""))
	{
	}
};

// One row of a league table.
USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FLeagueTableRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	FString TeamName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 Played;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 Won;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 Drawn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 Lost;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 GoalsFor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 GoalsAgainst;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 Points;

	// Goals scored minus goals conceded.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	int32 GoalDifference() const;

	FLeagueTableRow()
		: TeamName(TEXT(""))
		, Played(0)
		, Won(0)
		, Drawn(0)
		, Lost(0)
		, GoalsFor(0)
		, GoalsAgainst(0)
		, Points(0)
	{
	}
};

// One row of a group-stage table: a league row inside a named group.
USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FGroupStanding
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	FString GroupName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	FString TeamName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 Played;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 Won;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 Drawn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 Lost;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 GoalsFor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 GoalsAgainst;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 Points;

	// Goals scored minus goals conceded.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	int32 GoalDifference() const;

	FGroupStanding()
		: GroupName(TEXT(""))
		, TeamName(TEXT(""))
		, Played(0)
		, Won(0)
		, Drawn(0)
		, Lost(0)
		, GoalsFor(0)
		, GoalsAgainst(0)
		, Points(0)
	{
	}
};

// One group of a group stage: a name ("Group A") and its four teams.
USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FCompetitionGroup
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	FString GroupName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	TArray<FString> TeamNames;

	FCompetitionGroup()
		: GroupName(TEXT(""))
	{
	}
};

// One knockout tie. HomeGoals / AwayGoals hold the deciding leg: the
// only leg for a single-leg tie, the second leg for a two-legged tie.
// For a two-legged tie, FirstLegHomeGoals / FirstLegAwayGoals hold the
// first leg (scores recorded in nominal home/away orientation, as if
// the second leg swaps venue), and WinnerTeam is set once decided.
// A tie that ends level goes to a shootout: bShootoutRequired is set
// and the tie stays undecided until ResolveKnockoutShootout is called.
USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FKnockoutTie
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	FString HomeTeam;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	FString AwayTeam;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 HomeGoals;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 AwayGoals;

	// True when this tie is played over two legs.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	bool bSecondLeg;

	// True once the tie has a winner.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	bool bDecided;

	// First-leg scores for a two-legged tie; -1 while unplayed.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 FirstLegHomeGoals;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	int32 FirstLegAwayGoals;

	// True when the tie is level and a shootout must decide it.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	bool bShootoutRequired;

	// Winning team name once decided, else empty.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Competition")
	FString WinnerTeam;

	FKnockoutTie()
		: HomeTeam(TEXT(""))
		, AwayTeam(TEXT(""))
		, HomeGoals(0)
		, AwayGoals(0)
		, bSecondLeg(false)
		, bDecided(false)
		, FirstLegHomeGoals(-1)
		, FirstLegAwayGoals(-1)
		, bShootoutRequired(false)
		, WinnerTeam(TEXT(""))
	{
	}
};

UCLASS()
class STREETFOOTBALL_API UCompetitionManager : public UObject
{
	GENERATED_BODY()

public:
	UCompetitionManager();

	// Clear every league, group and knockout table. Called when a new
	// season or tournament is started.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	void ResetCompetition();

	// League season: every pair of teams meets once. A second round
	// with reversed home and away is a follow-up, not done here.
	// Also seeds the league table with one row per team.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	TArray<FCompetitionFixture> GenerateRoundRobinFixtures(const TArray<FString>& TeamNames);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	TArray<FCompetitionFixture> GetLeagueFixtures() const;

	// Record one league result: 3 points for a win, 1 each for a draw.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	void RecordLeagueResult(const FString& TeamA, const FString& TeamB, int32 GoalsA, int32 GoalsB);

	// League table sorted by the standard tiebreakers: points, then
	// goal difference, then goals scored, then team name (A-Z).
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	TArray<FLeagueTableRow> GetLeagueTable() const;

	// Champions are the top row; empty when no games have been played.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	FString GetLeagueChampion() const;

	// Group stage: split the teams into groups of 4, named Group A,
	// Group B, and so on. Returns an empty array when the team count
	// does not divide into groups of 4 — groups are fixed at 4 teams.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	TArray<FCompetitionGroup> CreateGroups(const TArray<FString>& TeamNames, int32 NumGroups);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	TArray<FCompetitionGroup> GetGroups() const;

	// Record one group result, updating that group's table.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	void RecordGroupResult(const FString& GroupName, const FString& TeamA, const FString& TeamB, int32 GoalsA, int32 GoalsB);

	// The top 2 teams of a group, by the same ordering as the league
	// table. Empty when the group has no standings.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	TArray<FString> GetGroupAdvancers(const FString& GroupName) const;

	// Knockout round: pair the advancing teams in order (1v2, 3v4,
	// ...). An odd count leaves the last team unpaired, so pass an
	// even count. Replaces any previous round's ties.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	TArray<FKnockoutTie> GenerateKnockoutRound(const TArray<FString>& AdvancingTeams);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	TArray<FKnockoutTie> GetKnockoutTies() const;

	// Mark a tie as two-legged before its results are recorded.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	void SetKnockoutTieTwoLegged(int32 TieIndex, bool bTwoLegged);

	// Record one leg of a tie. Single-leg: the result decides the tie
	// at once (a draw needs a shootout). Two-legged: the first call
	// stores the first leg; the second call stores the second leg and
	// decides on aggregate goals, then on away goals (the away team's
	// first-leg goals against the home team's second-leg goals, since
	// the second leg swaps venue), then a shootout flag when still level.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	void RecordKnockoutResult(int32 TieIndex, int32 HomeGoals, int32 AwayGoals);

	// Decide a tie that needs a shootout. No effect when the tie does
	// not need one.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	void ResolveKnockoutShootout(int32 TieIndex, bool bHomeTeamWins);

	// Winners of the decided ties in the current round, in tie order.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	TArray<FString> GetRoundWinners() const;

	// True when there is at least one tie and every tie is decided.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	bool IsTournamentComplete() const;

	// Winner of a completed one-tie final round; empty otherwise. Call
	// GenerateKnockoutRound once per round with the advancers, and
	// read this after the final (single-tie) round is decided.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Competition")
	FString GetTournamentWinner() const;

protected:
	// Find a league row, adding one when the team has none yet.
	FLeagueTableRow& FindOrAddLeagueRow(const FString& TeamName);

	// Find a group row, adding one when the team has none yet in that group.
	FGroupStanding& FindOrAddGroupRow(const FString& GroupName, const FString& TeamName);

	TArray<FLeagueTableRow> LeagueTableRows;
	TArray<FCompetitionFixture> LeagueFixtures;
	TArray<FCompetitionGroup> Groups;
	TArray<FGroupStanding> GroupStandings;
	TArray<FKnockoutTie> KnockoutTies;
};
