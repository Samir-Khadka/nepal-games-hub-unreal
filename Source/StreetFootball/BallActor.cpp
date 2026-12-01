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

bool ABallActor::HasWholeBallCrossedLine(float GoalLineX, float BallRadiusCm, bool bAttackingPositiveX) const
{
	// The whole ball is over the line only when its centre has crossed
	// the line by at least one ball radius.
	const float BallX = GetActorLocation().X;
	return bAttackingPositiveX
		? (BallX >= GoalLineX + BallRadiusCm)
		: (BallX <= GoalLineX - BallRadiusCm);
}

float ABallActor::GetBallRadiusCm() const
{
	if (BallCollision)
	{
		return BallCollision->GetScaledSphereRadius();
	}

	// No collision component: fall back to a real football's radius,
	// about 11 cm. (The collision sphere is larger, 22 cm, for
	// gameplay, so this default only applies when the component is
	// missing.)
	return 11.0f;
}

EGoalLineResult ABallActor::CheckGoalLine(float GoalLineX, bool bAttackingPositiveX) const
{
	const float BallRadiusCm = GetBallRadiusCm();
	if (HasWholeBallCrossedLine(GoalLineX, BallRadiusCm, bAttackingPositiveX))
	{
		return EGoalLineResult::GoalConfirmed;
	}

	// How far the ball centre is short of the line, in cm: positive
	// while the centre is still behind the line.
	const float BallX = GetActorLocation().X;
	const float ShortOfLineCm = bAttackingPositiveX ? (GoalLineX - BallX) : (BallX - GoalLineX);
	if (ShortOfLineCm > BallRadiusCm)
	{
		return EGoalLineResult::NoGoal;
	}

	// Within one radius of the line: too close to call on position alone.
	return EGoalLineResult::CheckRequired;
}

void ABallActor::NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp, bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit)
{
	Super::NotifyHit(MyComp, Other, OtherComp, bSelfMoved, HitLocation, HitNormal, NormalImpulse, Hit);
	// Goal / out-of-bounds detection is handled by trigger volumes and the
	// game mode; no action is taken here beyond the engine physics response.
}
