// VAR (video assistant referee) review: a short, evidence-driven
// check of a goal, a penalty decision, a red-card offence or a case
// of mistaken identity. Decisions follow only the evidence flags
// passed to BeginReview — there is no randomness. The game mode owns
// one of these and ticks it while a review is active.
#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "VARReview.generated.h"

UENUM(BlueprintType)
enum class EVARIncidentType : uint8
{
	Goal			UMETA(DisplayName = "Goal"),
	PenaltyDecision		UMETA(DisplayName = "Penalty Decision"),
	RedCardOffence		UMETA(DisplayName = "Red Card Offence"),
	MistakenIdentity	UMETA(DisplayName = "Mistaken Identity")
};

UENUM(BlueprintType)
enum class EVARDecision : uint8
{
	GoalStands		UMETA(DisplayName = "Goal Stands"),
	GoalDisallowed		UMETA(DisplayName = "Goal Disallowed"),
	PenaltyAwarded		UMETA(DisplayName = "Penalty Awarded"),
	PenaltyNotAwarded	UMETA(DisplayName = "Penalty Not Awarded"),
	CardUpheld		UMETA(DisplayName = "Card Upheld"),
	CardOverturned		UMETA(DisplayName = "Card Overturned"),
	NoDecision		UMETA(DisplayName = "No Decision")
};

UENUM(BlueprintType)
enum class EVARReviewState : uint8
{
	Idle		UMETA(DisplayName = "Idle"),
	Reviewing	UMETA(DisplayName = "Reviewing"),
	Resolved	UMETA(DisplayName = "Resolved")
};

UCLASS()
class STREETFOOTBALL_API UStreetFootballVARReview : public UObject
{
	GENERATED_BODY()

public:
	UStreetFootballVARReview();

	// Seconds a review takes before the decision is given. Default 4.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|VAR")
	float ReviewDurationSeconds;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|VAR")
	EVARReviewState CurrentState;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|VAR")
	EVARDecision CurrentDecision;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|VAR")
	EVARIncidentType CurrentIncident;

	// Seconds left in the current review; 0 when no review is running.
	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|VAR")
	float ReviewTimeRemaining;

	// Start a review. Returns false when a review is already running;
	// a resolved review leaves the system ready for the next incident,
	// so more than one review can happen in a match.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|VAR")
	bool BeginReview(EVARIncidentType IncidentType, bool bOffsideEvidence, bool bFoulEvidence, bool bHandballEvidence, bool bWrongPlayerEvidence);

	// Count the review down. Call once per tick while reviewing; the
	// review resolves by itself when the time runs out.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|VAR")
	void TickReview(float DeltaTime);

	// Work out the decision from the incident and the evidence flags.
	// Pure logic: the same incident and evidence always give the same
	// decision. Sets the state to Resolved.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|VAR")
	void ResolveReview();

	// Back to Idle with no decision, e.g. when a new match starts.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|VAR")
	void ResetReview();

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|VAR")
	EVARReviewState GetCurrentState() const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|VAR")
	EVARDecision GetCurrentDecision() const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|VAR")
	float GetReviewTimeRemaining() const;

	// Plain-English name of the incident under review, for the HUD
	// banner and the match-events feed.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|VAR")
	FString GetCurrentIncidentText() const;

	// Plain-English name of the decision, for the match-events feed.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|VAR")
	FString GetCurrentDecisionText() const;

protected:
	// Evidence flags for the review in progress, as passed to
	// BeginReview. They are the only inputs to ResolveReview.
	bool bOffsideEvidence;
	bool bFoulEvidence;
	bool bHandballEvidence;
	bool bWrongPlayerEvidence;
};
