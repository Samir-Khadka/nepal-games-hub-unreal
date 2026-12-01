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

	// "Starter" or "Substitute". Appended last so the existing column
	// order is unchanged; the CSV header must list it last as well.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player")
	FString SquadRole;

	FTeamPlayerRow()
		: PlayerName(TEXT(""))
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
