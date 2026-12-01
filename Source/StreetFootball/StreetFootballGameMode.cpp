// Game mode implementation.
#include "StreetFootballGameMode.h"
#include "FootballerCharacter.h"
#include "StreetFootballPlayerController.h"
#include "FootballHUD.h"
#include "StreetFootballGameInstance.h"

AStreetFootballGameMode::AStreetFootballGameMode()
	: HalfLengthSeconds(180.0f)
	, CurrentPhase(EMatchPhase::PreMatch)
	, HomeScore(0)
	, AwayScore(0)
	, MatchClockSeconds(0.0f)
{
	PrimaryActorTick.bCanEverTick = true;

	DefaultPawnClass = AFootballerCharacter::StaticClass();
	PlayerControllerClass = AStreetFootballPlayerController::StaticClass();
	HUDClass = AFootballHUD::StaticClass();
}

void AStreetFootballGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (CurrentPhase == EMatchPhase::FirstHalf || CurrentPhase == EMatchPhase::SecondHalf)
	{
		MatchClockSeconds += DeltaTime;

		if (MatchClockSeconds >= HalfLengthSeconds)
		{
			if (CurrentPhase == EMatchPhase::FirstHalf)
			{
				EndFirstHalf();
			}
			else
			{
				EndSecondHalf();
			}
		}
	}
}

void AStreetFootballGameMode::StartMatch()
{
	// Half length comes from the game instance when one is set.
	if (UStreetFootballGameInstance* Instance = Cast<UStreetFootballGameInstance>(GetGameInstance()))
	{
		HalfLengthSeconds = static_cast<float>(Instance->GetMatchHalfLengthMinutes()) * 60.0f;
	}

	HomeScore = 0;
	AwayScore = 0;
	MatchClockSeconds = 0.0f;
	CurrentPhase = EMatchPhase::FirstHalf;
}

void AStreetFootballGameMode::StartSecondHalf()
{
	if (CurrentPhase != EMatchPhase::HalfTime)
	{
		return;
	}

	MatchClockSeconds = 0.0f;
	CurrentPhase = EMatchPhase::SecondHalf;
}

void AStreetFootballGameMode::ScoreGoal(bool bHomeTeam)
{
	if (CurrentPhase != EMatchPhase::FirstHalf && CurrentPhase != EMatchPhase::SecondHalf && CurrentPhase != EMatchPhase::Shootout)
	{
		return;
	}

	if (bHomeTeam)
	{
		HomeScore++;
	}
	else
	{
		AwayScore++;
	}
}

void AStreetFootballGameMode::EndMatch()
{
	CurrentPhase = EMatchPhase::FullTime;
}

void AStreetFootballGameMode::StartShootout()
{
	CurrentPhase = EMatchPhase::Shootout;
	MatchClockSeconds = 0.0f;
}

FString AStreetFootballGameMode::GetMatchClockText() const
{
	const int32 TotalSeconds = FMath::FloorToInt(MatchClockSeconds);
	const int32 Minutes = TotalSeconds / 60;
	const int32 Seconds = TotalSeconds % 60;
	return FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
}

void AStreetFootballGameMode::EndFirstHalf()
{
	MatchClockSeconds = HalfLengthSeconds;
	CurrentPhase = EMatchPhase::HalfTime;
}

void AStreetFootballGameMode::EndSecondHalf()
{
	MatchClockSeconds = HalfLengthSeconds;

	if (HomeScore == AwayScore)
	{
		StartShootout();
	}
	else
	{
		EndMatch();
	}
}
