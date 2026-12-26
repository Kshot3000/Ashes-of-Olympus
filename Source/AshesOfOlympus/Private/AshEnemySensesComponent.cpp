#include "AshEnemySensesComponent.h"
#include "AshMath.h"

UAshEnemySensesComponent::UAshEnemySensesComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UAshEnemySensesComponent::SetEnemyState(const FVector& InLocation, const FVector& InFacing)
{
	SelfLocation = InLocation;
	FVector Facing = InFacing;
	if (Facing.Normalize(Epsilon))
	{
		SelfFacing = Facing;
	}
}

void UAshEnemySensesComponent::SetHomeLocation(const FVector& InLocation)
{
	HomeLocation = InLocation;
	bHasHome = true;
}

bool UAshEnemySensesComponent::IsVisible(const FAshSenseTarget& Target) const
{
	if (!Target.bHasLineOfSight)
	{
		return false;
	}
	const FVector ToTarget = Target.Location - SelfLocation;
	const float Distance = ToTarget.Size();
	if (Distance <= Epsilon)
	{
		return true;
	}
	// UAshMath works in metres, the world in centimetres.
	const float SightCm = UAshMath::SightDistanceM(Target.bCrouched, Target.bInTallWheat) * 100.f;
	if (Distance > SightCm + Epsilon)
	{
		return false;
	}
	// Cone through the dot product: a dot below cos(half-angle)
	// is outside the 100-degree cone. Inclusive at the edge.
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(SightHalfAngleDegrees));
	return (ToTarget / Distance).Dot(SelfFacing) >= MinDot - Epsilon;
}

bool UAshEnemySensesComponent::IsAudible(const FAshSenseTarget& Target) const
{
	const float Distance = (Target.Location - SelfLocation).Size();
	const float NoiseCm = UAshMath::NoiseDistanceM(Target.bCrouched, Target.bSprinting) * 100.f;
	return Distance <= NoiseCm + Epsilon;
}

bool UAshEnemySensesComponent::Sense(const FAshSenseTarget& Target)
{
	if (!IsVisible(Target) && !IsAudible(Target))
	{
		return false;
	}
	LastKnownLocation = Target.Location;
	bHasLastKnownLocation = true;
	NoContactTime = 0.f;
	if (!bAlerted)
	{
		bAlerted = true;
		OnAlertChanged.Broadcast(true);
	}
	return true;
}

void UAshEnemySensesComponent::Advance(float DeltaSeconds)
{
	if (!bAlerted || DeltaSeconds <= 0.f)
	{
		return;
	}
	if (bHasHome && (SelfLocation - HomeLocation).Size() > HomeRadiusCm + Epsilon)
	{
		GiveUp();
		return;
	}
	NoContactTime += DeltaSeconds;
	if (NoContactTime + Epsilon >= GiveUpTimeSeconds)
	{
		GiveUp();
	}
}

void UAshEnemySensesComponent::GiveUp()
{
	bAlerted = false;
	NoContactTime = 0.f;
	bHasLastKnownLocation = false;
	LastKnownLocation = FVector::ZeroVector;
	OnAlertChanged.Broadcast(false);
}

void UAshEnemySensesComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Advance(DeltaTime);
}
