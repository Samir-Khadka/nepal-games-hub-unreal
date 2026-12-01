// HUD implementation.
#include "FootballHUD.h"
#include "Engine/Canvas.h"

// Seconds the goal banner stays on screen.
static constexpr float GoalBannerDuration = 3.0f;

// Seconds the goal-line check line stays on screen.
static constexpr float GoalLineCheckDuration = 3.0f;

// Match events kept in the on-screen feed.
static constexpr int32 MaxFeedEvents = 4;

static float PassAccuracyFor(const FMatchStats& Stats)
{
	if (Stats.Passes <= 0)
	{
		return 0.0f;
	}
	return static_cast<float>(Stats.PassesCompleted) / static_cast<float>(Stats.Passes) * 100.0f;
}

AFootballHUD::AFootballHUD()
	: HUDFont(nullptr)
	, HomeScore(0)
	, AwayScore(0)
	, ClockText(TEXT("00:00"))
	, Stamina(100.0f)
	, HomePossessionPercent(50.0f)
	, bShowStats(false)
	, ShotCharge(0.0f)
	, SubsRemainingHome(5)
	, SubsRemainingAway(5)
	, GoalBannerTimerSeconds(0.0f)
	, bShowVARReview(false)
	, GoalLineCheckTimerSeconds(0.0f)
{
}

void AFootballHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	const float ScreenWidth = Canvas->SizeX;
	const float ScreenHeight = Canvas->SizeY;

	// Score bug: "0 - 0" centred at the top of the screen.
	const FString ScoreText = FString::Printf(TEXT("%d - %d"), HomeScore, AwayScore);
	DrawText(ScoreText, FLinearColor::White, ScreenWidth * 0.5f - 30.0f, 20.0f, HUDFont, 1.5f);

	// Match clock below the score.
	DrawText(ClockText, FLinearColor::White, ScreenWidth * 0.5f - 30.0f, 55.0f, HUDFont, 1.0f);

	// Subs remaining, top-right.
	const FString SubsText = FString::Printf(TEXT("Subs left: %d - %d"), SubsRemainingHome, SubsRemainingAway);
	DrawText(SubsText, FLinearColor::White, ScreenWidth - 200.0f, 20.0f, HUDFont, 1.0f);

	// Pending substitution, under the subs readout.
	if (!PendingSubstitutionText.IsEmpty())
	{
		DrawText(PendingSubstitutionText, FLinearColor::Yellow, ScreenWidth - 360.0f, 45.0f, HUDFont, 1.0f);
	}

	// Events feed: last few events down the right side.
	float EventY = 90.0f;
	for (const FString& EventText : RecentEvents)
	{
		DrawText(EventText, FLinearColor::White, ScreenWidth - 360.0f, EventY, HUDFont, 0.8f);
		EventY += 22.0f;
	}

	// Goal banner: big "GOAL!" plus the scoring team, centre screen.
	if (GoalBannerTimerSeconds > 0.0f)
	{
		// DrawHUD runs every frame, so the timer counts down here.
		const float DeltaTime = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.0f;
		GoalBannerTimerSeconds = FMath::Max(0.0f, GoalBannerTimerSeconds - DeltaTime);
		DrawText(TEXT("GOAL!"), FLinearColor::Yellow, ScreenWidth * 0.5f - 60.0f, ScreenHeight * 0.3f, HUDFont, 2.5f);
		DrawText(GoalBannerText, FLinearColor::White, ScreenWidth * 0.5f - 60.0f, ScreenHeight * 0.3f + 60.0f, HUDFont, 1.5f);
	}

	// VAR review banner: shown while a review is in progress.
	if (bShowVARReview)
	{
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f), ScreenWidth * 0.5f - 180.0f, ScreenHeight * 0.2f, 360.0f, 70.0f);
		DrawText(TEXT("VAR REVIEW"), FLinearColor::Yellow, ScreenWidth * 0.5f - 70.0f, ScreenHeight * 0.2f + 10.0f, HUDFont, 1.2f);
		DrawText(VARReviewText, FLinearColor::White, ScreenWidth * 0.5f - 70.0f, ScreenHeight * 0.2f + 40.0f, HUDFont, 1.0f);
	}

	// Goal-line check line: shown briefly after a close call.
	if (GoalLineCheckTimerSeconds > 0.0f)
	{
		// DrawHUD runs every frame, so the timer counts down here.
		const float DeltaTime = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.0f;
		GoalLineCheckTimerSeconds = FMath::Max(0.0f, GoalLineCheckTimerSeconds - DeltaTime);
		DrawText(GoalLineCheckText, FLinearColor::Yellow, ScreenWidth * 0.5f - 150.0f, ScreenHeight * 0.45f, HUDFont, 1.0f);
	}

	// Stats screen (halftime / full time): possession, shots, shots
	// on target, passes and pass accuracy for both teams.
	if (bShowStats)
	{
		const float PanelX = ScreenWidth * 0.5f - 200.0f;
		const float PanelY = 120.0f;
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f), PanelX, PanelY, 400.0f, 220.0f);
		DrawText(TEXT("MATCH STATS"), FLinearColor::White, PanelX + 20.0f, PanelY + 15.0f, HUDFont, 1.2f);
		const float AwayPossessionPercent = 100.0f - HomePossessionPercent;
		DrawText(FString::Printf(TEXT("Possession: %.0f%% - %.0f%%"), HomePossessionPercent, AwayPossessionPercent), FLinearColor::White, PanelX + 20.0f, PanelY + 50.0f, HUDFont, 1.0f);
		DrawText(FString::Printf(TEXT("Shots: %d - %d"), HomeStats.Shots, AwayStats.Shots), FLinearColor::White, PanelX + 20.0f, PanelY + 80.0f, HUDFont, 1.0f);
		DrawText(FString::Printf(TEXT("Shots on target: %d - %d"), HomeStats.ShotsOnTarget, AwayStats.ShotsOnTarget), FLinearColor::White, PanelX + 20.0f, PanelY + 110.0f, HUDFont, 1.0f);
		DrawText(FString::Printf(TEXT("Passes: %d - %d"), HomeStats.Passes, AwayStats.Passes), FLinearColor::White, PanelX + 20.0f, PanelY + 140.0f, HUDFont, 1.0f);
		DrawText(FString::Printf(TEXT("Pass accuracy: %.0f%% - %.0f%%"), PassAccuracyFor(HomeStats), PassAccuracyFor(AwayStats)), FLinearColor::White, PanelX + 20.0f, PanelY + 170.0f, HUDFont, 1.0f);
	}

	// Stamina bar, bottom-left.
	const float BarWidth = 200.0f;
	const float BarHeight = 12.0f;
	const float BarX = 20.0f;
	const float BarY = ScreenHeight - 40.0f;
	DrawRect(FLinearColor::Black, BarX, BarY, BarWidth, BarHeight);
	DrawRect(FLinearColor::Green, BarX, BarY, BarWidth * FMath::Clamp(Stamina / 100.0f, 0.0f, 1.0f), BarHeight);

	// Shot-charge bar, bottom-centre, while a shot is being charged.
	if (ShotCharge > 0.01f)
	{
		const float ChargeBarWidth = 200.0f;
		const float ChargeBarHeight = 14.0f;
		const float ChargeBarX = ScreenWidth * 0.5f - ChargeBarWidth * 0.5f;
		const float ChargeBarY = ScreenHeight - 80.0f;
		DrawText(TEXT("SHOT POWER"), FLinearColor::White, ChargeBarX, ChargeBarY - 22.0f, HUDFont, 0.8f);
		DrawRect(FLinearColor::Black, ChargeBarX, ChargeBarY, ChargeBarWidth, ChargeBarHeight);
		DrawRect(FLinearColor::Red, ChargeBarX, ChargeBarY, ChargeBarWidth * FMath::Clamp(ShotCharge, 0.0f, 1.0f), ChargeBarHeight);
	}
}

void AFootballHUD::SetScore(int32 InHomeScore, int32 InAwayScore)
{
	HomeScore = InHomeScore;
	AwayScore = InAwayScore;
}

void AFootballHUD::SetClockText(const FString& InClockText)
{
	ClockText = InClockText;
}

void AFootballHUD::SetStamina(float InStamina)
{
	Stamina = FMath::Clamp(InStamina, 0.0f, 100.0f);
}

void AFootballHUD::SetMatchStats(const FMatchStats& InHomeStats, const FMatchStats& InAwayStats, float InHomePossessionPercent)
{
	HomeStats = InHomeStats;
	AwayStats = InAwayStats;
	HomePossessionPercent = FMath::Clamp(InHomePossessionPercent, 0.0f, 100.0f);
}

void AFootballHUD::SetShowStats(bool bInShowStats)
{
	bShowStats = bInShowStats;
}

void AFootballHUD::SetShotCharge(float InShotCharge)
{
	ShotCharge = FMath::Clamp(InShotCharge, 0.0f, 1.0f);
}

void AFootballHUD::SetSubsRemaining(int32 InHomeRemaining, int32 InAwayRemaining)
{
	SubsRemainingHome = FMath::Max(0, InHomeRemaining);
	SubsRemainingAway = FMath::Max(0, InAwayRemaining);
}

void AFootballHUD::SetPendingSubstitution(const FString& InSubstitutionText)
{
	PendingSubstitutionText = InSubstitutionText;
}

void AFootballHUD::AddMatchEvent(const FString& EventText)
{
	RecentEvents.Add(EventText);
	while (RecentEvents.Num() > MaxFeedEvents)
	{
		RecentEvents.RemoveAt(0);
	}
}

void AFootballHUD::ShowGoalBanner(const FString& TeamName)
{
	GoalBannerText = TeamName;
	GoalBannerTimerSeconds = GoalBannerDuration;
}

void AFootballHUD::SetVARReviewState(bool bInReviewing, const FString& InIncidentText)
{
	bShowVARReview = bInReviewing;
	VARReviewText = InIncidentText;
}

void AFootballHUD::SetGoalLineCheck(const FString& InCheckText)
{
	GoalLineCheckText = InCheckText;
	GoalLineCheckTimerSeconds = GoalLineCheckDuration;
}
