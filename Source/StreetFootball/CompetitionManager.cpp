// Competition engine implementation.
#include "CompetitionManager.h"

// Apply one result to a table row of either shape (league rows and
// group standings share the same fields): 3 points for a win, 1 each
// for a draw.
template <typename RowType>
static void ApplyMatchResult(RowType& Row, int32 GoalsFor, int32 GoalsAgainst)
{
	Row.Played++;
	Row.GoalsFor += GoalsFor;
	Row.GoalsAgainst += GoalsAgainst;
	if (GoalsFor > GoalsAgainst)
	{
		Row.Won++;
		Row.Points += 3;
	}
	else if (GoalsFor == GoalsAgainst)
	{
		Row.Drawn++;
		Row.Points += 1;
	}
	else
	{
		Row.Lost++;
	}
}

// Standard ordering: points, then goal difference, then goals scored,
// then team name (A-Z).
static bool LeagueRowComesFirst(const FLeagueTableRow& A, const FLeagueTableRow& B)
{
	if (A.Points != B.Points)
	{
		return A.Points > B.Points;
	}
	if (A.GoalDifference() != B.GoalDifference())
	{
		return A.GoalDifference() > B.GoalDifference();
	}
	if (A.GoalsFor != B.GoalsFor)
	{
		return A.GoalsFor > B.GoalsFor;
	}
	return A.TeamName < B.TeamName;
}

static bool GroupRowComesFirst(const FGroupStanding& A, const FGroupStanding& B)
{
	if (A.Points != B.Points)
	{
		return A.Points > B.Points;
	}
	if (A.GoalDifference() != B.GoalDifference())
	{
		return A.GoalDifference() > B.GoalDifference();
	}
	if (A.GoalsFor != B.GoalsFor)
	{
		return A.GoalsFor > B.GoalsFor;
	}
	return A.TeamName < B.TeamName;
}

int32 FLeagueTableRow::GoalDifference() const
{
	return GoalsFor - GoalsAgainst;
}

int32 FGroupStanding::GoalDifference() const
{
	return GoalsFor - GoalsAgainst;
}

UCompetitionManager::UCompetitionManager()
{
}

void UCompetitionManager::ResetCompetition()
{
	LeagueTableRows.Empty();
	LeagueFixtures.Empty();
	Groups.Empty();
	GroupStandings.Empty();
	KnockoutTies.Empty();
}

TArray<FCompetitionFixture> UCompetitionManager::GenerateRoundRobinFixtures(const TArray<FString>& TeamNames)
{
	LeagueFixtures.Empty();
	LeagueTableRows.Empty();

	// Every pair of teams meets once. A second round with reversed
	// home and away is a follow-up, not done here.
	for (int32 First = 0; First < TeamNames.Num(); ++First)
	{
		for (int32 Second = First + 1; Second < TeamNames.Num(); ++Second)
		{
			FCompetitionFixture Fixture;
			Fixture.HomeTeam = TeamNames[First];
			Fixture.AwayTeam = TeamNames[Second];
			LeagueFixtures.Add(Fixture);
		}
	}

	for (const FString& TeamName : TeamNames)
	{
		FindOrAddLeagueRow(TeamName);
	}

	return LeagueFixtures;
}

TArray<FCompetitionFixture> UCompetitionManager::GetLeagueFixtures() const
{
	return LeagueFixtures;
}

void UCompetitionManager::RecordLeagueResult(const FString& TeamA, const FString& TeamB, int32 GoalsA, int32 GoalsB)
{
	FLeagueTableRow& RowA = FindOrAddLeagueRow(TeamA);
	ApplyMatchResult(RowA, GoalsA, GoalsB);
	FLeagueTableRow& RowB = FindOrAddLeagueRow(TeamB);
	ApplyMatchResult(RowB, GoalsB, GoalsA);
}

TArray<FLeagueTableRow> UCompetitionManager::GetLeagueTable() const
{
	TArray<FLeagueTableRow> Sorted = LeagueTableRows;
	Sorted.Sort(LeagueRowComesFirst);
	return Sorted;
}

FString UCompetitionManager::GetLeagueChampion() const
{
	const TArray<FLeagueTableRow> Sorted = GetLeagueTable();
	if (Sorted.Num() == 0 || Sorted[0].Played == 0)
	{
		return TEXT("");
	}
	return Sorted[0].TeamName;
}

TArray<FCompetitionGroup> UCompetitionManager::CreateGroups(const TArray<FString>& TeamNames, int32 NumGroups)
{
	Groups.Empty();
	GroupStandings.Empty();

	// Groups are fixed at 4 teams: the team count must divide into
	// groups of 4, or there are no groups to make.
	if (NumGroups <= 0 || TeamNames.Num() != NumGroups * 4)
	{
		return Groups;
	}

	for (int32 GroupIndex = 0; GroupIndex < NumGroups; ++GroupIndex)
	{
		FCompetitionGroup Group;
		Group.GroupName = FString(TEXT("Group ")) + FString::Chr(TEXT('A') + GroupIndex);
		for (int32 Slot = 0; Slot < 4; ++Slot)
		{
			Group.TeamNames.Add(TeamNames[GroupIndex * 4 + Slot]);
		}
		Groups.Add(Group);

		for (const FString& TeamName : Group.TeamNames)
		{
			FindOrAddGroupRow(Group.GroupName, TeamName);
		}
	}

	return Groups;
}

TArray<FCompetitionGroup> UCompetitionManager::GetGroups() const
{
	return Groups;
}

void UCompetitionManager::RecordGroupResult(const FString& GroupName, const FString& TeamA, const FString& TeamB, int32 GoalsA, int32 GoalsB)
{
	FGroupStanding& RowA = FindOrAddGroupRow(GroupName, TeamA);
	ApplyMatchResult(RowA, GoalsA, GoalsB);
	FGroupStanding& RowB = FindOrAddGroupRow(GroupName, TeamB);
	ApplyMatchResult(RowB, GoalsB, GoalsA);
}

TArray<FString> UCompetitionManager::GetGroupAdvancers(const FString& GroupName) const
{
	TArray<FGroupStanding> Rows;
	for (const FGroupStanding& Row : GroupStandings)
	{
		if (Row.GroupName == GroupName)
		{
			Rows.Add(Row);
		}
	}
	Rows.Sort(GroupRowComesFirst);

	TArray<FString> Advancers;
	for (int32 Index = 0; Index < Rows.Num() && Index < 2; ++Index)
	{
		Advancers.Add(Rows[Index].TeamName);
	}
	return Advancers;
}

TArray<FKnockoutTie> UCompetitionManager::GenerateKnockoutRound(const TArray<FString>& AdvancingTeams)
{
	KnockoutTies.Empty();

	// Pair the teams in order (1v2, 3v4, ...). An odd count leaves the
	// last team unpaired, so pass an even count.
	for (int32 Index = 0; Index + 1 < AdvancingTeams.Num(); Index += 2)
	{
		FKnockoutTie Tie;
		Tie.HomeTeam = AdvancingTeams[Index];
		Tie.AwayTeam = AdvancingTeams[Index + 1];
		KnockoutTies.Add(Tie);
	}

	return KnockoutTies;
}

TArray<FKnockoutTie> UCompetitionManager::GetKnockoutTies() const
{
	return KnockoutTies;
}

void UCompetitionManager::SetKnockoutTieTwoLegged(int32 TieIndex, bool bTwoLegged)
{
	if (!KnockoutTies.IsValidIndex(TieIndex))
	{
		return;
	}
	KnockoutTies[TieIndex].bSecondLeg = bTwoLegged;
}

void UCompetitionManager::RecordKnockoutResult(int32 TieIndex, int32 HomeGoals, int32 AwayGoals)
{
	if (!KnockoutTies.IsValidIndex(TieIndex))
	{
		return;
	}

	FKnockoutTie& Tie = KnockoutTies[TieIndex];

	if (!Tie.bSecondLeg)
	{
		// Single leg: the result decides the tie at once. A draw has
		// no winner and goes to a shootout.
		Tie.HomeGoals = HomeGoals;
		Tie.AwayGoals = AwayGoals;
		if (HomeGoals > AwayGoals)
		{
			Tie.WinnerTeam = Tie.HomeTeam;
			Tie.bDecided = true;
		}
		else if (AwayGoals > HomeGoals)
		{
			Tie.WinnerTeam = Tie.AwayTeam;
			Tie.bDecided = true;
		}
		else
		{
			Tie.bShootoutRequired = true;
			Tie.bDecided = false;
		}
		return;
	}

	if (Tie.FirstLegHomeGoals < 0)
	{
		// First leg of a two-legged tie: store it, nothing decided yet.
		Tie.FirstLegHomeGoals = HomeGoals;
		Tie.FirstLegAwayGoals = AwayGoals;
		Tie.bDecided = false;
		return;
	}

	// Second leg: decide on aggregate goals.
	Tie.HomeGoals = HomeGoals;
	Tie.AwayGoals = AwayGoals;
	const int32 HomeAggregate = Tie.FirstLegHomeGoals + HomeGoals;
	const int32 AwayAggregate = Tie.FirstLegAwayGoals + AwayGoals;
	if (HomeAggregate > AwayAggregate)
	{
		Tie.WinnerTeam = Tie.HomeTeam;
		Tie.bDecided = true;
		return;
	}
	if (AwayAggregate > HomeAggregate)
	{
		Tie.WinnerTeam = Tie.AwayTeam;
		Tie.bDecided = true;
		return;
	}

	// Level on aggregate: away goals. The second leg swaps venue, so
	// the away team's away goals are its first-leg goals, and the
	// home team's away goals are its second-leg goals.
	const int32 AwayTeamAwayGoals = Tie.FirstLegAwayGoals;
	const int32 HomeTeamAwayGoals = HomeGoals;
	if (AwayTeamAwayGoals > HomeTeamAwayGoals)
	{
		Tie.WinnerTeam = Tie.AwayTeam;
		Tie.bDecided = true;
		return;
	}
	if (HomeTeamAwayGoals > AwayTeamAwayGoals)
	{
		Tie.WinnerTeam = Tie.HomeTeam;
		Tie.bDecided = true;
		return;
	}

	// Still level: a shootout decides it.
	Tie.bShootoutRequired = true;
	Tie.bDecided = false;
}

void UCompetitionManager::ResolveKnockoutShootout(int32 TieIndex, bool bHomeTeamWins)
{
	if (!KnockoutTies.IsValidIndex(TieIndex))
	{
		return;
	}

	FKnockoutTie& Tie = KnockoutTies[TieIndex];
	if (!Tie.bShootoutRequired || Tie.bDecided)
	{
		return;
	}

	Tie.WinnerTeam = bHomeTeamWins ? Tie.HomeTeam : Tie.AwayTeam;
	Tie.bShootoutRequired = false;
	Tie.bDecided = true;
}

TArray<FString> UCompetitionManager::GetRoundWinners() const
{
	TArray<FString> Winners;
	for (const FKnockoutTie& Tie : KnockoutTies)
	{
		if (Tie.bDecided && !Tie.WinnerTeam.IsEmpty())
		{
			Winners.Add(Tie.WinnerTeam);
		}
	}
	return Winners;
}

bool UCompetitionManager::IsTournamentComplete() const
{
	if (KnockoutTies.Num() == 0)
	{
		return false;
	}
	for (const FKnockoutTie& Tie : KnockoutTies)
	{
		if (!Tie.bDecided)
		{
			return false;
		}
	}
	return true;
}

FString UCompetitionManager::GetTournamentWinner() const
{
	if (!IsTournamentComplete() || KnockoutTies.Num() != 1)
	{
		return TEXT("");
	}
	return KnockoutTies[0].WinnerTeam;
}

FLeagueTableRow& UCompetitionManager::FindOrAddLeagueRow(const FString& TeamName)
{
	for (FLeagueTableRow& Row : LeagueTableRows)
	{
		if (Row.TeamName == TeamName)
		{
			return Row;
		}
	}

	FLeagueTableRow Row;
	Row.TeamName = TeamName;
	LeagueTableRows.Add(Row);
	return LeagueTableRows.Last();
}

FGroupStanding& UCompetitionManager::FindOrAddGroupRow(const FString& GroupName, const FString& TeamName)
{
	for (FGroupStanding& Row : GroupStandings)
	{
		if (Row.GroupName == GroupName && Row.TeamName == TeamName)
		{
			return Row;
		}
	}

	FGroupStanding Row;
	Row.GroupName = GroupName;
	Row.TeamName = TeamName;
	GroupStandings.Add(Row);
	return GroupStandings.Last();
}
