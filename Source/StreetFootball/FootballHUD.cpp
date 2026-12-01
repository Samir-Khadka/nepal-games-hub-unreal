// HUD implementation.
#include "FootballHUD.h"
#include "Engine/Canvas.h"

AFootballHUD::AFootballHUD()
	: HUDFont(nullptr)
	, HomeScore(0)
	, AwayScore(0)
	, ClockText(TEXT("00:00"))
	, Stamina(100.0f)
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

	// Score bug: "0 - 0" centred at the top of the screen.
	const FString ScoreText = FString::Printf(TEXT("%d - %d"), HomeScore, AwayScore);
	DrawText(ScoreText, FLinearColor::White, ScreenWidth * 0.5f - 30.0f, 20.0f, HUDFont, 1.5f);

	// Match clock below the score.
	DrawText(ClockText, FLinearColor::White, ScreenWidth * 0.5f - 30.0f, 55.0f, HUDFont, 1.0f);

	// Stamina bar, bottom-left.
	const float BarWidth = 200.0f;
	const float BarHeight = 12.0f;
	const float BarX = 20.0f;
	const float BarY = Canvas->SizeY - 40.0f;
	DrawRect(FLinearColor::Black, BarX, BarY, BarWidth, BarHeight);
	DrawRect(FLinearColor::Green, BarX, BarY, BarWidth * FMath::Clamp(Stamina / 100.0f, 0.0f, 1.0f), BarHeight);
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
