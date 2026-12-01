// A single footballer on the pitch (player-controlled or AI).
// The visible body mesh is assigned in the editor; no mesh asset is
// referenced from code.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FootballerCharacter.generated.h"

class ABallActor;
class UStaticMeshComponent;

UCLASS()
class STREETFOOTBALL_API AFootballerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AFootballerCharacter();

	virtual void Tick(float DeltaTime) override;

	// 0 = home team, 1 = away team.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player")
	int32 TeamIndex;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player")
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

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Player")
	float Stamina;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Player")
	bool bIsSprinting;

	UPROPERTY(BlueprintReadOnly, Category = "StreetFootball|Player")
	bool bHasBall;

	// "GK", "DF", "MF" or "FW".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Player")
	FString CurrentRole;

	// Visible body. Mesh is assigned in the editor.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StreetFootball|Player")
	UStaticMeshComponent* BodyMesh;

	// The ball this footballer can interact with (set by match setup).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Ball")
	ABallActor* Ball;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Ball")
	void PassBall(FVector Direction);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Ball")
	void ThroughBall(FVector Direction);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Ball")
	void ShootBall(FVector Direction, float Power);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Ball")
	void Tackle();

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Ball")
	void SetHasBall(bool bNewHasBall);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Player")
	bool HasBall() const;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Player")
	void SetSprinting(bool bNewSprinting);

protected:
	void UpdateMovementSpeed();
};
