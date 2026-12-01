// Game instance implementation.
#include "StreetFootballGameInstance.h"

UStreetFootballGameInstance::UStreetFootballGameInstance()
	: SelectedHomeTeam(NAME_None)
	, SelectedAwayTeam(NAME_None)
	, SelectedFormation(TEXT("4-4-2"))
	, MatchHalfLengthMinutes(3)
	, Difficulty(1)
	, bKnockoutMatch(false)
	, SelectedCompetition(TEXT(""))
	, SelectedNationalTeam(NAME_None)
	, bLegendsMode(false)
	, CompetitionManager(nullptr)
{
	CompetitionManager = CreateDefaultSubobject<UCompetitionManager>(TEXT("CompetitionManager"));
}

FName UStreetFootballGameInstance::GetSelectedHomeTeam() const
{
	return SelectedHomeTeam;
}

FName UStreetFootballGameInstance::GetSelectedAwayTeam() const
{
	return SelectedAwayTeam;
}

FString UStreetFootballGameInstance::GetSelectedFormation() const
{
	return SelectedFormation;
}

int32 UStreetFootballGameInstance::GetMatchHalfLengthMinutes() const
{
	return MatchHalfLengthMinutes;
}

int32 UStreetFootballGameInstance::GetDifficulty() const
{
	return Difficulty;
}

bool UStreetFootballGameInstance::IsKnockoutMatch() const
{
	return bKnockoutMatch;
}

void UStreetFootballGameInstance::SetSelectedHomeTeam(FName InTeam)
{
	SelectedHomeTeam = InTeam;
}

void UStreetFootballGameInstance::SetSelectedAwayTeam(FName InTeam)
{
	SelectedAwayTeam = InTeam;
}

void UStreetFootballGameInstance::SetSelectedFormation(const FString& InFormation)
{
	SelectedFormation = InFormation;
}

void UStreetFootballGameInstance::SetMatchHalfLengthMinutes(int32 InMinutes)
{
	MatchHalfLengthMinutes = FMath::Clamp(InMinutes, 1, 45);
}

void UStreetFootballGameInstance::SetDifficulty(int32 InDifficulty)
{
	Difficulty = FMath::Clamp(InDifficulty, 0, 2);
}

void UStreetFootballGameInstance::SetKnockoutMatch(bool bInKnockout)
{
	bKnockoutMatch = bInKnockout;
}

FString UStreetFootballGameInstance::GetSelectedCompetition() const
{
	return SelectedCompetition;
}

FName UStreetFootballGameInstance::GetSelectedNationalTeam() const
{
	return SelectedNationalTeam;
}

bool UStreetFootballGameInstance::IsLegendsMode() const
{
	return bLegendsMode;
}

UCompetitionManager* UStreetFootballGameInstance::GetCompetitionManager() const
{
	return CompetitionManager;
}

void UStreetFootballGameInstance::SetSelectedCompetition(const FString& InCompetition)
{
	SelectedCompetition = InCompetition;
}

void UStreetFootballGameInstance::SetSelectedNationalTeam(FName InTeam)
{
	SelectedNationalTeam = InTeam;
}

void UStreetFootballGameInstance::SetLegendsMode(bool bInLegendsMode)
{
	bLegendsMode = bInLegendsMode;
}

void UStreetFootballGameInstance::StartLeagueSeason(const TArray<FString>& TeamNames)
{
	SelectedCompetition = TEXT("League Season");
	if (CompetitionManager)
	{
		CompetitionManager->ResetCompetition();
		CompetitionManager->GenerateRoundRobinFixtures(TeamNames);
	}
}

void UStreetFootballGameInstance::StartWorldCupStyleTournament(const TArray<FString>& NationalTeams)
{
	SelectedCompetition = TEXT("FIFA World Cup");
	if (CompetitionManager)
	{
		CompetitionManager->ResetCompetition();
		CompetitionManager->CreateGroups(NationalTeams, NationalTeams.Num() / 4);
	}
}

void UStreetFootballGameInstance::StartChampionsLeagueStyleTournament(const TArray<FString>& ClubNames)
{
	SelectedCompetition = TEXT("UEFA Champions League");
	if (CompetitionManager)
	{
		CompetitionManager->ResetCompetition();
		CompetitionManager->CreateGroups(ClubNames, ClubNames.Num() / 4);
	}
}

void UStreetFootballGameInstance::SelectLegendsTeam()
{
	// The Legends XI roster comes from legends.csv via the editor
	// (see FLegendRow in TeamData.h); this only marks the selection.
	bLegendsMode = true;
	SelectedHomeTeam = FName(TEXT("Legends XI"));
}
