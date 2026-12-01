// DataTable row types for teams and players.
// Imported from CSV in the editor; no asset paths are referenced here.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "TeamData.generated.h"

USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FTeamPlayerRow : public FTableRowBase
{
	GENERATED_BODY()

	// Unique player id, e.g. "NEP001". First column of players.csv.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player")
	FString PlayerID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player")
	FString PlayerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player")
	FName TeamName;

	// "GK", "DF", "MF" or "FW".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player")
	FString Position;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player", meta = (ClampMin = "1", ClampMax = "99"))
	int32 ShirtNumber;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player", meta = (ClampMin = "1", ClampMax = "99"))
	int32 Pace;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player", meta = (ClampMin = "1", ClampMax = "99"))
	int32 Shooting;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player", meta = (ClampMin = "1", ClampMax = "99"))
	int32 Passing;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player", meta = (ClampMin = "1", ClampMax = "99"))
	int32 Dribbling;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player", meta = (ClampMin = "1", ClampMax = "99"))
	int32 Defending;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player", meta = (ClampMin = "1", ClampMax = "99"))
	int32 Goalkeeping;

	// "Left" or "Right".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player")
	FString PreferredFoot;

	// "Starter" or "Substitute".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player")
	FString SquadRole;

	// Player nationality, e.g. "NEP". Last column of players.csv.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player")
	FString Nation;

	FTeamPlayerRow()
		: PlayerID(TEXT(""))
		, PlayerName(TEXT(""))
		, TeamName(NAME_None)
		, Position(TEXT("MF"))
		, ShirtNumber(1)
		, Pace(50)
		, Shooting(50)
		, Passing(50)
		, Dribbling(50)
		, Defending(50)
		, Goalkeeping(50)
		, PreferredFoot(TEXT("Right"))
		, SquadRole(TEXT("Starter"))
		, Nation(TEXT("NEP"))
	{
	}
};

USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FTeamInfoRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Team")
	FName TeamName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Team")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Team")
	FString ShortName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Team")
	FColor PrimaryKitColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Team")
	FColor SecondaryKitColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Team", meta = (ClampMin = "1", ClampMax = "99"))
	int32 Attack;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Team", meta = (ClampMin = "1", ClampMax = "99"))
	int32 Midfield;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Team", meta = (ClampMin = "1", ClampMax = "99"))
	int32 Defence;

	// e.g. "4-4-2".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Team")
	FString Formation;

	// e.g. "Possession", "Counter Attack", "High Press".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Team")
	FString PlayStyle;

	FTeamInfoRow()
		: TeamName(NAME_None)
		, DisplayName(FText::GetEmpty())
		, ShortName(TEXT(""))
		, PrimaryKitColor(FColor::Red)
		, SecondaryKitColor(FColor::White)
		, Attack(50)
		, Midfield(50)
		, Defence(50)
		, Formation(TEXT("4-4-2"))
		, PlayStyle(TEXT("Balanced"))
	{
	}
};

// One national team, e.g. Nepal ("NEP", AFC).
USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FNationalTeamRow : public FTableRowBase
{
	GENERATED_BODY()

	// Short team code, e.g. "NEP".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString TeamCode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString TeamName;

	// e.g. "AFC", "UEFA", "CONMEBOL".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString Confederation;

	FNationalTeamRow()
		: TeamCode(TEXT(""))
		, TeamName(TEXT(""))
		, Confederation(TEXT("UEFA"))
	{
	}
};

// One player in a national-team squad. The roster itself lives in
// the CSV; this row only links a player to a team and a shirt.
USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FNationalSquadRow : public FTableRowBase
{
	GENERATED_BODY()

	// Short team code, e.g. "NEP".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString TeamCode;

	// Matches PlayerID in the players data.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString PlayerID;

	// "GK", "DF", "MF" or "FW".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString Position;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data", meta = (ClampMin = "1", ClampMax = "99"))
	int32 ShirtNumber;

	// "Starter" or "Substitute".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString SquadRole;

	FNationalSquadRow()
		: TeamCode(TEXT(""))
		, PlayerID(TEXT(""))
		, Position(TEXT("MF"))
		, ShirtNumber(1)
		, SquadRole(TEXT("Starter"))
	{
	}
};

// One club, e.g. a Nepali or European club side.
USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FClubRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString ClubName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString Country;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString LeagueName;

	// "Yes" when the club has a squad in the players data, else "No".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString HasSquad;

	FClubRow()
		: ClubName(TEXT(""))
		, Country(TEXT(""))
		, LeagueName(TEXT(""))
		, HasSquad(TEXT("No"))
	{
	}
};

// One league, e.g. the Nepali top flight.
USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FLeagueRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString LeagueName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString Country;

	// 1 = top flight, 2 = second tier, and so on.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data", meta = (ClampMin = "1"))
	int32 Tier;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data", meta = (ClampMin = "0"))
	int32 NumClubs;

	// e.g. "3 up / 3 down", "2 up / 2 down + 1 playoff", or "No relegation" where the league is closed.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString PromotionRelegation;

	FLeagueRow()
		: LeagueName(TEXT(""))
		, Country(TEXT(""))
		, Tier(1)
		, NumClubs(0)
		, PromotionRelegation(TEXT("3 up / 3 down"))
	{
	}
};

// One competition, e.g. a league season, a World Cup or a cup.
USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FCompetitionRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString CompetitionName;

	// e.g. "Domestic", "Continental", "World".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString Scope;

	// e.g. "League", "Group + Knockout", "Knockout".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString Format;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data", meta = (ClampMin = "0"))
	int32 NumTeams;

	// e.g. "Annual", "Every 4 years".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString Frequency;

	FCompetitionRow()
		: CompetitionName(TEXT(""))
		, Scope(TEXT("Domestic"))
		, Format(TEXT("League"))
		, NumTeams(0)
		, Frequency(TEXT("Annual"))
	{
	}
};

// One football legend, for Legends mode. The Legends XI roster is
// built from legends.csv in the editor (see FLegendRow fields).
USTRUCT(BlueprintType)
struct STREETFOOTBALL_API FLegendRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString LegendID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString PlayerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString Nation;

	// "GK", "DF", "MF" or "FW".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString Position;

	// e.g. "1998-2010".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString EraYears;

	// Main clubs, e.g. "Real Madrid; AC Milan".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString MainClubs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Data")
	FString Note;

	FLegendRow()
		: LegendID(TEXT(""))
		, PlayerName(TEXT(""))
		, Nation(TEXT(""))
		, Position(TEXT("MF"))
		, EraYears(TEXT(""))
		, MainClubs(TEXT(""))
		, Note(TEXT(""))
	{
	}
};
