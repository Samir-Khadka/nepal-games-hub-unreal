// Game mode: match flow, score, match clock, restarts, substitutions,
// extra time, shootouts, stats and the match-events feed.
//
// Fouls, offside and cards are deliberately NOT in this version: the
// match is played as continuous open play with restarts (kickoff,
// throw-in, corner, goal kick) and no stoppages for fouls.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "VARReview.h"
#include "BallActor.h"
#include "StreetFootballGameMode.generated.h"

class AFootballerCharacter;

UENUM(BlueprintType)
enum class EMatchPhase : uint8
{
	PreMatch	UMETA(DisplayName = "Pre-Match"),
	FirstHalf	UMETA(DisplayName = "First Half"),
	HalfTime	UMETA(DisplayName = "Half Time"),
	SecondHalf	UMETA(DisplayName = "Second Half"),
	Restart		UMETA(DisplayName = "Restart"),
	ExtraTimeFirstHalf	UMETA(DisplayName = "Extra Time First Half"),
	ExtraTimeSecondHalf	UMETA(DisplayName = "Extra Time Second Half"),
	FullTime	UMETA(DisplayName = "Full Time"),
	Shootout	UMETA(DisplayName = "Shootout")
};

UENUM(BlueprintType)
enum class ERestartType : uint8
{
	Kickoff		UMETA(DisplayName = "Kickoff"),
	ThrowIn		UMETA(DisplayName = "Throw-In"),
	Corner		UMETA(DisplayName = "Corner"),
	GoalKick	UMETA(DisplayName = "Goal Kick")
};

// Per-team match statistics, accumulated during play.
USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FMatchStats
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Stats")
	float PossessionSeconds = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Stats")
	int32 Shots = 0;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Stats")
	int32 ShotsOnTarget = 0;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Stats")
	int32 Passes = 0;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Stats")
	int32 PassesCompleted = 0;
};

// One line in the match-events feed: a clock stamp and a description.
USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FMatchEvent
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Events")
	FString MinuteText;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Events")
	FString Description;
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

	// Length of one extra-time half, in seconds. Default 150 (2.5 minutes).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Match")
	float ExtraTimeHalfLengthSeconds;

	// Seconds a restart pauses play before the match resumes. Default 3.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Match")
	float RestartPauseSeconds;

	// Maximum substitutions per team per match. Default 5.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Match")
	int32 MaxSubstitutionsPerTeam;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	EMatchPhase CurrentPhase;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	ERestartType CurrentRestartType;

	// True when the team taking the current restart is the home team.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	bool RestartingTeamIsHome;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	int32 HomeScore;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	int32 AwayScore;

	// Seconds elapsed in the current half.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	float MatchClockSeconds;

	// Substitutions used so far this match.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	int32 SubsUsedHome;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	int32 SubsUsedAway;

	// Shootout state: kicks taken and goals scored per team, and the
	// winner (-1 = undecided, 0 = home, 1 = away).
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	int32 ShootoutKicksHome;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	int32 ShootoutKicksAway;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	int32 ShootoutGoalsHome;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	int32 ShootoutGoalsAway;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Match")
	int32 ShootoutWinnerTeamIndex;

	// Team in possession of the ball (0 = home, 1 = away, -1 = loose).
	// Set by match logic when possession changes; drives the
	// possession stat in Tick.
	UPROPERTY(BlueprintReadWrite, Category = "StreetFootball|Match")
	int32 BallPossessorTeamIndex;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Stats")
	FMatchStats HomeStats;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Stats")
	FMatchStats AwayStats;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Events")
	TArray<FMatchEvent> MatchEvents;

	// On-pitch players and bench players, filled in by match setup.
	// The game mode reads them for substitution suggestions and swaps
	// them when a substitution is made.
	UPROPERTY(BlueprintReadWrite, Category = "StreetFootball|Match")
	TArray<AFootballerCharacter*> HomeTeamPlayers;

	UPROPERTY(BlueprintReadWrite, Category = "StreetFootball|Match")
	TArray<AFootballerCharacter*> AwayTeamPlayers;

	UPROPERTY(BlueprintReadWrite, Category = "StreetFootball|Match")
	TArray<AFootballerCharacter*> HomeBenchPlayers;

	UPROPERTY(BlueprintReadWrite, Category = "StreetFootball|Match")
	TArray<AFootballerCharacter*> AwayBenchPlayers;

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

	// One shootout kick. Call with the teams alternating; the mode
	// decides the winner (5 kicks each, then sudden death) and ends
	// the match when it is decided.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	void ShootoutKick(bool bHomeTeam, bool bScored);

	// Pause play for a restart (throw-in, corner, goal kick, kickoff).
	// Only valid during open play; play resumes automatically after
	// RestartPauseSeconds.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	void BeginRestart(ERestartType RestartType, bool bHomeTeam);

	// True when a substitution is allowed right now: at a stoppage
	// (a restart pause or halftime) and with subs still available.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	bool CanSubstitute(bool bHomeTeam) const;

	// Swap a player off for a substitute. Returns false when subs are
	// not allowed now or either shirt number is not where expected.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	bool MakeSubstitution(bool bHomeTeam, int32 OutShirtNumber, int32 InShirtNumber);

	// Suggest a substitution: the most tired outfield player under 35
	// stamina, and the fittest same-position substitute. Returns false
	// (and -1 shirt numbers) when no tired player or no matching sub
	// exists.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	bool GetAISubSuggestion(bool bHomeTeam, int32& OutShirtNumber, int32& InShirtNumber) const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	int32 GetSubsRemaining(bool bHomeTeam) const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	void SetBallPossessorTeam(int32 TeamIndex);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Stats")
	void RecordShot(bool bHomeTeam, bool bOnTarget);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Stats")
	void RecordPass(bool bHomeTeam, bool bCompleted);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Stats")
	float GetPossessionPercent(bool bHomeTeam) const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Stats")
	float GetPassAccuracy(bool bHomeTeam) const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Events")
	void AddMatchEvent(const FString& Description);

	// VAR review: owned by the game mode, created in the constructor.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|VAR")
	UStreetFootballVARReview* VARReview;

	// True while a VAR review is in progress; the HUD reads this flag.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|VAR")
	bool bVARReviewActive;

	// Plain-English name of the incident under review, for the HUD.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|VAR")
	FString CurrentVARIncidentText;

	// Ask for a VAR review of an incident. Returns false when a review
	// is already running. When a review starts, the event is added to
	// the match-events feed and the match clock pauses until the
	// review resolves.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|VAR")
	bool RequestVARReview(EVARIncidentType IncidentType, bool bOffsideEvidence, bool bFoulEvidence, bool bHandballEvidence, bool bWrongPlayerEvidence);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|VAR")
	EVARReviewState GetVARState() const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|VAR")
	EVARDecision GetVARDecision() const;

	// Goal-line check for a goal: the ball against the goal line at
	// X = +/-5250 cm on the 105 m pitch (the goal X already used by
	// the AI). Call this before confirming a goal; it does not change
	// how ScoreGoal works. A near-line ball adds a goal-line check
	// event to the match-events feed. Not const: logging that event
	// mutates the match state.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	EGoalLineResult CheckGoalLineForGoal(ABallActor* Ball, bool bHomeAttackingPositiveX);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Events")
	TArray<FMatchEvent> GetRecentEvents(int32 Count) const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Match")
	FString GetMatchClockText() const;

protected:
	void EndFirstHalf();
	void EndSecondHalf();
	void EndExtraTimeFirstHalf();
	void EndExtraTimeSecondHalf();
	void EndCurrentHalf();
	void ResumeFromRestart();
	bool IsPlayingPhase(EMatchPhase Phase) const;
	float GetCurrentHalfLength() const;
	// -1 = undecided, 0 = home wins, 1 = away wins.
	int32 CheckShootoutWinner() const;
	void UpdateHUD();

	// Phase open play was in before the current restart.
	EMatchPhase PhaseBeforeRestart;

	// Seconds left in the current restart pause.
	float RestartTimerSeconds;
};
