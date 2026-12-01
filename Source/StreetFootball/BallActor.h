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

protected:
	virtual void BeginPlay() override;
	virtual void NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp, bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit) override;
};
