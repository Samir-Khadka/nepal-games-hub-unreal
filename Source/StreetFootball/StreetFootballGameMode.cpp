// Game mode implementation.
#include "StreetFootballGameMode.h"
#include "FootballerCharacter.h"
#include "StreetFootballPlayerController.h"
#include "BroadcastCameraActor.h"
#include "FootballHUD.h"
#include "StreetFootballGameInstance.h"

AStreetFootballGameMode::AStreetFootballGameMode()
	: HalfLengthSeconds(180.0f)
	, ExtraTimeHalfLengthSeconds(150.0f)
	, RestartPauseSeconds(3.0f)
	, MaxSubstitutionsPerTeam(5)
	, CurrentPhase(EMatchPhase::PreMatch)
	, CurrentRestartType(ERestartType::Kickoff)
	, RestartingTeamIsHome(true)
	, HomeScore(0)
	, AwayScore(0)
	, MatchClockSeconds(0.0f)
	, SubsUsedHome(0)
	, SubsUsedAway(0)
	, ShootoutKicksHome(0)
	, ShootoutKicksAway(0)
	, ShootoutGoalsHome(0)
	, ShootoutGoalsAway(0)
	, ShootoutWinnerTeamIndex(-1)
	, BallPossessorTeamIndex(-1)
	, bVARReviewActive(false)
	, PhaseBeforeRestart(EMatchPhase::FirstHalf)
	, RestartTimerSeconds(0.0f)
{
	PrimaryActorTick.bCanEverTick = true;

	VARReview = CreateDefaultSubobject<UStreetFootballVARReview>(TEXT("VARReview"));

	DefaultPawnClass = AFootballerCharacter::StaticClass();
	PlayerControllerClass = AStreetFootballPlayerController::StaticClass();
	HUDClass = AFootballHUD::StaticClass();
}

void AStreetFootballGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// A VAR review pauses the match: the clock does not advance while
	// the review is active. The review itself counts down here, and
	// its decision is added to the match-events feed when it resolves.
	if (VARReview && VARReview->GetCurrentState() == EVARReviewState::Reviewing)
	{
		VARReview->TickReview(DeltaTime);
		if (VARReview->GetCurrentState() == EVARReviewState::Resolved)
		{
			bVARReviewActive = false;
			AddMatchEvent(FString::Printf(TEXT("VAR decision: %s"), *VARReview->GetCurrentDecisionText()));
		}
		UpdateHUD();
		return;
	}

	// A restart is a short pause: count it down, then resume the phase
	// open play was in before the restart.
	if (CurrentPhase == EMatchPhase::Restart)
	{
		RestartTimerSeconds -= DeltaTime;
		if (RestartTimerSeconds <= 0.0f)
		{
			ResumeFromRestart();
		}
		return;
	}

	if (IsPlayingPhase(CurrentPhase))
	{
		// Possession accrues to whichever team holds the ball; a loose
		// ball accrues to neither side.
		if (BallPossessorTeamIndex == 0)
		{
			HomeStats.PossessionSeconds += DeltaTime;
		}
		else if (BallPossessorTeamIndex == 1)
		{
			AwayStats.PossessionSeconds += DeltaTime;
		}

		MatchClockSeconds += DeltaTime;

		if (MatchClockSeconds >= GetCurrentHalfLength())
		{
			MatchClockSeconds = GetCurrentHalfLength();
			EndCurrentHalf();
		}
	}

	UpdateHUD();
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
	SubsUsedHome = 0;
	SubsUsedAway = 0;
	ShootoutKicksHome = 0;
	ShootoutKicksAway = 0;
	ShootoutGoalsHome = 0;
	ShootoutGoalsAway = 0;
	ShootoutWinnerTeamIndex = -1;
	BallPossessorTeamIndex = -1;
	HomeStats = FMatchStats();
	AwayStats = FMatchStats();
	MatchEvents.Empty();
	if (VARReview)
	{
		VARReview->ResetReview();
	}
	bVARReviewActive = false;
	CurrentVARIncidentText.Empty();
	CurrentPhase = EMatchPhase::FirstHalf;
	AddMatchEvent(TEXT("Kick-off"));
}

void AStreetFootballGameMode::StartSecondHalf()
{
	if (CurrentPhase != EMatchPhase::HalfTime)
	{
		return;
	}

	MatchClockSeconds = 0.0f;
	CurrentPhase = EMatchPhase::SecondHalf;
	AddMatchEvent(TEXT("Second half begins"));
}

void AStreetFootballGameMode::ScoreGoal(bool bHomeTeam)
{
	if (!IsPlayingPhase(CurrentPhase) && CurrentPhase != EMatchPhase::Shootout)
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

	AddMatchEvent(FString::Printf(TEXT("GOAL — %s %d - %d"), bHomeTeam ? TEXT("Home") : TEXT("Away"), HomeScore, AwayScore));

	// Goal banner on the HUD and a camera celebration, when a player
	// controller is present.
	if (GetWorld())
	{
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			FString ScoringTeamName = bHomeTeam ? TEXT("Home") : TEXT("Away");
			if (UStreetFootballGameInstance* Instance = Cast<UStreetFootballGameInstance>(GetGameInstance()))
			{
				const FName TeamName = bHomeTeam ? Instance->GetSelectedHomeTeam() : Instance->GetSelectedAwayTeam();
				if (!TeamName.IsNone())
				{
					ScoringTeamName = TeamName.ToString();
				}
			}

			if (AFootballHUD* HUD = Cast<AFootballHUD>(PC->GetHUD()))
			{
				HUD->ShowGoalBanner(ScoringTeamName);
			}

			if (AStreetFootballPlayerController* SFPC = Cast<AStreetFootballPlayerController>(PC))
			{
				if (SFPC->BroadcastCamera)
				{
					SFPC->BroadcastCamera->StartGoalCelebration();
				}
			}
		}
	}

	// After a goal in open play, the team that conceded takes the
	// kickoff (after a short restart pause).
	if (IsPlayingPhase(CurrentPhase))
	{
		BeginRestart(ERestartType::Kickoff, !bHomeTeam);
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
	ShootoutKicksHome = 0;
	ShootoutKicksAway = 0;
	ShootoutGoalsHome = 0;
	ShootoutGoalsAway = 0;
	ShootoutWinnerTeamIndex = -1;
	AddMatchEvent(TEXT("Penalty shootout begins — 5 kicks each, then sudden death"));
}

void AStreetFootballGameMode::ShootoutKick(bool bHomeTeam, bool bScored)
{
	if (CurrentPhase != EMatchPhase::Shootout || ShootoutWinnerTeamIndex != -1)
	{
		return;
	}

	if (bHomeTeam)
	{
		ShootoutKicksHome++;
		if (bScored)
		{
			ShootoutGoalsHome++;
		}
	}
	else
	{
		ShootoutKicksAway++;
		if (bScored)
		{
			ShootoutGoalsAway++;
		}
	}

	AddMatchEvent(FString::Printf(TEXT("Shootout: %s %s — %d-%d"), bHomeTeam ? TEXT("Home") : TEXT("Away"), bScored ? TEXT("scores") : TEXT("misses"), ShootoutGoalsHome, ShootoutGoalsAway));

	const int32 Winner = CheckShootoutWinner();
	if (Winner != -1)
	{
		ShootoutWinnerTeamIndex = Winner;
		AddMatchEvent(FString::Printf(TEXT("%s win the shootout %d-%d"), Winner == 0 ? TEXT("Home") : TEXT("Away"), ShootoutGoalsHome, ShootoutGoalsAway));
		EndMatch();
	}
}

int32 AStreetFootballGameMode::CheckShootoutWinner() const
{
	// Regular phase: 5 kicks each. A team wins early when the other
	// cannot catch up even by scoring all its remaining kicks.
	if (ShootoutKicksHome <= 5 && ShootoutKicksAway <= 5)
	{
		const int32 HomeRemaining = 5 - ShootoutKicksHome;
		const int32 AwayRemaining = 5 - ShootoutKicksAway;

		if (ShootoutGoalsHome > ShootoutGoalsAway + AwayRemaining)
		{
			return 0;
		}
		if (ShootoutGoalsAway > ShootoutGoalsHome + HomeRemaining)
		{
			return 1;
		}

		// After 5 each, a lead decides it; a tie goes to sudden death.
		if (ShootoutKicksHome == 5 && ShootoutKicksAway == 5)
		{
			if (ShootoutGoalsHome > ShootoutGoalsAway)
			{
				return 0;
			}
			if (ShootoutGoalsAway > ShootoutGoalsHome)
			{
				return 1;
			}
		}
		return -1;
	}

	// Sudden death: after each pair of kicks, a lead decides it.
	if (ShootoutKicksHome == ShootoutKicksAway)
	{
		if (ShootoutGoalsHome > ShootoutGoalsAway)
		{
			return 0;
		}
		if (ShootoutGoalsAway > ShootoutGoalsHome)
		{
			return 1;
		}
	}
	return -1;
}

void AStreetFootballGameMode::BeginRestart(ERestartType RestartType, bool bHomeTeam)
{
	// Restarts only interrupt open play; they are ignored at halftime,
	// full time or during a shootout.
	if (!IsPlayingPhase(CurrentPhase))
	{
		return;
	}

	PhaseBeforeRestart = CurrentPhase;
	CurrentRestartType = RestartType;
	RestartingTeamIsHome = bHomeTeam;
	RestartTimerSeconds = RestartPauseSeconds;
	CurrentPhase = EMatchPhase::Restart;

	FString RestartName;
	switch (RestartType)
	{
	case ERestartType::Kickoff:	RestartName = TEXT("Kickoff"); break;
	case ERestartType::ThrowIn:	RestartName = TEXT("Throw-in"); break;
	case ERestartType::Corner:	RestartName = TEXT("Corner"); break;
	case ERestartType::GoalKick:	RestartName = TEXT("Goal kick"); break;
	default:			RestartName = TEXT("Restart"); break;
	}

	AddMatchEvent(FString::Printf(TEXT("%s (%s)"), *RestartName, bHomeTeam ? TEXT("Home") : TEXT("Away")));
}

void AStreetFootballGameMode::ResumeFromRestart()
{
	RestartTimerSeconds = 0.0f;
	CurrentPhase = PhaseBeforeRestart;
}

bool AStreetFootballGameMode::CanSubstitute(bool bHomeTeam) const
{
	// Subs are only allowed at a stoppage (a restart pause or
	// halftime), and each team gets at most MaxSubstitutionsPerTeam
	// per match.
	const bool bAtStoppage = CurrentPhase == EMatchPhase::Restart || CurrentPhase == EMatchPhase::HalfTime;
	if (!bAtStoppage)
	{
		return false;
	}

	const int32 SubsUsed = bHomeTeam ? SubsUsedHome : SubsUsedAway;
	return SubsUsed < MaxSubstitutionsPerTeam;
}

bool AStreetFootballGameMode::MakeSubstitution(bool bHomeTeam, int32 OutShirtNumber, int32 InShirtNumber)
{
	if (!CanSubstitute(bHomeTeam))
	{
		return false;
	}

	TArray<AFootballerCharacter*>& OnPitch = bHomeTeam ? HomeTeamPlayers : AwayTeamPlayers;
	TArray<AFootballerCharacter*>& Bench = bHomeTeam ? HomeBenchPlayers : AwayBenchPlayers;

	AFootballerCharacter* OutPlayer = nullptr;
	for (AFootballerCharacter* Player : OnPitch)
	{
		if (Player && Player->ShirtNumber == OutShirtNumber)
		{
			OutPlayer = Player;
			break;
		}
	}

	AFootballerCharacter* InPlayer = nullptr;
	for (AFootballerCharacter* Player : Bench)
	{
		if (Player && Player->ShirtNumber == InShirtNumber)
		{
			InPlayer = Player;
			break;
		}
	}

	if (!OutPlayer || !InPlayer)
	{
		return false;
	}

	// Swap the tracked squads: the outgoing player joins the bench and
	// the substitute takes their place on the pitch. The visible pawn
	// swap on the field is done by match setup (which owns spawning);
	// this function is the match-logic record of the change.
	OnPitch.Remove(OutPlayer);
	Bench.Add(OutPlayer);
	Bench.Remove(InPlayer);
	OnPitch.Add(InPlayer);

	if (bHomeTeam)
	{
		SubsUsedHome++;
	}
	else
	{
		SubsUsedAway++;
	}

	AddMatchEvent(FString::Printf(TEXT("Substitution: #%d off, #%d on (%s)"), OutShirtNumber, InShirtNumber, bHomeTeam ? TEXT("Home") : TEXT("Away")));
	return true;
}

bool AStreetFootballGameMode::GetAISubSuggestion(bool bHomeTeam, int32& OutShirtNumber, int32& InShirtNumber) const
{
	OutShirtNumber = -1;
	InShirtNumber = -1;

	const TArray<AFootballerCharacter*>& OnPitch = bHomeTeam ? HomeTeamPlayers : AwayTeamPlayers;
	const TArray<AFootballerCharacter*>& Bench = bHomeTeam ? HomeBenchPlayers : AwayBenchPlayers;

	// The most tired outfield player under 35 stamina comes off.
	// Goalkeepers are never suggested for a stamina substitution.
	const AFootballerCharacter* TiredPlayer = nullptr;
	for (const AFootballerCharacter* Player : OnPitch)
	{
		if (!Player || Player->CurrentRole == TEXT("GK"))
		{
			continue;
		}
		if (Player->Stamina < 35.0f && (!TiredPlayer || Player->Stamina < TiredPlayer->Stamina))
		{
			TiredPlayer = Player;
		}
	}

	if (!TiredPlayer)
	{
		return false;
	}

	// The fittest bench player in the same position goes on.
	const AFootballerCharacter* BestSub = nullptr;
	for (const AFootballerCharacter* Player : Bench)
	{
		if (!Player || Player->CurrentRole != TiredPlayer->CurrentRole)
		{
			continue;
		}
		if (!BestSub || Player->Stamina > BestSub->Stamina)
		{
			BestSub = Player;
		}
	}

	if (!BestSub)
	{
		return false;
	}

	OutShirtNumber = TiredPlayer->ShirtNumber;
	InShirtNumber = BestSub->ShirtNumber;
	return true;
}

int32 AStreetFootballGameMode::GetSubsRemaining(bool bHomeTeam) const
{
	const int32 SubsUsed = bHomeTeam ? SubsUsedHome : SubsUsedAway;
	return FMath::Max(0, MaxSubstitutionsPerTeam - SubsUsed);
}

void AStreetFootballGameMode::SetBallPossessorTeam(int32 TeamIndex)
{
	// -1 = loose ball (no team in possession).
	BallPossessorTeamIndex = FMath::Clamp(TeamIndex, -1, 1);
}

void AStreetFootballGameMode::RecordShot(bool bHomeTeam, bool bOnTarget)
{
	FMatchStats& Stats = bHomeTeam ? HomeStats : AwayStats;
	Stats.Shots++;
	if (bOnTarget)
	{
		Stats.ShotsOnTarget++;
	}
}

void AStreetFootballGameMode::RecordPass(bool bHomeTeam, bool bCompleted)
{
	FMatchStats& Stats = bHomeTeam ? HomeStats : AwayStats;
	Stats.Passes++;
	if (bCompleted)
	{
		Stats.PassesCompleted++;
	}
}

float AStreetFootballGameMode::GetPossessionPercent(bool bHomeTeam) const
{
	const float Total = HomeStats.PossessionSeconds + AwayStats.PossessionSeconds;
	if (Total <= 0.0f)
	{
		return 50.0f;
	}
	return bHomeTeam
		? (HomeStats.PossessionSeconds / Total * 100.0f)
		: (AwayStats.PossessionSeconds / Total * 100.0f);
}

float AStreetFootballGameMode::GetPassAccuracy(bool bHomeTeam) const
{
	const FMatchStats& Stats = bHomeTeam ? HomeStats : AwayStats;
	if (Stats.Passes <= 0)
	{
		return 0.0f;
	}
	return static_cast<float>(Stats.PassesCompleted) / static_cast<float>(Stats.Passes) * 100.0f;
}

void AStreetFootballGameMode::AddMatchEvent(const FString& Description)
{
	FMatchEvent Event;
	Event.MinuteText = GetMatchClockText();
	Event.Description = Description;
	MatchEvents.Add(Event);
}

TArray<FMatchEvent> AStreetFootballGameMode::GetRecentEvents(int32 Count) const
{
	TArray<FMatchEvent> Recent;
	const int32 StartIndex = FMath::Max(0, MatchEvents.Num() - Count);
	for (int32 Index = StartIndex; Index < MatchEvents.Num(); ++Index)
	{
		Recent.Add(MatchEvents[Index]);
	}
	return Recent;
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
	AddMatchEvent(TEXT("Half-time"));
}

void AStreetFootballGameMode::EndSecondHalf()
{
	MatchClockSeconds = HalfLengthSeconds;

	if (HomeScore == AwayScore)
	{
		// A tied league match ends as a draw. A tied knockout match
		// goes to extra time, then a shootout.
		bool bKnockout = false;
		if (UStreetFootballGameInstance* Instance = Cast<UStreetFootballGameInstance>(GetGameInstance()))
		{
			bKnockout = Instance->IsKnockoutMatch();
		}

		if (bKnockout)
		{
			AddMatchEvent(TEXT("Full time — level. Extra time begins."));
			MatchClockSeconds = 0.0f;
			CurrentPhase = EMatchPhase::ExtraTimeFirstHalf;
		}
		else
		{
			AddMatchEvent(FString::Printf(TEXT("Full time — draw %d - %d"), HomeScore, AwayScore));
			EndMatch();
		}
	}
	else
	{
		AddMatchEvent(FString::Printf(TEXT("Full time — %s win %d - %d"), HomeScore > AwayScore ? TEXT("Home") : TEXT("Away"), HomeScore, AwayScore));
		EndMatch();
	}
}

void AStreetFootballGameMode::EndExtraTimeFirstHalf()
{
	MatchClockSeconds = ExtraTimeHalfLengthSeconds;
	AddMatchEvent(TEXT("Extra time half-time"));
	MatchClockSeconds = 0.0f;
	CurrentPhase = EMatchPhase::ExtraTimeSecondHalf;
}

void AStreetFootballGameMode::EndExtraTimeSecondHalf()
{
	MatchClockSeconds = ExtraTimeHalfLengthSeconds;

	if (HomeScore == AwayScore)
	{
		AddMatchEvent(TEXT("Extra time over — level. Shootout begins."));
		StartShootout();
	}
	else
	{
		AddMatchEvent(FString::Printf(TEXT("Extra time over — %s win %d - %d"), HomeScore > AwayScore ? TEXT("Home") : TEXT("Away"), HomeScore, AwayScore));
		EndMatch();
	}
}

void AStreetFootballGameMode::EndCurrentHalf()
{
	switch (CurrentPhase)
	{
	case EMatchPhase::FirstHalf:
		EndFirstHalf();
		break;
	case EMatchPhase::SecondHalf:
		EndSecondHalf();
		break;
	case EMatchPhase::ExtraTimeFirstHalf:
		EndExtraTimeFirstHalf();
		break;
	case EMatchPhase::ExtraTimeSecondHalf:
		EndExtraTimeSecondHalf();
		break;
	default:
		break;
	}
}

bool AStreetFootballGameMode::IsPlayingPhase(EMatchPhase Phase) const
{
	return Phase == EMatchPhase::FirstHalf
		|| Phase == EMatchPhase::SecondHalf
		|| Phase == EMatchPhase::ExtraTimeFirstHalf
		|| Phase == EMatchPhase::ExtraTimeSecondHalf;
}

float AStreetFootballGameMode::GetCurrentHalfLength() const
{
	return (CurrentPhase == EMatchPhase::ExtraTimeFirstHalf || CurrentPhase == EMatchPhase::ExtraTimeSecondHalf)
		? ExtraTimeHalfLengthSeconds
		: HalfLengthSeconds;
}

void AStreetFootballGameMode::UpdateHUD()
{
	if (!GetWorld())
	{
		return;
	}

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}

	AFootballHUD* HUD = Cast<AFootballHUD>(PC->GetHUD());
	if (!HUD)
	{
		return;
	}

	HUD->SetScore(HomeScore, AwayScore);
	HUD->SetClockText(GetMatchClockText());
	HUD->SetMatchStats(HomeStats, AwayStats, GetPossessionPercent(true));
	HUD->SetSubsRemaining(GetSubsRemaining(true), GetSubsRemaining(false));
	HUD->SetVARReviewState(bVARReviewActive, CurrentVARIncidentText);
}

bool AStreetFootballGameMode::RequestVARReview(EVARIncidentType IncidentType, bool bOffsideEvidence, bool bFoulEvidence, bool bHandballEvidence, bool bWrongPlayerEvidence)
{
	if (!VARReview)
	{
		return false;
	}

	if (!VARReview->BeginReview(IncidentType, bOffsideEvidence, bFoulEvidence, bHandballEvidence, bWrongPlayerEvidence))
	{
		return false;
	}

	bVARReviewActive = true;
	CurrentVARIncidentText = VARReview->GetCurrentIncidentText();
	AddMatchEvent(FString::Printf(TEXT("VAR review: %s"), *CurrentVARIncidentText));
	return true;
}

EVARReviewState AStreetFootballGameMode::GetVARState() const
{
	return VARReview ? VARReview->GetCurrentState() : EVARReviewState::Idle;
}

EVARDecision AStreetFootballGameMode::GetVARDecision() const
{
	return VARReview ? VARReview->GetCurrentDecision() : EVARDecision::NoDecision;
}

EGoalLineResult AStreetFootballGameMode::CheckGoalLineForGoal(ABallActor* Ball, bool bHomeAttackingPositiveX)
{
	if (!Ball)
	{
		return EGoalLineResult::NoGoal;
	}

	// Goal lines at X = +/-5250 cm on the 105 m pitch, the same goal
	// X the AI already uses (see FootballAIController).
	const float GoalLineX = bHomeAttackingPositiveX ? 5250.0f : -5250.0f;
	const EGoalLineResult Result = Ball->CheckGoalLine(GoalLineX, bHomeAttackingPositiveX);
	if (Result == EGoalLineResult::CheckRequired)
	{
		AddMatchEvent(TEXT("Goal-line check: ball close to the line"));
		if (GetWorld())
		{
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
			{
				if (AFootballHUD* HUD = Cast<AFootballHUD>(PC->GetHUD()))
				{
					HUD->SetGoalLineCheck(TEXT("Goal-line check: ball close to the line"));
				}
			}
		}
	}
	return Result;
}
