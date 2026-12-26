#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AshLockOnComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAshLockChanged, bool, bLocked, FName, LockedId);

// One lock-on candidate, as reported to the component. The
// world query that fills these in (range check, line-of-sight
// trace) is a character concern; the component itself works on
// plain data, so target choice and the loss-of-sight timer run
// with graphics off, like the rest of combat.
USTRUCT(BlueprintType)
struct FAshLockOnCandidate
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	FName Id;

	UPROPERTY(EditAnywhere)
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere)
	bool bIsBoss = false;

	UPROPERTY(EditAnywhere)
	bool bHasLineOfSight = true;
};

// Target choice and camera framing (document 05, M1-13).
// Document 02: lock-on holds up to 25 m, drops after 1.5 seconds
// without line of sight, and frames large bosses by the chest.
// A candidate is eligible only within range, in the front 90
// degrees of the owner's facing, and with line of sight.
// TryLockOn acquires the most centred eligible candidate (the
// nearest on an exact angle tie); TrySwitchTarget moves to the
// next eligible candidate in the same order. Advance counts the
// time without sight and drops the lock at 1.5 seconds (inclusive:
// still locked at 1.49, dropped at 1.50); restoring sight resets
// the clock. GetFocusLocation is the point the camera frames:
// the target's location, raised by ChestHeightCm for a boss,
// or the owner's location while unlocked. ChestHeightCm is an
// EditAnywhere default because document 02 gives no chest
// height, so it is a starting value, tunable without
// recompiling. Every change broadcasts OnLockChanged once.
UCLASS()
class ASHESOFOLYMPUS_API UAshLockOnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAshLockOnComponent();

	// The owner reference the eligibility check measures from.
	// A near-zero facing keeps the previous facing.
	void SetOwnerState(const FVector& InLocation, const FVector& InFacing);

	// Acquire the best eligible candidate. Refused (no change)
	// when already locked or when nothing is eligible.
	bool TryLockOn(const TArray<FAshLockOnCandidate>& Candidates);
	// Move to the next eligible candidate other than the current
	// one. Refused (lock kept) when unlocked or when no other
	// candidate is eligible.
	bool TrySwitchTarget(const TArray<FAshLockOnCandidate>& Candidates);
	void ReleaseLock();

	bool IsLocked() const { return bLocked; }
	FName GetLockedId() const { return bLocked ? LockedCandidate.Id : FName(); }
	const FAshLockOnCandidate* GetLockedCandidate() const { return bLocked ? &LockedCandidate : nullptr; }
	// The point the camera frames (see the class comment).
	FVector GetFocusLocation() const;

	// Advance the loss-of-sight clock by a simulated
	// DeltaSeconds. Non-positive time is a no-op. TickComponent
	// forwards to this with the last sight reported through
	// SetLineOfSight.
	void Advance(float DeltaSeconds, bool bHasLineOfSight);
	void SetLineOfSight(bool bInLineOfSight);

	FOnAshLockChanged OnLockChanged;

	UPROPERTY(EditAnywhere, Category = "Lock-On")
	float MaxRangeCm = 2500.f; // 25 m, document 02

	UPROPERTY(EditAnywhere, Category = "Lock-On")
	float LossOfSightTimeout = 1.5f; // seconds, document 02

	UPROPERTY(EditAnywhere, Category = "Lock-On")
	float ChestHeightCm = 150.f; // boss framing, starting value

protected:
	void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	// Best eligible candidate index in Candidates, or INDEX_NONE.
	// ExcludeId skips one candidate (the current lock, for a
	// switch). Eligibility: within MaxRangeCm, in the front 90
	// degrees, with line of sight. Order: smallest angle to the
	// facing, then nearest.
	int32 FindBestCandidate(const TArray<FAshLockOnCandidate>& Candidates, FName ExcludeId = FName()) const;
	void SetLocked(const FAshLockOnCandidate& Candidate);
	void DropLock();

	static constexpr float Epsilon = 1e-4f;

	FVector OwnerLocation = FVector::ZeroVector;
	FVector OwnerFacing = FVector(1.f, 0.f, 0.f);
	FAshLockOnCandidate LockedCandidate;
	bool bLocked = false;
	bool bLastLineOfSight = true;
	float NoSightTime = 0.f;
};
