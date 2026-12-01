// In-match HUD: score bug, match clock and stamina bar.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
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

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void SetScore(int32 InHomeScore, int32 InAwayScore);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void SetClockText(const FString& InClockText);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|HUD")
	void SetStamina(float InStamina);
};
