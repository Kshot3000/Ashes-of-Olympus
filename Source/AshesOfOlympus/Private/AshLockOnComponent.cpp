#include "AshLockOnComponent.h"

UAshLockOnComponent::UAshLockOnComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UAshLockOnComponent::SetOwnerState(const FVector& InLocation, const FVector& InFacing)
{
	OwnerLocation = InLocation;
	FVector Facing = InFacing;
	if (Facing.Normalize(Epsilon))
	{
		OwnerFacing = Facing;
	}
}

int32 UAshLockOnComponent::FindBestCandidate(const TArray<FAshLockOnCandidate>& Candidates, FName ExcludeId) const
{
	int32 BestIndex = INDEX_NONE;
	float BestAngle = 0.f;
	float BestDistance = 0.f;
	for (int32 Index = 0; Index < Candidates.Num(); ++Index)
	{
		const FAshLockOnCandidate& Candidate = Candidates[Index];
		if (!ExcludeId.IsNone() && Candidate.Id == ExcludeId)
		{
			continue;
		}
		if (!Candidate.bHasLineOfSight)
		{
			continue;
		}
		const FVector ToTarget = Candidate.Location - OwnerLocation;
		const float Distance = ToTarget.Size();
		if (Distance > MaxRangeCm + Epsilon)
		{
			continue;
		}
		// Angle to the facing through the dot product: a dot of
		// -1 is dead behind, 0 is 90 degrees. The front 90
		// degrees is inclusive, so dot >= -Epsilon.
		float Dot = 1.f;
		if (Distance > Epsilon)
		{
			Dot = (ToTarget / Distance).Dot(OwnerFacing);
			if (Dot < -Epsilon)
			{
				continue;
			}
		}
		// Smallest angle first (largest dot), nearest on a tie.
		if (BestIndex == INDEX_NONE || Dot > BestAngle + Epsilon ||
			(FMath::Abs(Dot - BestAngle) <= Epsilon && Distance < BestDistance))
		{
			BestIndex = Index;
			BestAngle = Dot;
			BestDistance = Distance;
		}
	}
	return BestIndex;
}

void UAshLockOnComponent::SetLocked(const FAshLockOnCandidate& Candidate)
{
	LockedCandidate = Candidate;
	bLocked = true;
	NoSightTime = 0.f;
	OnLockChanged.Broadcast(true, LockedCandidate.Id);
}

void UAshLockOnComponent::DropLock()
{
	bLocked = false;
	LockedCandidate = FAshLockOnCandidate();
	NoSightTime = 0.f;
	OnLockChanged.Broadcast(false, FName());
}

bool UAshLockOnComponent::TryLockOn(const TArray<FAshLockOnCandidate>& Candidates)
{
	if (bLocked)
	{
		return false;
	}
	const int32 BestIndex = FindBestCandidate(Candidates);
	if (BestIndex == INDEX_NONE)
	{
		return false;
	}
	SetLocked(Candidates[BestIndex]);
	return true;
}

bool UAshLockOnComponent::TrySwitchTarget(const TArray<FAshLockOnCandidate>& Candidates)
{
	if (!bLocked)
	{
		return false;
	}
	const int32 BestIndex = FindBestCandidate(Candidates, LockedCandidate.Id);
	if (BestIndex == INDEX_NONE)
	{
		return false;
	}
	SetLocked(Candidates[BestIndex]);
	return true;
}

void UAshLockOnComponent::ReleaseLock()
{
	if (bLocked)
	{
		DropLock();
	}
}

FVector UAshLockOnComponent::GetFocusLocation() const
{
	if (!bLocked)
	{
		return OwnerLocation;
	}
	if (LockedCandidate.bIsBoss)
	{
		return LockedCandidate.Location + FVector(0.f, 0.f, ChestHeightCm);
	}
	return LockedCandidate.Location;
}

void UAshLockOnComponent::Advance(float DeltaSeconds, bool bHasLineOfSight)
{
	if (!bLocked || DeltaSeconds <= 0.f)
	{
		return;
	}
	if (bHasLineOfSight)
	{
		NoSightTime = 0.f;
		return;
	}
	NoSightTime += DeltaSeconds;
	if (NoSightTime + Epsilon >= LossOfSightTimeout)
	{
		DropLock();
	}
}

void UAshLockOnComponent::SetLineOfSight(bool bInLineOfSight)
{
	bLastLineOfSight = bInLineOfSight;
}

void UAshLockOnComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Advance(DeltaTime, bLastLineOfSight);
}
