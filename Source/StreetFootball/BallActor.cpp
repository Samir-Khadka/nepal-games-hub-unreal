// Ball implementation.
#include "BallActor.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"

ABallActor::ABallActor()
	: BallPhysicsMaterial(nullptr)
{
	PrimaryActorTick.bCanEverTick = false;

	BallCollision = CreateDefaultSubobject<USphereComponent>(TEXT("BallCollision"));
	RootComponent = BallCollision;
	BallCollision->InitSphereRadius(22.0f);
	BallCollision->SetSimulatePhysics(true);
	BallCollision->SetEnableGravity(true);
	BallCollision->SetCollisionProfileName(TEXT("PhysicsActor"));

	BallMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BallMesh"));
	BallMesh->SetupAttachment(BallCollision);
	BallMesh->SetSimulatePhysics(false);
	BallMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABallActor::BeginPlay()
{
	Super::BeginPlay();

	// The physics material is assigned in the editor, so it is only
	// known after construction. Applying it here — not in the
	// constructor, where it can only ever be null — is what makes the
	// assignment take effect.
	if (BallPhysicsMaterial)
	{
		BallCollision->SetPhysMaterialOverride(BallPhysicsMaterial);
	}
}

void ABallActor::Kick(FVector Direction, float Power)
{
	if (!BallCollision)
	{
		return;
	}

	const float ClampedPower = FMath::Clamp(Power, 0.0f, 3000.0f);
	const FVector KickDirection = Direction.GetSafeNormal();
	BallCollision->SetPhysicsLinearVelocity(FVector::ZeroVector);
	BallCollision->AddImpulse(KickDirection * ClampedPower, NAME_None, true);
}

FVector ABallActor::GetBallVelocity() const
{
	if (!BallCollision)
	{
		return FVector::ZeroVector;
	}

	return BallCollision->GetPhysicsLinearVelocity();
}

void ABallActor::NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp, bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit)
{
	Super::NotifyHit(MyComp, Other, OtherComp, bSelfMoved, HitLocation, HitNormal, NormalImpulse, Hit);
	// Goal / out-of-bounds detection is handled by trigger volumes and the
	// game mode; no action is taken here beyond the engine physics response.
}
