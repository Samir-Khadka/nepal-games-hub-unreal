// The match ball. Physics is handled by the engine; this actor only
// exposes Kick and a hit hook. The mesh and physics material are
// assigned in the editor; no asset is referenced from code.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BallActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPhysicalMaterial;

// Result of checking the ball against a goal line.
UENUM(BlueprintType)
enum class EGoalLineResult : uint8
{
	GoalConfirmed	UMETA(DisplayName = "Goal Confirmed"),
	NoGoal		UMETA(DisplayName = "No Goal"),
	CheckRequired	UMETA(DisplayName = "Check Required")
};

UCLASS()
class STREETFOOTBALL_API ABallActor : public AActor
{
	GENERATED_BODY()

public:
	ABallActor();

	// Root collision; simulates physics.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StreetFootball|Ball")
	USphereComponent* BallCollision;

	// Visible ball. Mesh is assigned in the editor.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StreetFootball|Ball")
	UStaticMeshComponent* BallMesh;

	// Optional physics material, assigned in the editor (may be null).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StreetFootball|Ball")
	UPhysicalMaterial* BallPhysicsMaterial;

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Ball")
	void Kick(FVector Direction, float Power);

	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Ball")
	FVector GetBallVelocity() const;

	// True only when the whole ball is over the goal line: the ball
	// centre has crossed the line by at least the ball radius.
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Ball")
	bool HasWholeBallCrossedLine(float GoalLineX, float BallRadiusCm, bool bAttackingPositiveX) const;

	// Radius of the ball in cm, from the collision sphere when it is
	// valid (see the .cpp for the fallback).
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Ball")
	float GetBallRadiusCm() const;

	// Check the ball against a goal line. GoalConfirmed when the whole
	// ball is over the line, NoGoal when the centre is more than one
	// radius short of the line, CheckRequired when the ball is within
	// one radius of the line (the near-line case).
	UFUNCTION(BlueprintCallable, Category = "StreetFootball|Ball")
	EGoalLineResult CheckGoalLine(float GoalLineX, bool bAttackingPositiveX) const;

protected:
	virtual void BeginPlay() override;
	virtual void NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp, bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit) override;
};
