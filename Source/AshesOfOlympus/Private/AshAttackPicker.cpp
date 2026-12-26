#include "AshAttackPicker.h"

bool UAshAttackPicker::IsEligible(const FAshAttackSituation& Situation,
	const FAshAttackCandidate& Candidate)
{
	if (Candidate.CooldownRemaining > Epsilon)
	{
		return false;
	}
	const float Distance = (Situation.TargetLocation - Situation.SelfLocation).Size();
	if (Distance < Candidate.Move.MinRange - Epsilon ||
		Distance > Candidate.Move.MaxRange + Epsilon)
	{
		return false;
	}
	// Triple guard: the same move twice in a row already, so a
	// third in a row is refused. Empty ids are not a repeat.
	if (!Candidate.Move.Id.IsNone() &&
		Situation.LastMoveId == Situation.PreviousMoveId &&
		!Situation.LastMoveId.IsNone() &&
		Candidate.Move.Id == Situation.LastMoveId)
	{
		return false;
	}
	return true;
}

float UAshAttackPicker::ScoreCandidate(const FAshAttackSituation& Situation,
	const FAshAttackCandidate& Candidate)
{
	const FVector ToTarget = Situation.TargetLocation - Situation.SelfLocation;
	const float Distance = ToTarget.Size();

	// Distance: 1 at the middle of the range, 0 at either edge.
	float DistanceScore;
	const float Span = Candidate.Move.MaxRange - Candidate.Move.MinRange;
	if (Span <= Epsilon)
	{
		DistanceScore = 1.f;
	}
	else
	{
		const float Ideal = (Candidate.Move.MinRange + Candidate.Move.MaxRange) * 0.5f;
		DistanceScore = FMath::Clamp(1.f - FMath::Abs(Distance - Ideal) / Span, 0.f, 1.f);
	}

	// Angle: (dot + 1) / 2, front 1, side 0.5, behind 0.
	float AngleScore;
	if (Distance <= Epsilon)
	{
		AngleScore = 1.f; // A target on the enemy has no direction.
	}
	else if (Situation.SelfFacing.SizeSquared() <= Epsilon * Epsilon)
	{
		AngleScore = 0.5f; // No facing to measure an angle from.
	}
	else
	{
		const float Dot = (ToTarget / Distance).Dot(
			Situation.SelfFacing / Situation.SelfFacing.Size());
		AngleScore = FMath::Clamp((Dot + 1.f) * 0.5f, 0.f, 1.f);
	}

	float Score = DistanceWeight * DistanceScore + AngleWeight * AngleScore;
	if (!Candidate.Move.Id.IsNone() && Candidate.Move.Id == Situation.LastMoveId)
	{
		Score -= LastMovePenalty;
	}
	return Score;
}

TArray<int32> UAshAttackPicker::GetBestCandidates(const FAshAttackSituation& Situation,
	const TArray<FAshAttackCandidate>& Candidates, int32 MaxCount)
{
	TArray<int32> Best;
	if (MaxCount <= 0)
	{
		return Best;
	}

	// Eligible indices only, in input order. Pick the best
	// remaining one MaxCount times; a strict greater-than
	// keeps the earliest input on an exact score tie.
	TArray<int32> Eligible;
	for (int32 Index = 0; Index < Candidates.Num(); ++Index)
	{
		if (IsEligible(Situation, Candidates[Index]))
		{
			Eligible.Add(Index);
		}
	}
	for (int32 Pick = 0; Pick < MaxCount && Eligible.Num() > 0; ++Pick)
	{
		int32 BestSlot = 0;
		for (int32 Slot = 1; Slot < Eligible.Num(); ++Slot)
		{
			if (ScoreCandidate(Situation, Candidates[Eligible[Slot]]) >
				ScoreCandidate(Situation, Candidates[Eligible[BestSlot]]) + Epsilon)
			{
				BestSlot = Slot;
			}
		}
		Best.Add(Eligible[BestSlot]);
		Eligible.RemoveAt(BestSlot);
	}
	return Best;
}

bool UAshAttackPicker::PickMove(const FAshAttackSituation& Situation,
	const TArray<FAshAttackCandidate>& Candidates, FRandomStream& Random,
	FAshMoveRow& OutMove)
{
	const TArray<int32> Best = GetBestCandidates(Situation, Candidates, BestCount);
	if (Best.Num() == 0)
	{
		return false;
	}
	OutMove = Candidates[Best[Random.RandHelper(Best.Num())]].Move;
	return true;
}
