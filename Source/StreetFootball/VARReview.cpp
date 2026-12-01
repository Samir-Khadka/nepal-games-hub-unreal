// VAR review implementation.
#include "VARReview.h"

UStreetFootballVARReview::UStreetFootballVARReview()
	: ReviewDurationSeconds(4.0f)
	, CurrentState(EVARReviewState::Idle)
	, CurrentDecision(EVARDecision::NoDecision)
	, CurrentIncident(EVARIncidentType::Goal)
	, ReviewTimeRemaining(0.0f)
	, bOffsideEvidence(false)
	, bFoulEvidence(false)
	, bHandballEvidence(false)
	, bWrongPlayerEvidence(false)
{
}

bool UStreetFootballVARReview::BeginReview(EVARIncidentType IncidentType, bool bInOffsideEvidence, bool bInFoulEvidence, bool bInHandballEvidence, bool bInWrongPlayerEvidence)
{
	// A review can only start when no review is running. A resolved
	// review leaves the system ready for the next incident, so more
	// than one review can happen in a match.
	if (CurrentState == EVARReviewState::Reviewing)
	{
		return false;
	}

	CurrentIncident = IncidentType;
	bOffsideEvidence = bInOffsideEvidence;
	bFoulEvidence = bInFoulEvidence;
	bHandballEvidence = bInHandballEvidence;
	bWrongPlayerEvidence = bInWrongPlayerEvidence;
	CurrentDecision = EVARDecision::NoDecision;
	ReviewTimeRemaining = ReviewDurationSeconds;
	CurrentState = EVARReviewState::Reviewing;
	return true;
}

void UStreetFootballVARReview::TickReview(float DeltaTime)
{
	if (CurrentState != EVARReviewState::Reviewing)
	{
		return;
	}

	ReviewTimeRemaining -= DeltaTime;
	if (ReviewTimeRemaining <= 0.0f)
	{
		ReviewTimeRemaining = 0.0f;
		ResolveReview();
	}
}

void UStreetFootballVARReview::ResolveReview()
{
	// Pure decision logic: the decision follows only the evidence
	// flags, so the same incident and evidence always give the same
	// decision. No randomness is involved.
	switch (CurrentIncident)
	{
	case EVARIncidentType::Goal:
		// An offside or a handball in the build-up disallows the goal.
		CurrentDecision = (bOffsideEvidence || bHandballEvidence)
			? EVARDecision::GoalDisallowed
			: EVARDecision::GoalStands;
		break;
	case EVARIncidentType::PenaltyDecision:
		CurrentDecision = bFoulEvidence
			? EVARDecision::PenaltyAwarded
			: EVARDecision::PenaltyNotAwarded;
		break;
	case EVARIncidentType::RedCardOffence:
		// The card was shown to the wrong player: overturn it.
		CurrentDecision = bWrongPlayerEvidence
			? EVARDecision::CardOverturned
			: EVARDecision::CardUpheld;
		break;
	case EVARIncidentType::MistakenIdentity:
		CurrentDecision = bWrongPlayerEvidence
			? EVARDecision::CardOverturned
			: EVARDecision::CardUpheld;
		break;
	default:
		CurrentDecision = EVARDecision::NoDecision;
		break;
	}

	CurrentState = EVARReviewState::Resolved;
}

void UStreetFootballVARReview::ResetReview()
{
	CurrentState = EVARReviewState::Idle;
	CurrentDecision = EVARDecision::NoDecision;
	ReviewTimeRemaining = 0.0f;
	bOffsideEvidence = false;
	bFoulEvidence = false;
	bHandballEvidence = false;
	bWrongPlayerEvidence = false;
}

EVARReviewState UStreetFootballVARReview::GetCurrentState() const
{
	return CurrentState;
}

EVARDecision UStreetFootballVARReview::GetCurrentDecision() const
{
	return CurrentDecision;
}

float UStreetFootballVARReview::GetReviewTimeRemaining() const
{
	return ReviewTimeRemaining;
}

FString UStreetFootballVARReview::GetCurrentIncidentText() const
{
	switch (CurrentIncident)
	{
	case EVARIncidentType::Goal:			return TEXT("Goal");
	case EVARIncidentType::PenaltyDecision:		return TEXT("Penalty decision");
	case EVARIncidentType::RedCardOffence:		return TEXT("Possible red card");
	case EVARIncidentType::MistakenIdentity:	return TEXT("Mistaken identity");
	default:					return TEXT("Incident");
	}
}

FString UStreetFootballVARReview::GetCurrentDecisionText() const
{
	switch (CurrentDecision)
	{
	case EVARDecision::GoalStands:		return TEXT("Goal stands");
	case EVARDecision::GoalDisallowed:	return TEXT("Goal disallowed");
	case EVARDecision::PenaltyAwarded:	return TEXT("Penalty awarded");
	case EVARDecision::PenaltyNotAwarded:	return TEXT("No penalty");
	case EVARDecision::CardUpheld:		return TEXT("Card upheld");
	case EVARDecision::CardOverturned:	return TEXT("Card overturned");
	case EVARDecision::NoDecision:		return TEXT("No decision");
	default:				return TEXT("No decision");
	}
}
