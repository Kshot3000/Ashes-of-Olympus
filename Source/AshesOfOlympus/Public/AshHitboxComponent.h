#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AshDataSubsystem.h"
#include "AshStatsComponent.h"
#include "AshHitboxComponent.generated.h"

// Sweeps a shape along the weapon during active time (document
// 05). A swing is a segment: PerformSweep tests the distance
// from each target's centre to the whole segment between two
// frame positions, so a fast swing at 30 frames a second cannot
// pass through a target that only lies between two frame
// positions. A target is hit at most once per swing: BeginSwing
// clears the hit set, and EndSwing stops hits until the next
// swing.
//
// The component holds no owner or world state. The caller (a
// character, later) registers targets with their stats component,
// position and radius, calls BeginSwing from the move when active
// time starts, sweeps the weapon centre as it moves, and calls
// EndSwing when active time ends. The sweep segment itself
// defines reach; no separate range check is made.
//
// Hit building: each new hit becomes an FAshHit from the swing's
// move (multiplier, poise damage, guard/parry flags, and the
// heavy flag from the AnimTag "Heavy" convention), the
// attack value given to BeginSwing, and the sweep direction,
// and goes through UAshStatsComponent::ApplyHit. Targets with
// no stats component are skipped and not recorded as hit.
// A swing started by a critical attack carries the critical
// flag through SetSwingIsCritical (cleared by EndSwing), so
// hit feedback (M1-16) can use the 0.14 s tier.
class AActor;

struct FAshHitboxTarget
{
	UAshStatsComponent* Stats = nullptr;
	FVector Position = FVector::ZeroVector;
	float Radius = 0.f;
};

UCLASS(ClassGroup=(Ashes), meta=(BlueprintSpawnableComponent))
class ASHESOFOLYMPUS_API UAshHitboxComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAshHitboxComponent();

	// Pure segment tests. SegmentHits is inclusive at the reach:
	// a target exactly HitRadius + target radius from the segment
	// is hit, one unit past it is not.
	static float SegmentDistance(const FVector& From, const FVector& To, const FVector& Point);
	static bool SegmentHits(const FVector& From, const FVector& To, const FVector& TargetCenter, float Reach);

	void SetHitRadius(float InHitRadius);
	float GetHitRadius() const { return HitRadius; }

	// Start a swing for Move at AttackValue, with the weapon
	// centre at InitialCenter. Returns false and leaves the
	// component inactive for a malformed move (negative wind-up
	// or recovery, or no active time). Starting a swing clears
	// the hit set, so targets may be hit again.
	bool BeginSwing(const FAshMoveRow& Move, float InAttackValue, const FVector& InitialCenter,
		AActor* Attacker = nullptr);

	// Stop the swing: no further PerformSweep hits anything.
	// Also clears the critical flag set by SetSwingIsCritical.
	void EndSwing();

	// Flag the next swing's hits as critical (hit feedback's
	// 0.14 s tier). Set before BeginSwing; EndSwing clears it.
	void SetSwingIsCritical(bool bCritical);
	bool GetSwingIsCritical() const { return bSwingIsCritical; }

	bool IsSwingActive() const { return bSwingActive; }
	bool HasCurrentMove() const { return bSwingActive; }
	bool GetCurrentMove(FAshMoveRow& OutMove) const;
	float GetAttackValue() const { return AttackValue; }
	FVector GetCurrentCenter() const { return CurrentCenter; }

	// Register or replace a target. Radius is the target's hit
	// radius (its body sphere); Stats may be null, in which case
	// the target is skipped.
	void RegisterTarget(FName TargetId, UAshStatsComponent* Stats, const FVector& Position, float Radius);
	void UnregisterTarget(FName TargetId);
	bool SetTargetPosition(FName TargetId, const FVector& Position);

	// True when TargetId has already been hit in the current swing.
	bool HasHitTarget(FName TargetId) const { return HitTargetIds.Contains(TargetId); }
	// Distinct targets hit in the current swing.
	int32 GetHitCount() const { return HitTargetIds.Num(); }

	// Sweep the hitbox sphere from From to To and hit every
	// registered target not yet hit this swing whose centre is
	// within HitRadius + target radius of the segment. Returns
	// the ids newly hit by this sweep. With no active swing,
	// returns empty and hits nothing.
	TArray<FName> PerformSweep(const FVector& From, const FVector& To);

	// Sweep from the stored current centre to NewCenter, then
	// remember NewCenter.
	TArray<FName> SweepTo(const FVector& NewCenter);

	UPROPERTY(EditAnywhere, Category = "Hitbox")
	float HitRadius = 50.f; // cm, around the weapon centre

private:
	static constexpr float HitEpsilon = 1e-4f;

	bool bSwingActive = false;
	bool bSwingIsCritical = false;
	FAshMoveRow CurrentMove;
	float AttackValue = 0.f;
	FVector CurrentCenter = FVector::ZeroVector;
	TWeakObjectPtr<AActor> Attacker;
	TMap<FName, FAshHitboxTarget> Targets;
	TSet<FName> HitTargetIds;
};
