#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshAttackPicker.h"

namespace
{
FAshMoveRow MakeMove(const FName& Id, float MinRange, float MaxRange, float Cooldown = 0.f)
{
	FAshMoveRow Move;
	Move.Id = Id;
	Move.Owner = TEXT("Enemy");
	Move.Name = Id.ToString();
	Move.MinRange = MinRange;
	Move.MaxRange = MaxRange;
	Move.Cooldown = Cooldown;
	return Move;
}

FAshAttackCandidate MakeCandidate(const FName& Id, float MinRange, float MaxRange,
	float CooldownRemaining = 0.f, float Cooldown = 0.f)
{
	FAshAttackCandidate Candidate;
	Candidate.Move = MakeMove(Id, MinRange, MaxRange, Cooldown);
	Candidate.CooldownRemaining = CooldownRemaining;
	return Candidate;
}

// Enemy at the origin facing +X, target on +X unless Target is given.
FAshAttackSituation SituationAt(const FVector& Target, const FName& Last = FName(),
	const FName& Previous = FName())
{
	FAshAttackSituation Situation;
	Situation.SelfLocation = FVector::ZeroVector;
	Situation.SelfFacing = FVector(1.f, 0.f, 0.f);
	Situation.TargetLocation = Target;
	Situation.LastMoveId = Last;
	Situation.PreviousMoveId = Previous;
	return Situation;
}

FVector LocationAt(float AngleDegrees, float DistanceCm)
{
	const float Rad = FMath::DegreesToRadians(AngleDegrees);
	return FVector(FMath::Cos(Rad) * DistanceCm, FMath::Sin(Rad) * DistanceCm, 0.f);
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshAttackPickerScoreTest,
	"System.Ashes.AttackPicker.Scoring",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshAttackPickerScoreTest::RunTest(const FString& Parameters)
{
	// Distance: a move scores 1 at the middle of its range and
	// falls linearly to 0 at either edge. At 100 cm the 0-200
	// move is ideal (1.0); at 200 cm it is at its edge (0.5).
	const FAshAttackCandidate Short = MakeCandidate(TEXT("A_Short"), 0.f, 200.f);
	TestEqual(TEXT("Ideal distance scores 1, plus angle 1"),
		UAshAttackPicker::ScoreCandidate(SituationAt(FVector(100.f, 0.f, 0.f)), Short), 2.f, 1e-4f);
	TestEqual(TEXT("Edge distance scores 0.5, plus angle 1"),
		UAshAttackPicker::ScoreCandidate(SituationAt(FVector(200.f, 0.f, 0.f)), Short), 1.5f, 1e-4f);
	TestEqual(TEXT("Zero distance scores 0.5, plus angle 1"),
		UAshAttackPicker::ScoreCandidate(SituationAt(FVector::ZeroVector), Short), 1.5f, 1e-4f);

	// Angle: front (dot 1) adds 1, side (dot 0) adds 0.5, behind
	// (dot -1) adds 0. All at the ideal distance of the 0-400 move.
	const FAshAttackCandidate Wide = MakeCandidate(TEXT("A_Wide"), 0.f, 400.f);
	TestEqual(TEXT("Target ahead scores the full angle"),
		UAshAttackPicker::ScoreCandidate(SituationAt(FVector(200.f, 0.f, 0.f)), Wide), 2.f, 1e-4f);
	TestEqual(TEXT("Target sideways scores half the angle"),
		UAshAttackPicker::ScoreCandidate(SituationAt(LocationAt(90.f, 200.f)), Wide), 1.5f, 1e-4f);
	TestEqual(TEXT("Target behind scores no angle"),
		UAshAttackPicker::ScoreCandidate(SituationAt(FVector(-200.f, 0.f, 0.f)), Wide), 1.f, 1e-4f);

	// A near-zero facing is neutral (angle score 0.5), not a crash.
	FAshAttackSituation NoFacing = SituationAt(FVector(200.f, 0.f, 0.f));
	NoFacing.SelfFacing = FVector::ZeroVector;
	TestEqual(TEXT("Near-zero facing gives a neutral angle score"),
		UAshAttackPicker::ScoreCandidate(NoFacing, Wide), 1.5f, 1e-4f);

	// What it did last: the most recent pick is penalised by
	// 0.35; the pick before that is not.
	TestEqual(TEXT("Last pick is penalised"),
		UAshAttackPicker::ScoreCandidate(
			SituationAt(FVector(200.f, 0.f, 0.f), TEXT("A_Wide")), Wide), 1.65f, 1e-4f);
	TestEqual(TEXT("Previous pick alone is not penalised"),
		UAshAttackPicker::ScoreCandidate(
			SituationAt(FVector(200.f, 0.f, 0.f), FName(), TEXT("A_Wide")), Wide), 2.f, 1e-4f);
	TestEqual(TEXT("A different last pick is not penalised"),
		UAshAttackPicker::ScoreCandidate(
			SituationAt(FVector(200.f, 0.f, 0.f), TEXT("A_Other")), Wide), 2.f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshAttackPickerEligibilityTest,
	"System.Ashes.AttackPicker.Eligibility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshAttackPickerEligibilityTest::RunTest(const FString& Parameters)
{
	const FAshAttackCandidate Short = MakeCandidate(TEXT("A_Short"), 100.f, 200.f);

	// Range edges are inclusive.
	TestTrue(TEXT("At MinRange is eligible"),
		UAshAttackPicker::IsEligible(SituationAt(FVector(100.f, 0.f, 0.f)), Short));
	TestTrue(TEXT("At MaxRange is eligible"),
		UAshAttackPicker::IsEligible(SituationAt(FVector(200.f, 0.f, 0.f)), Short));
	TestFalse(TEXT("1 cm below MinRange is not eligible"),
		UAshAttackPicker::IsEligible(SituationAt(FVector(99.f, 0.f, 0.f)), Short));
	TestFalse(TEXT("1 cm above MaxRange is not eligible"),
		UAshAttackPicker::IsEligible(SituationAt(FVector(201.f, 0.f, 0.f)), Short));

	// Cooldown: any positive remaining time excludes; zero or
	// negative (overdue) is ready.
	TestFalse(TEXT("On cooldown is not eligible"),
		UAshAttackPicker::IsEligible(SituationAt(FVector(150.f, 0.f, 0.f)),
			MakeCandidate(TEXT("A_Short"), 100.f, 200.f, 0.01f)));
	TestTrue(TEXT("Zero cooldown remaining is eligible"),
		UAshAttackPicker::IsEligible(SituationAt(FVector(150.f, 0.f, 0.f)),
			MakeCandidate(TEXT("A_Short"), 100.f, 200.f, 0.f)));
	TestTrue(TEXT("Negative cooldown remaining is eligible"),
		UAshAttackPicker::IsEligible(SituationAt(FVector(150.f, 0.f, 0.f)),
			MakeCandidate(TEXT("A_Short"), 100.f, 200.f, -1.f)));

	// The triple guard: two picks of the same move in a row make
	// a third ineligible, but two different picks do not.
	TestFalse(TEXT("Third consecutive pick is ineligible"),
		UAshAttackPicker::IsEligible(
			SituationAt(FVector(150.f, 0.f, 0.f), TEXT("A_Short"), TEXT("A_Short")), Short));
	TestTrue(TEXT("Last and previous different is eligible"),
		UAshAttackPicker::IsEligible(
			SituationAt(FVector(150.f, 0.f, 0.f), TEXT("A_Short"), TEXT("A_Other")), Short));
	TestTrue(TEXT("Only one previous pick is eligible"),
		UAshAttackPicker::IsEligible(
			SituationAt(FVector(150.f, 0.f, 0.f), TEXT("A_Short")), Short));
	TestTrue(TEXT("Empty history is eligible"),
		UAshAttackPicker::IsEligible(SituationAt(FVector(150.f, 0.f, 0.f)), Short));

	// The triple guard never touches a move with no Id: empty
	// history is not a repeat of anything.
	FAshAttackCandidate NoId = MakeCandidate(FName(), 0.f, 400.f);
	TestTrue(TEXT("Unnamed move is eligible with empty history"),
		UAshAttackPicker::IsEligible(SituationAt(FVector(200.f, 0.f, 0.f)), NoId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshAttackPickerBestThreeTest,
	"System.Ashes.AttackPicker.BestThree",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshAttackPickerBestThreeTest::RunTest(const FString& Parameters)
{
	// Five moves, all ideal at 200 cm and facing the target, so
	// every score ties at 2.0: the best three are the first
	// three in input order.
	TArray<FAshAttackCandidate> Tied;
	for (int32 I = 0; I < 5; ++I)
	{
		Tied.Add(MakeCandidate(*FString::Printf(TEXT("A_%d"), I), 0.f, 400.f));
	}
	const TArray<int32> BestThree = UAshAttackPicker::GetBestCandidates(
		SituationAt(FVector(200.f, 0.f, 0.f)), Tied);
	TestEqual(TEXT("Best three has three entries"), BestThree.Num(), 3);
	TestEqual(TEXT("Best three[0] is input 0"), BestThree[0], 0);
	TestEqual(TEXT("Best three[1] is input 1"), BestThree[1], 1);
	TestEqual(TEXT("Best three[2] is input 2"), BestThree[2], 2);

	TestEqual(TEXT("MaxCount 2 returns two"),
		UAshAttackPicker::GetBestCandidates(SituationAt(FVector(200.f, 0.f, 0.f)), Tied, 2).Num(), 2);
	TestEqual(TEXT("MaxCount above the count returns all five"),
		UAshAttackPicker::GetBestCandidates(SituationAt(FVector(200.f, 0.f, 0.f)), Tied, 10).Num(), 5);

	// Ineligible candidates (on cooldown, out of range) are
	// skipped before the top three are taken.
	TArray<FAshAttackCandidate> Mixed;
	Mixed.Add(MakeCandidate(TEXT("A_Cooling"), 0.f, 400.f, 1.f));
	Mixed.Add(MakeCandidate(TEXT("A_Far"), 300.f, 400.f));
	Mixed.Add(MakeCandidate(TEXT("A_Ok1"), 0.f, 400.f));
	Mixed.Add(MakeCandidate(TEXT("A_Ok2"), 0.f, 400.f));
	Mixed.Add(MakeCandidate(TEXT("A_Ok3"), 0.f, 400.f));
	const TArray<int32> MixedBest = UAshAttackPicker::GetBestCandidates(
		SituationAt(FVector(200.f, 0.f, 0.f)), Mixed);
	TestEqual(TEXT("Ineligible candidates do not take best-three slots"), MixedBest.Num(), 3);
	TestEqual(TEXT("First eligible is at input 2"), MixedBest[0], 2);
	TestEqual(TEXT("Second eligible is at input 3"), MixedBest[1], 3);
	TestEqual(TEXT("Third eligible is at input 4"), MixedBest[2], 4);

	// Scoring reorders: at 100 cm the 0-200 move is ideal
	// (2.0) and the 0-400 move is at half distance score (1.5).
	TArray<FAshAttackCandidate> Scored;
	Scored.Add(MakeCandidate(TEXT("A_Wide"), 0.f, 400.f));
	Scored.Add(MakeCandidate(TEXT("A_Short"), 0.f, 200.f));
	const TArray<int32> ScoredBest = UAshAttackPicker::GetBestCandidates(
		SituationAt(FVector(100.f, 0.f, 0.f)), Scored);
	TestEqual(TEXT("Ideal move beats the wide move"), ScoredBest[0], 1);

	// The last-pick penalty reorders an otherwise tied pair.
	TArray<FAshAttackCandidate> Penalised;
	Penalised.Add(MakeCandidate(TEXT("A_Last"), 0.f, 400.f));
	Penalised.Add(MakeCandidate(TEXT("A_Fresh"), 0.f, 400.f));
	const TArray<int32> PenalisedBest = UAshAttackPicker::GetBestCandidates(
		SituationAt(FVector(200.f, 0.f, 0.f), TEXT("A_Last")), Penalised);
	TestEqual(TEXT("Fresh move beats the last pick"), PenalisedBest[0], 1);

	// No eligible candidate gives an empty best list.
	TestEqual(TEXT("Empty input gives an empty best list"),
		UAshAttackPicker::GetBestCandidates(SituationAt(FVector(200.f, 0.f, 0.f)), TArray<FAshAttackCandidate>()).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshAttackPickerPickTest,
	"System.Ashes.AttackPicker.Pick",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshAttackPickerPickTest::RunTest(const FString& Parameters)
{
	FRandomStream Random(12345);

	// No choice: empty input, all on cooldown, and the single
	// candidate blocked by the triple guard all refuse, and
	// leave OutMove untouched.
	FAshMoveRow Out = MakeMove(TEXT("SENTINEL"), 0.f, 0.f);
	TestFalse(TEXT("Empty input refuses"),
		UAshAttackPicker::PickMove(SituationAt(FVector(200.f, 0.f, 0.f)),
			TArray<FAshAttackCandidate>(), Random, Out));
	TestEqual(TEXT("Refusal leaves OutMove unchanged"), Out.Id, TEXT("SENTINEL"));

	TArray<FAshAttackCandidate> Cooling;
	Cooling.Add(MakeCandidate(TEXT("A_Cooling"), 0.f, 400.f, 2.f));
	TestFalse(TEXT("All on cooldown refuses"),
		UAshAttackPicker::PickMove(SituationAt(FVector(200.f, 0.f, 0.f)), Cooling, Random, Out));
	TestEqual(TEXT("Cooldown refusal leaves OutMove unchanged"), Out.Id, TEXT("SENTINEL"));

	TArray<FAshAttackCandidate> Single;
	Single.Add(MakeCandidate(TEXT("A_Only"), 0.f, 400.f));
	TestFalse(TEXT("Third repeat of the only move refuses"),
		UAshAttackPicker::PickMove(
			SituationAt(FVector(200.f, 0.f, 0.f), TEXT("A_Only"), TEXT("A_Only")),
			Single, Random, Out));
	TestEqual(TEXT("Triple refusal leaves OutMove unchanged"), Out.Id, TEXT("SENTINEL"));
	TestTrue(TEXT("Second repeat of the only move is allowed"),
		UAshAttackPicker::PickMove(
			SituationAt(FVector(200.f, 0.f, 0.f), TEXT("A_Only")), Single, Random, Out));
	TestEqual(TEXT("Second repeat returns the only move"), Out.Id, TEXT("A_Only"));

	// With two candidates and the first blocked by the triple
	// guard, the other is the only choice, whatever the draw.
	TArray<FAshAttackCandidate> Pair;
	Pair.Add(MakeCandidate(TEXT("A_First"), 0.f, 400.f));
	Pair.Add(MakeCandidate(TEXT("A_Second"), 0.f, 400.f));
	TestTrue(TEXT("Pair pick succeeds"),
		UAshAttackPicker::PickMove(
			SituationAt(FVector(200.f, 0.f, 0.f), TEXT("A_First"), TEXT("A_First")),
			Pair, Random, Out));
	TestEqual(TEXT("Blocked first leaves only the second"), Out.Id, TEXT("A_Second"));

	// A picked move goes on cooldown and is not picked again
	// until its remaining time is cleared.
	TArray<FAshAttackCandidate> Two;
	Two.Add(MakeCandidate(TEXT("A_One"), 0.f, 400.f, 0.f, 2.f));
	Two.Add(MakeCandidate(TEXT("A_Two"), 0.f, 400.f, 0.f, 2.f));
	TestTrue(TEXT("First pick succeeds"),
		UAshAttackPicker::PickMove(SituationAt(FVector(200.f, 0.f, 0.f)), Two, Random, Out));
	const FName FirstPicked = Out.Id;
	// Put the picked move on cooldown for its Cooldown seconds.
	for (FAshAttackCandidate& Candidate : Two)
	{
		if (Candidate.Move.Id == FirstPicked)
		{
			Candidate.CooldownRemaining = Candidate.Move.Cooldown;
		}
	}
	TestTrue(TEXT("Second pick succeeds with one on cooldown"),
		UAshAttackPicker::PickMove(SituationAt(FVector(200.f, 0.f, 0.f)), Two, Random, Out));
	TestNotEqual(TEXT("On-cooldown move is not picked again"), Out.Id, FirstPicked);

	// Random choice stays inside the best three: five tied
	// candidates, a thousand draws, only the first three ever
	// come out, and all three do come out.
	TArray<FAshAttackCandidate> Five;
	for (int32 I = 0; I < 5; ++I)
	{
		Five.Add(MakeCandidate(*FString::Printf(TEXT("A_%d"), I), 0.f, 400.f));
	}
	TSet<FName> Seen;
	FRandomStream Draws(777);
	for (int32 I = 0; I < 1000; ++I)
	{
		FAshMoveRow Picked;
		TestTrue(TEXT("Draw succeeds"), UAshAttackPicker::PickMove(
			SituationAt(FVector(200.f, 0.f, 0.f)), Five, Draws, Picked));
		Seen.Add(Picked.Id);
		TestTrue(TEXT("Draw is one of the best three"),
			Picked.Id == TEXT("A_0") || Picked.Id == TEXT("A_1") || Picked.Id == TEXT("A_2"));
	}
	TestEqual(TEXT("All three best moves are drawn"), Seen.Num(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshAttackPickerNoTripleTest,
	"System.Ashes.AttackPicker.NoTriple",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshAttackPickerNoTripleTest::RunTest(const FString& Parameters)
{
	// The backlog check: 10,000 simulated choices never give
	// the same attack three times running. History is shifted
	// after every pick, exactly as a caller would do it.
	TArray<FAshAttackCandidate> Candidates;
	for (int32 I = 0; I < 4; ++I)
	{
		Candidates.Add(MakeCandidate(*FString::Printf(TEXT("A_%d"), I), 0.f, 400.f));
	}
	FRandomStream Random(20261226);
	FName Last;
	FName Previous;
	int32 MaxRun = 0;
	int32 CurrentRun = 0;
	FName CurrentId;
	TSet<FName> Seen;
	for (int32 I = 0; I < 10000; ++I)
	{
		FAshMoveRow Picked;
		TestTrue(TEXT("Simulation pick succeeds"),
			UAshAttackPicker::PickMove(SituationAt(FVector(200.f, 0.f, 0.f), Last, Previous),
				Candidates, Random, Picked));
		Seen.Add(Picked.Id);
		if (Picked.Id == CurrentId)
		{
			++CurrentRun;
		}
		else
		{
			CurrentId = Picked.Id;
			CurrentRun = 1;
		}
		MaxRun = FMath::Max(MaxRun, CurrentRun);
		Previous = Last;
		Last = Picked.Id;
	}
	TestTrue(TEXT("Max run is at most two"), MaxRun <= 2);
	TestTrue(TEXT("Simulation varies its choices"), Seen.Num() >= 2);
	return true;
}
