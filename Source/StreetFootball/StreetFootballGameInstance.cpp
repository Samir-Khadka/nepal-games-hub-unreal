// Game instance implementation.
#include "StreetFootballGameInstance.h"

UStreetFootballGameInstance::UStreetFootballGameInstance()
	: SelectedHomeTeam(NAME_None)
	, SelectedAwayTeam(NAME_None)
	, SelectedFormation(TEXT("4-4-2"))
	, MatchHalfLengthMinutes(3)
	, Difficulty(1)
	, bKnockoutMatch(false)
{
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
