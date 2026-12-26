#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshHitboxComponent.h"
#include "AshStatsComponent.h"
#include "AshTestHelpers.h"

namespace
{
UAshStatsComponent* MakeStats(int32 MaxPoise)
{
	UAshStatsComponent* Stats = NewObject<UAshStatsComponent>();
	Stats->InitializeWithMaxima(400, 100, 60, MaxPoise);
	return Stats;
}

// Sword light 1 with the exact values of Data/moves.csv.
FAshMoveRow SwordLight1()
{
	FAshMoveRow Move;
	Move.Id = TEXT("M_SwordLight1");
	Move.Owner = TEXT("Player");
	Move.AnimTag = TEXT("SwordLight1");
	Move.WindUp = 0.35f;
	Move.Active = 0.12f;
	Move.Recovery = 0.45f;
	Move.CancelAt = 0.60f;
	Move.DamageMult = 1.0f;
	Move.PoiseDamage = 20.f;
	Move.StaminaCost = 14.f;
	return Move;
}

FAshHit MakeHit(float AttackValue, float DamageMult, float PoiseDamage)
{
	FAshHit Hit;
	Hit.MoveId = TEXT("M_SwordLight1");
	Hit.AttackValue = AttackValue;
	Hit.DamageMult = DamageMult;
	Hit.PoiseDamage = PoiseDamage;
	Hit.Direction = FVector(1.f, 0.f, 0.f);
	Hit.Element = TEXT("Physical");
	return Hit;
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshApplyHitTest,
	"System.Ashes.Hitbox.ApplyHitDamageAndPoise",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshApplyHitTest::RunTest(const FString& Parameters)
{
	// Damage goes through the document 02 formula (UAshMath), then
	// poise, then OnHitResolved -- the pipeline in document 05.
	UAshStatsComponent* Stats = MakeStats(30);
	UHitResolvedRecorder* Recorder = NewObject<UHitResolvedRecorder>();
	Stats->OnHitResolved.AddDynamic(Recorder, &UHitResolvedRecorder::HandleHitResolved);

	// Attack 100, multiplier 1.0, no defence: 100 * 1 * 100 / 100 = 100.
	Stats->ApplyHit(MakeHit(100.f, 1.0f, 20.f));
	TestEqual(TEXT("ApplyHit reduces health by the formula"), Stats->GetHealth(), 300.f, 1e-4f);
	TestEqual(TEXT("ApplyHit reduces poise"), Stats->GetPoise(), 10.f, 1e-4f);
	TestEqual(TEXT("One OnHitResolved per hit"), Recorder->EventCount, 1);
	TestEqual(TEXT("OnHitResolved carries the damage dealt"), Recorder->LastDamageDealt, 100.f, 1e-4f);
	TestEqual(TEXT("OnHitResolved carries the move"), Recorder->LastHit.MoveId, FName(TEXT("M_SwordLight1")));
	TestEqual(TEXT("OnHitResolved carries the direction"), Recorder->LastHit.Direction, FVector(1.f, 0.f, 0.f), 1e-4f);
	TestEqual(TEXT("OnHitResolved carries the element"), Recorder->LastHit.Element, FName(TEXT("Physical")));

	// Defence halves it: 100 * 1 * 100 / (100 + 100) = 50.
	Stats->SetDefence(100);
	Stats->ApplyHit(MakeHit(100.f, 1.0f, 10.f));
	TestEqual(TEXT("Defence reduces the damage"), Stats->GetHealth(), 250.f, 1e-4f);
	TestEqual(TEXT("Second hit's poise damage applies"), Stats->GetPoise(), 0.f, 1e-4f);
	TestTrue(TEXT("Poise break staggers through ApplyHit"), Stats->IsStaggered());
	TestEqual(TEXT("Two OnHitResolved events"), Recorder->EventCount, 2);

	// Elemental resistance halves again: 100 * 1 * 100 / 100 * 0.5 = 50.
	UAshStatsComponent* Resistant = MakeStats(0);
	Resistant->SetElementalResistance(0.5f);
	Resistant->ApplyHit(MakeHit(100.f, 1.0f, 0.f));
	TestEqual(TEXT("Elemental resistance reduces the damage"), Resistant->GetHealth(), 350.f, 1e-4f);

	// The DamageMult is the effective multiplier (callers fold in
	// critical 3.0 / backstab 2.5): 100 * 2.0 * 100 / 100 = 200.
	UAshStatsComponent* Doubled = MakeStats(0);
	Doubled->ApplyHit(MakeHit(100.f, 2.0f, 0.f));
	TestEqual(TEXT("DamageMult scales the damage"), Doubled->GetHealth(), 200.f, 1e-4f);

	// Dead targets take no further hits: no health change, no poise
	// change, no event.
	UAshStatsComponent* Dead = MakeStats(30);
	UHitResolvedRecorder* DeadRecorder = NewObject<UHitResolvedRecorder>();
	Dead->OnHitResolved.AddDynamic(DeadRecorder, &UHitResolvedRecorder::HandleHitResolved);
	Dead->TakeDamage(400.f);
	TestTrue(TEXT("Target is dead"), Dead->IsDead());
	Dead->ApplyHit(MakeHit(100.f, 1.0f, 20.f));
	TestEqual(TEXT("Dead target keeps zero health"), Dead->GetHealth(), 0.f, 1e-4f);
	TestEqual(TEXT("Dead target keeps its poise"), Dead->GetPoise(), 30.f, 1e-4f);
	TestEqual(TEXT("Dead target fires no hit event"), DeadRecorder->EventCount, 0);

	// Zero attack value or zero multiplier is not a hit at all.
	UAshStatsComponent* Zero = MakeStats(30);
	UHitResolvedRecorder* ZeroRecorder = NewObject<UHitResolvedRecorder>();
	Zero->OnHitResolved.AddDynamic(ZeroRecorder, &UHitResolvedRecorder::HandleHitResolved);
	Zero->ApplyHit(MakeHit(0.f, 1.0f, 20.f));
	Zero->ApplyHit(MakeHit(100.f, 0.f, 20.f));
	Zero->ApplyHit(MakeHit(-5.f, 1.0f, 20.f));
	TestEqual(TEXT("Zero or negative hits leave health alone"), Zero->GetHealth(), 400.f, 1e-4f);
	TestEqual(TEXT("Zero or negative hits leave poise alone"), Zero->GetPoise(), 30.f, 1e-4f);
	TestEqual(TEXT("Zero or negative hits fire no event"), ZeroRecorder->EventCount, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshHitboxOneHitPerSwingTest,
	"System.Ashes.Hitbox.OneHitPerSwing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshHitboxOneHitPerSwingTest::RunTest(const FString& Parameters)
{
	// One swing hits each target once, however many sweeps cross
	// it; a new swing may hit it again.
	UAshHitboxComponent* Hitbox = NewObject<UAshHitboxComponent>();
	TestNotNull(TEXT("Hitbox component created"), Hitbox);
	if (Hitbox == nullptr)
	{
		return false;
	}
	Hitbox->SetHitRadius(30.f);
	TestEqual(TEXT("Hit radius set"), Hitbox->GetHitRadius(), 30.f, 1e-4f);
	Hitbox->SetHitRadius(0.f);
	Hitbox->SetHitRadius(-1.f);
	TestEqual(TEXT("Non-positive hit radii are ignored"), Hitbox->GetHitRadius(), 30.f, 1e-4f);

	UAshStatsComponent* TargetA = MakeStats(0);
	UAshStatsComponent* TargetB = MakeStats(0);
	UAshStatsComponent* TargetFar = MakeStats(0);
	Hitbox->RegisterTarget(TEXT("A"), TargetA, FVector(100.f, 0.f, 0.f), 40.f);
	Hitbox->RegisterTarget(TEXT("B"), TargetB, FVector(200.f, 0.f, 0.f), 40.f);
	Hitbox->RegisterTarget(TEXT("Far"), TargetFar, FVector(1000.f, 0.f, 0.f), 40.f);

	// No swing: sweeps do nothing.
	TestTrue(TEXT("No swing before BeginSwing"), !Hitbox->IsSwingActive());
	TestEqual(TEXT("Sweep with no swing hits nobody"), Hitbox->PerformSweep(FVector::ZeroVector, FVector(200.f, 0.f, 0.f)).Num(), 0);
	TestEqual(TEXT("No-swing sweep deals no damage"), TargetA->GetHealth(), 400.f, 1e-4f);

	// Invalid moves do not start a swing.
	FAshMoveRow Bad = SwordLight1();
	Bad.Active = 0.f;
	TestFalse(TEXT("Move with no active time refuses a swing"), Hitbox->BeginSwing(Bad, 100.f, FVector::ZeroVector));
	TestFalse(TEXT("Refused swing stays inactive"), Hitbox->IsSwingActive());

	TestTrue(TEXT("Swing starts"), Hitbox->BeginSwing(SwordLight1(), 100.f, FVector::ZeroVector));
	TestTrue(TEXT("Swing is active"), Hitbox->IsSwingActive());
	TestEqual(TEXT("Hit count starts at zero"), Hitbox->GetHitCount(), 0);

	// Reach is HitRadius + target radius = 70. The first sweep's
	// end is 50 from A, so A is hit; B is 150 away, Far is out.
	TArray<FName> Hits = Hitbox->PerformSweep(FVector::ZeroVector, FVector(50.f, 0.f, 0.f));
	TestEqual(TEXT("First sweep hits one target"), Hits.Num(), 1);
	TestEqual(TEXT("First sweep hits A"), Hits[0], FName(TEXT("A")));
	TestEqual(TEXT("A takes 100 damage"), TargetA->GetHealth(), 300.f, 1e-4f);
	TestEqual(TEXT("B untouched by the first sweep"), TargetB->GetHealth(), 400.f, 1e-4f);
	TestTrue(TEXT("A recorded as hit this swing"), Hitbox->HasHitTarget(TEXT("A")));
	TestFalse(TEXT("B not recorded yet"), Hitbox->HasHitTarget(TEXT("B")));

	// The next sweep passes right through A again: no second hit.
	Hits = Hitbox->PerformSweep(FVector(50.f, 0.f, 0.f), FVector(100.f, 0.f, 0.f));
	TestEqual(TEXT("Second sweep hits nobody new"), Hits.Num(), 0);
	TestEqual(TEXT("A still at 300 after crossing twice"), TargetA->GetHealth(), 300.f, 1e-4f);

	// Continuing to B hits B once; Far stays untouched.
	Hits = Hitbox->PerformSweep(FVector(100.f, 0.f, 0.f), FVector(200.f, 0.f, 0.f));
	TestEqual(TEXT("Third sweep hits one target"), Hits.Num(), 1);
	TestEqual(TEXT("Third sweep hits B"), Hits[0], FName(TEXT("B")));
	TestEqual(TEXT("B takes 100 damage"), TargetB->GetHealth(), 300.f, 1e-4f);
	TestEqual(TEXT("Far target untouched"), TargetFar->GetHealth(), 400.f, 1e-4f);
	TestEqual(TEXT("Two distinct targets hit this swing"), Hitbox->GetHitCount(), 2);

	// A target off the sweep line is missed even at the same range.
	UAshStatsComponent* OffLine = MakeStats(0);
	Hitbox->RegisterTarget(TEXT("Off"), OffLine, FVector(200.f, 100.f, 0.f), 40.f);
	Hits = Hitbox->PerformSweep(FVector(200.f, 0.f, 0.f), FVector(300.f, 0.f, 0.f));
	TestEqual(TEXT("Off-line target is missed"), Hits.Num(), 0);
	TestEqual(TEXT("Off-line target takes no damage"), OffLine->GetHealth(), 400.f, 1e-4f);

	// Ending the swing stops hits, and a fresh swing may hit A
	// again.
	Hitbox->EndSwing();
	TestFalse(TEXT("Swing inactive after EndSwing"), Hitbox->IsSwingActive());
	TestTrue(TEXT("Fresh swing starts"), Hitbox->BeginSwing(SwordLight1(), 100.f, FVector::ZeroVector));
	TestEqual(TEXT("Hit count resets for the new swing"), Hitbox->GetHitCount(), 0);
	TestFalse(TEXT("A is hittable again in the new swing"), Hitbox->HasHitTarget(TEXT("A")));
	Hits = Hitbox->PerformSweep(FVector::ZeroVector, FVector(100.f, 0.f, 0.f));
	TestEqual(TEXT("New swing hits A again"), Hits.Num(), 1);
	TestEqual(TEXT("A takes the second swing's damage"), TargetA->GetHealth(), 200.f, 1e-4f);

	// SweepTo walks from the current centre and remembers the new
	// one; moving a target onto the line makes it hittable. B was
	// not hit in this swing either, and the segment to 150 is
	// within reach of both B (50 away) and the moved Far.
	TestTrue(TEXT("Moving a target succeeds"), Hitbox->SetTargetPosition(TEXT("Far"), FVector(150.f, 0.f, 0.f)));
	Hits = Hitbox->SweepTo(FVector(150.f, 0.f, 0.f));
	TestEqual(TEXT("SweepTo hits both in-reach targets"), Hits.Num(), 2);
	TestTrue(TEXT("SweepTo hits the moved target"), Hits.Contains(FName(TEXT("Far"))));
	TestTrue(TEXT("SweepTo hits B as well"), Hits.Contains(FName(TEXT("B"))));
	TestEqual(TEXT("B takes the swing's damage"), TargetB->GetHealth(), 200.f, 1e-4f);
	TestEqual(TEXT("Far takes the swing's damage"), TargetFar->GetHealth(), 300.f, 1e-4f);
	TestEqual(TEXT("SweepTo remembers the centre"), Hitbox->GetCurrentCenter(), FVector(150.f, 0.f, 0.f), 1e-4f);
	TestFalse(TEXT("Unregistering an unknown target fails"), Hitbox->SetTargetPosition(TEXT("Nope"), FVector::ZeroVector));
	Hitbox->UnregisterTarget(TEXT("Far"));
	Hits = Hitbox->PerformSweep(FVector(150.f, 0.f, 0.f), FVector(150.f, 0.f, 0.f));
	TestEqual(TEXT("Unregistered target is never hit"), Hits.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshHitboxFastSwingTest,
	"System.Ashes.Hitbox.FastSwingAt30Fps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshHitboxFastSwingTest::RunTest(const FString& Parameters)
{
	// The sweep is a segment, not a point: at 30 frames a second
	// a fast weapon jumps 100 cm a frame, and the target between
	// two frame positions must still be hit.
	UAshStatsComponent* Target = MakeStats(0);
	UAshHitboxComponent* Hitbox = NewObject<UAshHitboxComponent>();
	Hitbox->SetHitRadius(20.f);
	Hitbox->RegisterTarget(TEXT("Thin"), Target, FVector(150.f, 0.f, 0.f), 20.f);

	TestTrue(TEXT("Segment hit at its end is inclusive"), UAshHitboxComponent::SegmentHits(
		FVector::ZeroVector, FVector(100.f, 0.f, 0.f), FVector(140.f, 0.f, 0.f), 40.f));
	TestFalse(TEXT("One past the reach misses"), UAshHitboxComponent::SegmentHits(
		FVector::ZeroVector, FVector(100.f, 0.f, 0.f), FVector(141.f, 0.f, 0.f), 40.f));
	TestTrue(TEXT("Degenerate segment is a sphere check"), UAshHitboxComponent::SegmentHits(
		FVector(150.f, 0.f, 0.f), FVector(150.f, 0.f, 0.f), FVector(150.f, 0.f, 0.f), 40.f));
	TestEqual(TEXT("Distance from a point to a segment"), UAshHitboxComponent::SegmentDistance(
		FVector::ZeroVector, FVector(100.f, 0.f, 0.f), FVector(150.f, 0.f, 0.f)), 50.f, 1e-4f);

	TestTrue(TEXT("Fast swing starts"), Hitbox->BeginSwing(SwordLight1(), 100.f, FVector::ZeroVector));
	// Frame positions 0, 100, 200, 300: the target (150, radius 20
	// + hit radius 20 = 40 reach) is 50 away from every frame
	// position, so a point check would miss it entirely.
	int32 TotalHits = 0;
	FVector Position = FVector::ZeroVector;
	for (int32 Frame = 0; Frame < 3; ++Frame)
	{
		Position = FVector((Frame + 1) * 100.f, 0.f, 0.f);
		TotalHits += Hitbox->PerformSweep(Position - FVector(100.f, 0.f, 0.f), Position).Num();
	}
	TestEqual(TEXT("Fast swing hits the thin target once"), TotalHits, 1);
	TestEqual(TEXT("Thin target takes the damage"), Target->GetHealth(), 300.f, 1e-4f);
	return true;
}
