#include "AshHitboxComponent.h"
#include "GameFramework/Actor.h"

UAshHitboxComponent::UAshHitboxComponent()
{
	// Sweeps are caller-driven; there is no time-driven update.
	PrimaryComponentTick.bCanEverTick = false;
}

float UAshHitboxComponent::SegmentDistance(const FVector& From, const FVector& To, const FVector& Point)
{
	return FMath::PointDistToSegment(Point, From, To);
}

bool UAshHitboxComponent::SegmentHits(const FVector& From, const FVector& To, const FVector& TargetCenter, float Reach)
{
	if (Reach < 0.f)
	{
		return false;
	}
	return SegmentDistance(From, To, TargetCenter) <= Reach + HitEpsilon;
}

void UAshHitboxComponent::SetHitRadius(float InHitRadius)
{
	if (InHitRadius > 0.f)
	{
		HitRadius = InHitRadius;
	}
}

bool UAshHitboxComponent::BeginSwing(const FAshMoveRow& Move, float InAttackValue, const FVector& InitialCenter,
	AActor* InAttacker)
{
	if (Move.WindUp < 0.f || Move.Active <= 0.f || Move.Recovery < 0.f)
	{
		bSwingActive = false;
		return false;
	}
	CurrentMove = Move;
	AttackValue = InAttackValue;
	CurrentCenter = InitialCenter;
	Attacker = InAttacker;
	HitTargetIds.Empty();
	bSwingActive = true;
	return true;
}

void UAshHitboxComponent::EndSwing()
{
	bSwingActive = false;
	bSwingIsCritical = false;
}

void UAshHitboxComponent::SetSwingIsCritical(bool bCritical)
{
	bSwingIsCritical = bCritical;
}

bool UAshHitboxComponent::GetCurrentMove(FAshMoveRow& OutMove) const
{
	if (!bSwingActive)
	{
		return false;
	}
	OutMove = CurrentMove;
	return true;
}

void UAshHitboxComponent::RegisterTarget(FName TargetId, UAshStatsComponent* Stats, const FVector& Position, float Radius)
{
	FAshHitboxTarget Target;
	Target.Stats = Stats;
	Target.Position = Position;
	Target.Radius = FMath::Max(0.f, Radius);
	Targets.Add(TargetId, Target);
}

void UAshHitboxComponent::UnregisterTarget(FName TargetId)
{
	Targets.Remove(TargetId);
}

bool UAshHitboxComponent::SetTargetPosition(FName TargetId, const FVector& Position)
{
	FAshHitboxTarget* Target = Targets.Find(TargetId);
	if (Target == nullptr)
	{
		return false;
	}
	Target->Position = Position;
	return true;
}

TArray<FName> UAshHitboxComponent::PerformSweep(const FVector& From, const FVector& To)
{
	TArray<FName> NewlyHit;
	if (!bSwingActive)
	{
		return NewlyHit;
	}
	for (const auto& Pair : Targets)
	{
		if (HitTargetIds.Contains(Pair.Key))
		{
			continue;
		}
		const FAshHitboxTarget& Target = Pair.Value;
		if (Target.Stats == nullptr)
		{
			continue;
		}
		if (!SegmentHits(From, To, Target.Position, HitRadius + Target.Radius))
		{
			continue;
		}

		// Direction is the sweep's travel; a stationary sweep
		// points from the centre at the target instead.
		FVector Direction = To - From;
		if (!Direction.Normalize(HitEpsilon))
		{
			Direction = Target.Position - From;
			if (!Direction.Normalize(HitEpsilon))
			{
				Direction = FVector::ForwardVector;
			}
		}

		FAshHit Hit;
		Hit.Attacker = Attacker;
		Hit.MoveId = CurrentMove.Id;
		Hit.AttackValue = AttackValue;
		Hit.DamageMult = CurrentMove.DamageMult;
		Hit.PoiseDamage = CurrentMove.PoiseDamage;
		Hit.Direction = Direction;
		Hit.Element = TEXT("Physical");
		Hit.bCanBeGuarded = CurrentMove.bCanBeGuarded;
		Hit.bCanBeParried = CurrentMove.bCanBeParried;
		// Same "Heavy" in AnimTag convention as
		// UAshCombatComponent::IsHeavyMove; the critical flag
		// comes from SetSwingIsCritical.
		Hit.bIsHeavy = CurrentMove.AnimTag.ToString().Contains(TEXT("Heavy"));
		Hit.bIsCritical = bSwingIsCritical;
		Target.Stats->ApplyHit(Hit);

		HitTargetIds.Add(Pair.Key);
		NewlyHit.Add(Pair.Key);
	}
	return NewlyHit;
}

TArray<FName> UAshHitboxComponent::SweepTo(const FVector& NewCenter)
{
	TArray<FName> NewlyHit = PerformSweep(CurrentCenter, NewCenter);
	CurrentCenter = NewCenter;
	return NewlyHit;
}
