// In-match HUD: score bug, match clock, stamina bar, events feed,
// stats screen, substitution readout, goal banner and shot-charge bar.
//
// DrawHUD only: the visual UMG layout stays an editor step, as before.
// No font or material asset is referenced from code.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "StreetFootballGameMode.h"
#include "FootballHUD.generated.h"

UCLASS()
class STREETFOOTBALL_API AFootballHUD : public AHUD
{
	GENERATED_BODY()

public:
	AFootballHUD();

	virtual void DrawHUD() override;

	// Font assigned in the editor; no font asset is referenced from code.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|HUD")
	UFont* HUDFont;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	int32 HomeScore;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	int32 AwayScore;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	FString ClockText;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	float Stamina;

	// Latest per-team stats, fed by the game mode each tick.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	FMatchStats HomeStats;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	FMatchStats AwayStats;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	float HomePossessionPercent;

	// True while the stats screen (halftime / full time) is shown.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	bool bShowStats;

	// Current shot charge, 0..1, fed by the player controller.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	float ShotCharge;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	int32 SubsRemainingHome;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	int32 SubsRemainingAway;

	// Text of a pending substitution ("#9 off, #17 on"), empty when none.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	FString PendingSubstitutionText;

	// Last few match events, newest last (at most 4 kept).
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	TArray<FString> RecentEvents;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	FString GoalBannerText;

	// Seconds left to show the goal banner.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	float GoalBannerTimerSeconds;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void SetScore(int32 InHomeScore, int32 InAwayScore);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void SetClockText(const FString& InClockText);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void SetStamina(float InStamina);

	// Fed by the game mode: per-team stats plus the home possession
	// share (away possession is 100 minus home).
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void SetMatchStats(const FMatchStats& InHomeStats, const FMatchStats& InAwayStats, float InHomePossessionPercent);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void SetShowStats(bool bInShowStats);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void SetShotCharge(float InShotCharge);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void SetSubsRemaining(int32 InHomeRemaining, int32 InAwayRemaining);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void SetPendingSubstitution(const FString& InSubstitutionText);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void AddMatchEvent(const FString& EventText);

	// Big "GOAL!" banner with the scoring team, shown for ~3 seconds.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void ShowGoalBanner(const FString& TeamName);

	// True while a VAR review is in progress (fed by the game mode).
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	bool bShowVARReview;

	// Plain-English name of the incident under review, e.g. "Goal".
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	FString VARReviewText;

	// Goal-line check line, e.g. "Goal-line check: ball close to the
	// line", shown briefly after a close call.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	FString GoalLineCheckText;

	// Seconds left to show the goal-line check line.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|HUD")
	float GoalLineCheckTimerSeconds;

	// Show or hide the VAR review banner, with the incident text.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void SetVARReviewState(bool bInReviewing, const FString& InIncidentText);

	// Show the goal-line check line briefly.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void SetGoalLineCheck(const FString& InCheckText);
};
