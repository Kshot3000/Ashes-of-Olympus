#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshHitFeedbackComponent.h"
#include "AshHitboxComponent.h"
#include "AshPlayerCharacter.h"
#include "AshStatsComponent.h"
#include "AshTestHelpers.h"

namespace
{
UAshStatsComponent* MakeStats(int32 MaxPoise)
{
	// 2000 HP: the three-hit sequence below deals 550 damage, so
	// the target must survive it to keep firing OnHitResolved.
	UAshStatsComponent* Stats = NewObject<UAshStatsComponent>();
	Stats->InitializeWithMaxima(2000, 100, 60, MaxPoise);
	return Stats;
}

FAshHit MakeHit(bool bHeavy, bool bCritical, float AttackValue = 100.f, float DamageMult = 1.f)
{
	FAshHit Hit;
	Hit.MoveId = TEXT("M_SwordLight1");
	Hit.Attacker = nullptr;
	Hit.AttackValue = AttackValue;
	Hit.DamageMult = DamageMult;
	Hit.PoiseDamage = 20.f;
	Hit.Direction = FVector(1.f, 0.f, 0.f);
	Hit.Element = TEXT("Physical");
	Hit.bIsHeavy = bHeavy;
	Hit.bIsCritical = bCritical;
	return Hit;
}

FAshMoveRow SwordHeavy()
{
	FAshMoveRow Move;
	Move.Id = TEXT("M_SwordHeavy");
	Move.Owner = TEXT("Player");
	Move.AnimTag = TEXT("SwordHeavy");
	Move.WindUp = 0.55f;
	Move.Active = 0.14f;
	Move.Recovery = 0.65f;
	Move.CancelAt = 0.95f;
	Move.DamageMult = 1.50f;
	Move.PoiseDamage = 38.f;
	Move.StaminaCost = 22.f;
	return Move;
}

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
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshHitStopTest,
	"System.Ashes.Feedback.HitStopByTier",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshHitStopTest::RunTest(const FString& Parameters)
{
	// Classification: critical wins over heavy, heavy over light.
	// The hit-stop durations are document 02's, via UAshMath.
	TestEqual(TEXT("Plain hit is light"), UAshHitFeedbackComponent::ClassifyHit(MakeHit(false, false)),
		EAshHitTier::Light);
	TestEqual(TEXT("Heavy flag is heavy"), UAshHitFeedbackComponent::ClassifyHit(MakeHit(true, false)),
		EAshHitTier::Heavy);
	TestEqual(TEXT("Critical flag is critical"), UAshHitFeedbackComponent::ClassifyHit(MakeHit(false, true)),
		EAshHitTier::Critical);
	TestEqual(TEXT("Critical beats heavy"), UAshHitFeedbackComponent::ClassifyHit(MakeHit(true, true)),
		EAshHitTier::Critical);

	UAshHitFeedbackComponent* Feedback = NewObject<UAshHitFeedbackComponent>();
	TestEqual(TEXT("No hit-stop before a hit"), Feedback->GetHitStopRemaining(), 0.f, 1e-4f);
	TestFalse(TEXT("Not hit-stopped before a hit"), Feedback->IsHitStopped());

	Feedback->HandleHitResolved(MakeHit(false, false), 100.f);
	TestEqual(TEXT("Light hit-stop is 0.05 s"), Feedback->GetHitStopRemaining(), 0.05f, 1e-4f);
	TestTrue(TEXT("Hit-stopped inside the window"), Feedback->IsHitStopped());
	Feedback->Advance(0.f);
	Feedback->Advance(-1.f);
	TestEqual(TEXT("Non-positive Advance is a no-op"), Feedback->GetHitStopRemaining(), 0.05f, 1e-4f);
	Feedback->Advance(0.049f);
	TestTrue(TEXT("Still hit-stopped at 0.049 s"), Feedback->IsHitStopped());
	Feedback->Advance(0.001f);
	TestEqual(TEXT("Hit-stop ends at 0.05 s"), Feedback->GetHitStopRemaining(), 0.f, 1e-4f);
	TestFalse(TEXT("Not hit-stopped at 0.05 s"), Feedback->IsHitStopped());

	Feedback->HandleHitResolved(MakeHit(true, false), 150.f);
	TestEqual(TEXT("Heavy hit-stop is 0.09 s"), Feedback->GetHitStopRemaining(), 0.09f, 1e-4f);
	// A lighter hit landing during a heavy one must not shorten it.
	Feedback->HandleHitResolved(MakeHit(false, false), 100.f);
	TestEqual(TEXT("Light hit during heavy keeps 0.09 s"), Feedback->GetHitStopRemaining(), 0.09f, 1e-4f);
	Feedback->Advance(0.09f);
	TestEqual(TEXT("Heavy hit-stop ends at 0.09 s"), Feedback->GetHitStopRemaining(), 0.f, 1e-4f);

	Feedback->HandleHitResolved(MakeHit(false, true), 300.f);
	TestEqual(TEXT("Critical hit-stop is 0.14 s"), Feedback->GetHitStopRemaining(), 0.14f, 1e-4f);
	Feedback->Advance(0.139f);
	TestTrue(TEXT("Still hit-stopped at 0.139 s"), Feedback->IsHitStopped());
	Feedback->Advance(0.001f);
	TestFalse(TEXT("Critical hit-stop ends at 0.14 s"), Feedback->IsHitStopped());

	// Disabled hit-stop: no timer at all.
	Feedback->bHitStopEnabled = false;
	Feedback->HandleHitResolved(MakeHit(true, true), 300.f);
	TestEqual(TEXT("Disabled hit-stop sets no timer"), Feedback->GetHitStopRemaining(), 0.f, 1e-4f);
	TestFalse(TEXT("Disabled hit-stop is never hit-stopped"), Feedback->IsHitStopped());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshShakeAndRumbleTest,
	"System.Ashes.Feedback.ShakeAndRumble",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshShakeAndRumbleTest::RunTest(const FString& Parameters)
{
	UAshHitFeedbackComponent* Feedback = NewObject<UAshHitFeedbackComponent>();

	// Light hits shake nothing, but rumble for the hit-stop.
	Feedback->HandleHitResolved(MakeHit(false, false), 100.f);
	TestEqual(TEXT("Light hit shakes nothing"), Feedback->GetShakeAmplitude(), 0.f, 1e-4f);
	TestEqual(TEXT("Light rumble lasts the hit-stop"), Feedback->GetRumbleRemaining(), 0.05f, 1e-4f);
	TestEqual(TEXT("Light rumble strength"), Feedback->GetRumbleStrength(), 0.3f, 1e-4f);
	Feedback->Advance(0.05f);
	TestEqual(TEXT("Rumble ends with the hit-stop"), Feedback->GetRumbleStrength(), 0.f, 1e-4f);

	// Heavy hits shake small and rumble louder.
	Feedback->HandleHitResolved(MakeHit(true, false), 150.f);
	TestEqual(TEXT("Heavy shake at full strength"), Feedback->GetShakeAmplitude(), 0.35f, 1e-4f);
	TestEqual(TEXT("Heavy rumble strength"), Feedback->GetRumbleStrength(), 0.6f, 1e-4f);
	Feedback->Advance(0.125f); // half of the 0.25 s shake
	TestEqual(TEXT("Shake fades linearly"), Feedback->GetShakeAmplitude(), 0.175f, 1e-4f);
	Feedback->Advance(0.125f);
	TestEqual(TEXT("Shake ends after its duration"), Feedback->GetShakeAmplitude(), 0.f, 1e-4f);

	// Critical hits shake large (the document's boss-slam end).
	Feedback->HandleHitResolved(MakeHit(false, true), 300.f);
	TestEqual(TEXT("Critical shake is the large one"), Feedback->GetShakeAmplitude(), 1.0f, 1e-4f);
	TestEqual(TEXT("Critical rumble strength"), Feedback->GetRumbleStrength(), 1.0f, 1e-4f);

	// The options slider scales shake; zero turns it off.
	Feedback->SetShakeScale(0.5f);
	Feedback->HandleHitResolved(MakeHit(true, false), 150.f);
	TestEqual(TEXT("Shake scale halves the amplitude"), Feedback->GetShakeAmplitude(), 0.175f, 1e-4f);
	Feedback->SetShakeScale(2.f);
	TestEqual(TEXT("Shake scale clamps at 1"), Feedback->GetShakeScale(), 1.f, 1e-4f);
	Feedback->SetShakeScale(-1.f);
	TestEqual(TEXT("Shake scale clamps at 0"), Feedback->GetShakeScale(), 0.f, 1e-4f);
	Feedback->HandleHitResolved(MakeHit(false, true), 300.f);
	TestEqual(TEXT("Shake scale 0 turns shake off"), Feedback->GetShakeAmplitude(), 0.f, 1e-4f);
	Feedback->SetShakeScale(1.f);

	// Disabled shake / rumble: their state stays at zero, but
	// hit-stop still runs.
	Feedback->Advance(1.f); // drain the critical freeze above
	Feedback->bShakeEnabled = false;
	Feedback->bRumbleEnabled = false;
	Feedback->HandleHitResolved(MakeHit(true, false), 150.f);
	TestEqual(TEXT("Disabled shake stays at zero"), Feedback->GetShakeAmplitude(), 0.f, 1e-4f);
	TestEqual(TEXT("Disabled rumble stays at zero"), Feedback->GetRumbleStrength(), 0.f, 1e-4f);
	TestEqual(TEXT("Hit-stop still runs with shake/rumble off"), Feedback->GetHitStopRemaining(), 0.09f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshFeedbackDoesNotChangeOutcomeTest,
	"System.Ashes.Feedback.DoesNotChangeOutcome",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshFeedbackDoesNotChangeOutcomeTest::RunTest(const FString& Parameters)
{
	// The same three hits on a bare stats component and on one
	// with feedback attached and enabled: health and poise must
	// be identical. Feedback listens to OnHitResolved; it never
	// feeds back into the outcome.
	UAshStatsComponent* Bare = MakeStats(100);
	UAshStatsComponent* WithFeedback = MakeStats(100);
	UAshHitFeedbackComponent* Feedback = NewObject<UAshHitFeedbackComponent>();
	UHitFeedbackRecorder* Recorder = NewObject<UHitFeedbackRecorder>();
	Feedback->OnHitFeedback.AddDynamic(Recorder, &UHitFeedbackRecorder::HandleHitFeedback);
	Feedback->AttachToStats(WithFeedback);

	const FAshHit Hits[3] = { MakeHit(false, false), MakeHit(true, false, 100.f, 1.5f), MakeHit(false, true, 100.f, 3.0f) };
	for (const FAshHit& Hit : Hits)
	{
		Bare->ApplyHit(Hit);
		WithFeedback->ApplyHit(Hit);
	}
	// 100 + 150 + 300 through the damage formula (defence 0).
	TestEqual(TEXT("Feedback target health"), WithFeedback->GetHealth(), Bare->GetHealth(), 1e-4f);
	TestEqual(TEXT("Feedback target poise"), WithFeedback->GetPoise(), Bare->GetPoise(), 1e-4f);
	TestEqual(TEXT("Feedback heard every landed hit"), Feedback->GetFeedbackCount(), 3);
	TestEqual(TEXT("Presentation hook fired per hit (sound/sparks/flinch)"), Recorder->EventCount, 3);
	TestEqual(TEXT("Presentation hook carries the last tier"), Recorder->LastTier, EAshHitTier::Critical);
	TestEqual(TEXT("Presentation hook carries the damage"), Recorder->LastDamageDealt, 300.f, 1e-4f);

	// Turning all feedback off changes nothing either: the next
	// hit lands identically and no hook fires.
	Feedback->bFeedbackEnabled = false;
	Bare->ApplyHit(MakeHit(false, false));
	WithFeedback->ApplyHit(MakeHit(false, false));
	TestEqual(TEXT("Disabled feedback: health identical"), WithFeedback->GetHealth(), Bare->GetHealth(), 1e-4f);
	TestEqual(TEXT("Disabled feedback: poise identical"), WithFeedback->GetPoise(), Bare->GetPoise(), 1e-4f);
	TestEqual(TEXT("Disabled feedback: no hook"), Recorder->EventCount, 3);
	TestEqual(TEXT("Disabled feedback: count frozen"), Feedback->GetFeedbackCount(), 3);

	// With only the sound/sparks hook off, hit-stop still runs.
	Feedback->bFeedbackEnabled = true;
	Feedback->bSoundAndSparksEnabled = false;
	Feedback->Advance(1.f); // drain the critical freeze above
	WithFeedback->ApplyHit(MakeHit(true, false, 100.f, 1.5f));
	TestEqual(TEXT("Sound/sparks off: hook silent"), Recorder->EventCount, 3);
	TestEqual(TEXT("Sound/sparks off: hit-stop still runs"), Feedback->GetHitStopRemaining(), 0.09f, 1e-4f);

	// A hit on a dead target fires no OnHitResolved, so the
	// feedback hears nothing.
	UAshStatsComponent* Dead = MakeStats(0);
	UAshHitFeedbackComponent* DeadFeedback = NewObject<UAshHitFeedbackComponent>();
	DeadFeedback->AttachToStats(Dead);
	Dead->TakeDamage(2000.f);
	Dead->ApplyHit(MakeHit(true, false, 100.f, 1.5f));
	TestEqual(TEXT("Dead target: feedback hears nothing"), DeadFeedback->GetFeedbackCount(), 0);
	TestEqual(TEXT("Dead target: no hit-stop"), DeadFeedback->GetHitStopRemaining(), 0.f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshFeedbackWiringTest,
	"System.Ashes.Feedback.Wiring",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshFeedbackWiringTest::RunTest(const FString& Parameters)
{
	// AAshCharacterBase creates the feedback component and
	// attaches it to the stats component, so a hit on the
	// character's stats starts hit-stop with no extra wiring.
	AAshPlayerCharacter* Player = NewObject<AAshPlayerCharacter>();
	TestNotNull(TEXT("Feedback component created"), Player->GetAshHitFeedbackComponent());
	TestNotNull(TEXT("Stats component created"), Player->GetAshStatsComponent());
	if (Player->GetAshHitFeedbackComponent() == nullptr || Player->GetAshStatsComponent() == nullptr)
	{
		return false;
	}
	Player->GetAshStatsComponent()->InitializeWithMaxima(400, 100, 60, 30);
	Player->GetAshStatsComponent()->ApplyHit(MakeHit(true, false, 100.f, 1.5f));
	TestEqual(TEXT("Hit on character stats starts heavy hit-stop"),
		Player->GetAshHitFeedbackComponent()->GetHitStopRemaining(), 0.09f, 1e-4f);

	// The hitbox flags heavy swings from the AnimTag convention,
	// so a heavy swing through a registered target drives the
	// same feedback path.
	UAshStatsComponent* Target = MakeStats(100);
	UAshHitFeedbackComponent* TargetFeedback = NewObject<UAshHitFeedbackComponent>();
	TargetFeedback->AttachToStats(Target);
	UAshHitboxComponent* Hitbox = NewObject<UAshHitboxComponent>();
	Hitbox->RegisterTarget(TEXT("Target"), Target, FVector(100.f, 0.f, 0.f), 40.f);
	TestTrue(TEXT("Heavy swing starts"), Hitbox->BeginSwing(SwordHeavy(), 100.f, FVector::ZeroVector));
	TestEqual(TEXT("Heavy swing hits the target"), Hitbox->PerformSweep(FVector::ZeroVector, FVector(100.f, 0.f, 0.f)).Num(), 1);
	TestEqual(TEXT("Hitbox heavy hit is heavy feedback"), TargetFeedback->GetHitStopRemaining(), 0.09f, 1e-4f);
	Hitbox->EndSwing();

	// A light swing gives light hit-stop, and a critical swing
	// (flagged by the caller) gives critical hit-stop.
	TargetFeedback->Advance(1.f); // drain the heavy freeze above
	TestTrue(TEXT("Light swing starts"), Hitbox->BeginSwing(SwordLight1(), 100.f, FVector::ZeroVector));
	TestEqual(TEXT("Light swing hits the target"), Hitbox->PerformSweep(FVector::ZeroVector, FVector(100.f, 0.f, 0.f)).Num(), 1);
	TestEqual(TEXT("Hitbox light hit is light feedback"), TargetFeedback->GetHitStopRemaining(), 0.05f, 1e-4f);
	Hitbox->EndSwing();

	Hitbox->SetSwingIsCritical(true);
	TestTrue(TEXT("Critical light swing starts"), Hitbox->BeginSwing(SwordLight1(), 100.f, FVector::ZeroVector));
	TestEqual(TEXT("Critical swing hits the target"), Hitbox->PerformSweep(FVector::ZeroVector, FVector(100.f, 0.f, 0.f)).Num(), 1);
	TestEqual(TEXT("Flagged critical hit is critical feedback"), TargetFeedback->GetHitStopRemaining(), 0.14f, 1e-4f);
	Hitbox->EndSwing();
	TestFalse(TEXT("EndSwing clears the critical flag"), Hitbox->GetSwingIsCritical());
	return true;
}
