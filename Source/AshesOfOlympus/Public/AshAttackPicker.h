#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "AshDataSubsystem.h"
#include "AshAttackPicker.generated.h"

// One move offered to the picker, with the time left on its
// cooldown as reported by the caller. The caller owns the
// cooldown timers; the picker only reads them, so it stays a
// pure function of the situation it is given.
USTRUCT(BlueprintType)
struct FAshAttackCandidate
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	FAshMoveRow Move;

	UPROPERTY(EditAnywhere)
	float CooldownRemaining = 0.f; // seconds; <= 0 means ready
};

// The situation an enemy picks an attack in. LastMoveId is the
// most recent pick and PreviousMoveId the pick before that;
// both empty means no history. Facing near zero gives a
// neutral angle score (see UAshAttackPicker::ScoreCandidate).
USTRUCT(BlueprintType)
struct FAshAttackSituation
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	FVector SelfLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere)
	FVector SelfFacing = FVector(1.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere)
	FVector TargetLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere)
	FName LastMoveId;

	UPROPERTY(EditAnywhere)
	FName PreviousMoveId;
};

// Pure function: situation in, chosen move out (document 05,
// "UAshAttackPicker"). Document 02, "Enemies: shared rules":
// score each attack on distance, angle, cooldown and what it
// did last, then choose at random among the best three. No
// enemy repeats an attack three times running.
//
// Eligibility is a hard gate, scoring is what ranks the rest:
//   - Range: the target must be inside MinRange..MaxRange
//     (inclusive), or the move cannot reach it.
//   - Cooldown: a move with CooldownRemaining > 0 cannot run.
//     Cooldown therefore excludes rather than merely lowering
//     a score.
//   - Triple guard: when LastMoveId and PreviousMoveId are
//     the same move, that move is excluded, so a third pick
//     in a row is impossible -- even when it is the only
//     candidate, in which case PickMove refuses instead.
//
// Scoring (starting values: document 02 gives no numbers):
//   Distance: 1 at the middle of MinRange..MaxRange, falling
//   linearly to 0 at either edge (1 when the range is a
//   single distance). Angle: (dot(facing, to-target) + 1) / 2,
//   so front is 1, side 0.5, behind 0; a target on the enemy
//   or a near-zero facing gives 1 and 0.5 respectively.
//   Score = DistanceWeight * distance + AngleWeight * angle,
//   minus LastMovePenalty when the move was the last pick.
// GetBestCandidates returns the eligible indices, best first
// (ties keep input order), capped at the given count;
// PickMove draws uniformly among the best three through the
// caller's FRandomStream, so a fixed seed is deterministic.
// PickMove leaves OutMove untouched when nothing is eligible.
class ASHESOFOLYMPUS_API UAshAttackPicker
{
public:
	static constexpr float DistanceWeight = 1.f;
	static constexpr float AngleWeight = 1.f;
	static constexpr float LastMovePenalty = 0.35f;
	static constexpr int32 BestCount = 3;
	static constexpr float Epsilon = 1e-4f;

	static bool IsEligible(const FAshAttackSituation& Situation,
		const FAshAttackCandidate& Candidate);

	static float ScoreCandidate(const FAshAttackSituation& Situation,
		const FAshAttackCandidate& Candidate);

	static TArray<int32> GetBestCandidates(const FAshAttackSituation& Situation,
		const TArray<FAshAttackCandidate>& Candidates, int32 MaxCount = BestCount);

	static bool PickMove(const FAshAttackSituation& Situation,
		const TArray<FAshAttackCandidate>& Candidates, FRandomStream& Random,
		FAshMoveRow& OutMove);
};
