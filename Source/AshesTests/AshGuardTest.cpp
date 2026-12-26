#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshCombatComponent.h"
#include "AshMath.h"
#include "AshStatsComponent.h"
#include "AshTestHelpers.h"

namespace
{
UAshCombatComponent* MakeCombat()
{
	return NewObject<UAshCombatComponent>();
}

UAshStatsComponent* MakeStats(int32 MaxStamina)
{
	UAshStatsComponent* Stats = NewObject<UAshStatsComponent>();
	Stats->InitializeWithMaxima(400, MaxStamina, 60, 30);
	return Stats;
}

UAshCombatComponent* MakeLinkedCombat(UAshStatsComponent* Stats, float Protection, float Strength)
{
	UAshCombatComponent* Combat = MakeCombat();
	Combat->SetStatsComponent(Stats);
	Combat->SetFacing(FVector::ForwardVector);
	Combat->SetGuardStats(Protection, Strength);
	return Combat;
}

// A hit travelling from an attacker AngleDegrees away from the
// defender's facing (0 = straight ahead). The hit's Direction is
// the direction of travel, from attacker to defender, so it is
// the opposite of the attacker's bearing.
FAshHit MakeHitAtAngle(float AngleDegrees, float AttackValue, float DamageMult, float PoiseDamage)
{
	const float Rad = FMath::DegreesToRadians(AngleDegrees);
	FAshHit Hit;
	Hit.MoveId = TEXT("M_SwordLight1");
	Hit.AttackValue = AttackValue;
	Hit.DamageMult = DamageMult;
	Hit.PoiseDamage = PoiseDamage;
	Hit.Direction = FVector(-FMath::Cos(Rad), -FMath::Sin(Rad), 0.f);
	Hit.Element = TEXT("Physical");
	return Hit;
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshGuardArcTest,
	"System.Ashes.Combat.GuardArc",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshGuardArcTest::RunTest(const FString& Parameters)
{
	// Front arc is 120 degrees wide: +/- 60 from facing, inclusive.
	const FVector Facing = FVector::ForwardVector;
	TestTrue(TEXT("Directly ahead is guarded"),
		UAshCombatComponent::IsInGuardArc(Facing, FVector(-1.f, 0.f, 0.f)));
	TestTrue(TEXT("Exactly 60 degrees is guarded"),
		UAshCombatComponent::IsInGuardArc(Facing, MakeHitAtAngle(60.f, 100.f, 1.f, 0.f).Direction));
	TestTrue(TEXT("Exactly -60 degrees is guarded"),
		UAshCombatComponent::IsInGuardArc(Facing, MakeHitAtAngle(-60.f, 100.f, 1.f, 0.f).Direction));
	TestFalse(TEXT("61 degrees is outside the arc"),
		UAshCombatComponent::IsInGuardArc(Facing, MakeHitAtAngle(61.f, 100.f, 1.f, 0.f).Direction));
	TestFalse(TEXT("Side hit (90 degrees) is outside the arc"),
		UAshCombatComponent::IsInGuardArc(Facing, MakeHitAtAngle(90.f, 100.f, 1.f, 0.f).Direction));
	TestFalse(TEXT("Hit from behind is outside the arc"),
		UAshCombatComponent::IsInGuardArc(Facing, MakeHitAtAngle(180.f, 100.f, 1.f, 0.f).Direction));
	// Facing is a direction, not a magnitude.
	TestTrue(TEXT("Unnormalized facing still works"),
		UAshCombatComponent::IsInGuardArc(FVector(2.f, 0.f, 0.f), FVector(-1.f, 0.f, 0.f)));
	// A different facing rotates the arc with it.
	TestTrue(TEXT("Facing +Y, hit from +Y is guarded"),
		UAshCombatComponent::IsInGuardArc(FVector(0.f, 1.f, 0.f), FVector(0.f, -1.f, 0.f)));
	TestFalse(TEXT("Facing +Y, hit from +X is outside"),
		UAshCombatComponent::IsInGuardArc(FVector(0.f, 1.f, 0.f), FVector(-1.f, 0.f, 0.f)));
	TestFalse(TEXT("Zero facing blocks nothing"),
		UAshCombatComponent::IsInGuardArc(FVector::ZeroVector, FVector(-1.f, 0.f, 0.f)));
	TestFalse(TEXT("Zero hit direction blocks nothing"),
		UAshCombatComponent::IsInGuardArc(Facing, FVector::ZeroVector));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshGuardEntryTest,
	"System.Ashes.Combat.GuardEntry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshGuardEntryTest::RunTest(const FString& Parameters)
{
	UAshStatsComponent* Stats = MakeStats(100);
	UAshCombatComponent* Combat = MakeCombat();
	Combat->SetStatsComponent(Stats);

	// Defaults before equipment reports a shield: the Wicker Pelta
	// row in Data/shields.csv (protection 0.65, strength 0.80).
	TestEqual(TEXT("Default guard protection"), Combat->GetGuardProtection(), 0.65f, 1e-4f);
	TestEqual(TEXT("Default guard strength"), Combat->GetGuardStrength(), 0.80f, 1e-4f);
	TestEqual(TEXT("Default facing is forward"), Combat->GetFacing(), FVector::ForwardVector, 1e-4f);
	TestFalse(TEXT("Not guarding before entering Guard"), Combat->IsGuarding());

	TestTrue(TEXT("Guard entered from Idle"), Combat->TryGuard());
	TestTrue(TEXT("IsGuarding in Guard"), Combat->IsGuarding());
	TestTrue(TEXT("Stats guarding flag synced on entry"), Stats->IsGuarding());
	TestFalse(TEXT("Guard cannot be re-entered"), Combat->TryGuard());
	TestEqual(TEXT("Still guarding after refused re-entry"), (int32)Combat->GetState(),
		(int32)EAshCombatState::Guard);

	// Guard stats clamp into sane ranges.
	Combat->SetGuardStats(1.5f, -1.f);
	TestEqual(TEXT("Protection clamps at 1"), Combat->GetGuardProtection(), 1.f, 1e-4f);
	TestEqual(TEXT("Strength clamps at 0"), Combat->GetGuardStrength(), 0.f, 1e-4f);

	// A zero facing is ignored; a real facing is normalized.
	Combat->SetFacing(FVector::ZeroVector);
	TestEqual(TEXT("Zero facing ignored"), Combat->GetFacing(), FVector::ForwardVector, 1e-4f);
	Combat->SetFacing(FVector(0.f, 5.f, 0.f));
	TestEqual(TEXT("Facing normalized"), Combat->GetFacing(), FVector(0.f, 1.f, 0.f), 1e-4f);

	TestTrue(TEXT("Release guard returns to Idle"), Combat->TryReleaseGuard());
	TestEqual(TEXT("Idle after release"), (int32)Combat->GetState(), (int32)EAshCombatState::Idle);
	TestFalse(TEXT("Stats guarding flag synced on release"), Stats->IsGuarding());
	TestFalse(TEXT("Release from Idle refused"), Combat->TryReleaseGuard());

	// Guard is an Idle-only entry (the transition table): not from Dodge.
	TestTrue(TEXT("Dodge starts"), Combat->TryDodge());
	TestFalse(TEXT("Guard refused from Dodge"), Combat->TryGuard());
	TestEqual(TEXT("Still dodging after refused guard"), (int32)Combat->GetState(),
		(int32)EAshCombatState::Dodge);

	// While guarding, stamina regens at the guarding rate (15/s),
	// through the synced flag.
	UAshStatsComponent* RegenStats = MakeStats(100);
	UAshCombatComponent* RegenCombat = MakeLinkedCombat(RegenStats, 0.65f, 0.80f);
	TestTrue(TEXT("Spend 50 stamina"), RegenStats->TrySpendStamina(50.f));
	TestTrue(TEXT("Guard entered for regen test"), RegenCombat->TryGuard());
	RegenStats->Advance(0.5f);
	TestEqual(TEXT("No regen at exactly the delay while guarding"), RegenStats->GetStamina(), 50.f, 1e-4f);
	RegenStats->Advance(1.0f);
	TestEqual(TEXT("Guarding regen is 15 per second"), RegenStats->GetStamina(), 65.f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshGuardedHitTest,
	"System.Ashes.Combat.GuardedHit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshGuardedHitTest::RunTest(const FString& Parameters)
{
	// Front hit with protection 0.65 / strength 0.80: damage 100 ->
	// 35, stamina cost 20 x 0.9 / 0.8 = 22.5, poise untouched.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 0.65f, 0.80f);
		UHitResolvedRecorder* Recorder = NewObject<UHitResolvedRecorder>();
		Stats->OnHitResolved.AddDynamic(Recorder, &UHitResolvedRecorder::HandleHitResolved);
		TestTrue(TEXT("Guard entered"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("Guarded damage is reduced by protection"), Stats->GetHealth(), 365.f, 1e-4f);
		TestEqual(TEXT("Guarded hit reports reduced damage"), Recorder->LastDamageDealt, 35.f, 1e-4f);
		TestEqual(TEXT("Guarded hit costs stamina by poise damage"), Stats->GetStamina(), 77.5f, 1e-4f);
		TestEqual(TEXT("Guarded hit does no poise damage"), Stats->GetPoise(), 30.f, 1e-4f);
		TestEqual(TEXT("Guarded hit fires once"), Recorder->EventCount, 1);
		TestTrue(TEXT("Still guarding after a funded hit"), Combat->IsGuarding());
	}

	// Exactly on the 60-degree edge the hit is still blocked.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 0.65f, 0.80f);
		TestTrue(TEXT("Guard entered at edge"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(60.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("60-degree hit is guarded"), Stats->GetHealth(), 365.f, 1e-4f);
	}

	// One degree past the edge the hit lands in full.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 0.65f, 0.80f);
		TestTrue(TEXT("Guard entered past edge"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(61.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("61-degree hit lands in full"), Stats->GetHealth(), 300.f, 1e-4f);
		TestEqual(TEXT("61-degree hit costs poise"), Stats->GetPoise(), 10.f, 1e-4f);
		TestEqual(TEXT("61-degree hit costs no stamina"), Stats->GetStamina(), 100.f, 1e-4f);
		TestTrue(TEXT("Still guarding after an outside hit"), Combat->IsGuarding());
	}

	// A move that cannot be guarded lands in full, front or not.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 0.65f, 0.80f);
		TestTrue(TEXT("Guard entered unguardable"), Combat->TryGuard());
		FAshHit Hit = MakeHitAtAngle(0.f, 100.f, 1.f, 20.f);
		Hit.bCanBeGuarded = false;
		Stats->ApplyHit(Hit);
		TestEqual(TEXT("Unguardable hit lands in full"), Stats->GetHealth(), 300.f, 1e-4f);
		TestEqual(TEXT("Unguardable hit costs poise"), Stats->GetPoise(), 10.f, 1e-4f);
		TestEqual(TEXT("Unguardable hit costs no stamina"), Stats->GetStamina(), 100.f, 1e-4f);
	}

	// Guard reduces physical damage only: a non-physical hit lands
	// in full even straight ahead.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 0.65f, 0.80f);
		TestTrue(TEXT("Guard entered elemental"), Combat->TryGuard());
		FAshHit Hit = MakeHitAtAngle(0.f, 100.f, 1.f, 20.f);
		Hit.Element = TEXT("Fire");
		Stats->ApplyHit(Hit);
		TestEqual(TEXT("Non-physical hit lands in full"), Stats->GetHealth(), 300.f, 1e-4f);
		TestEqual(TEXT("Non-physical hit costs no stamina"), Stats->GetStamina(), 100.f, 1e-4f);
	}

	// Full protection takes no damage; the stamina cost still applies.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 1.0f, 1.45f);
		UHitResolvedRecorder* Recorder = NewObject<UHitResolvedRecorder>();
		Stats->OnHitResolved.AddDynamic(Recorder, &UHitResolvedRecorder::HandleHitResolved);
		TestTrue(TEXT("Guard entered full protection"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("Full protection takes no damage"), Stats->GetHealth(), 400.f, 1e-4f);
		TestEqual(TEXT("Full protection reports zero damage"), Recorder->LastDamageDealt, 0.f, 1e-4f);
		TestEqual(TEXT("Full protection stamina cost"), Stats->GetStamina(), 87.586207f, 1e-4f);
		TestTrue(TEXT("Still guarding after full block"), Combat->IsGuarding());
	}

	// Zero poise damage costs zero stamina and never breaks.
	{
		UAshStatsComponent* Stats = MakeStats(10);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 0.65f, 0.80f);
		TestTrue(TEXT("Guard entered zero-poise"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 0.f));
		TestEqual(TEXT("Zero-poise hit still guarded"), Stats->GetHealth(), 365.f, 1e-4f);
		TestEqual(TEXT("Zero-poise hit costs no stamina"), Stats->GetStamina(), 10.f, 1e-4f);
		TestTrue(TEXT("Zero-poise hit does not break"), Combat->IsGuarding());
	}

	// Not guarding at all: a front hit lands normally.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 0.65f, 0.80f);
		(void)Combat;
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("Unguarded front hit lands in full"), Stats->GetHealth(), 300.f, 1e-4f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshGuardBreakTest,
	"System.Ashes.Combat.GuardBreak",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshGuardBreakTest::RunTest(const FString& Parameters)
{
	// Cost 18 (poise 20, strength 1.0). Exactly the cost breaks:
	// stamina reaches zero and the guard staggers for 1.2 s.
	{
		UAshStatsComponent* Stats = MakeStats(18);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 0.5f, 1.0f);
		UHitResolvedRecorder* Recorder = NewObject<UHitResolvedRecorder>();
		Stats->OnHitResolved.AddDynamic(Recorder, &UHitResolvedRecorder::HandleHitResolved);
		TestTrue(TEXT("Guard entered exact-cost"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("Breaking hit still takes guarded damage"), Stats->GetHealth(), 350.f, 1e-4f);
		TestEqual(TEXT("Breaking hit drains stamina to zero"), Stats->GetStamina(), 0.f, 1e-4f);
		TestEqual(TEXT("Breaking hit does no poise damage"), Stats->GetPoise(), 30.f, 1e-4f);
		TestEqual(TEXT("Guard break staggers"), (int32)Combat->GetState(), (int32)EAshCombatState::Stagger);
		TestFalse(TEXT("No longer guarding after break"), Combat->IsGuarding());
		TestFalse(TEXT("Stats guarding flag cleared on break"), Stats->IsGuarding());
		TestEqual(TEXT("Break stagger lasts 1.2 s"), Combat->GetGuardBreakStaggerRemaining(), 1.2f, 1e-4f);
		TestEqual(TEXT("Breaking hit fires once"), Recorder->EventCount, 1);
		Combat->Advance(1.19f);
		TestEqual(TEXT("Still staggered at 1.19 s"), (int32)Combat->GetState(), (int32)EAshCombatState::Stagger);
		Combat->Advance(0.01f);
		TestEqual(TEXT("Back to Idle at exactly 1.2 s"), (int32)Combat->GetState(), (int32)EAshCombatState::Idle);
		TestEqual(TEXT("Stagger timer cleared"), Combat->GetGuardBreakStaggerRemaining(), 0.f, 1e-4f);
		// After the break the next front hit lands in full.
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("Post-break hit lands in full"), Stats->GetHealth(), 250.f, 1e-4f);
		TestEqual(TEXT("Post-break hit costs poise"), Stats->GetPoise(), 10.f, 1e-4f);
	}

	// Below the cost breaks the same way.
	{
		UAshStatsComponent* Stats = MakeStats(17);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 0.5f, 1.0f);
		TestTrue(TEXT("Guard entered below-cost"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("Below-cost hit drains to zero"), Stats->GetStamina(), 0.f, 1e-4f);
		TestEqual(TEXT("Below-cost hit staggers"), (int32)Combat->GetState(), (int32)EAshCombatState::Stagger);
	}

	// One above the cost leaves 1 stamina and the guard holds.
	{
		UAshStatsComponent* Stats = MakeStats(19);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 0.5f, 1.0f);
		TestTrue(TEXT("Guard entered above-cost"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("Above-cost hit leaves 1 stamina"), Stats->GetStamina(), 1.f, 1e-4f);
		TestTrue(TEXT("Above-cost hit does not break"), Combat->IsGuarding());
		TestEqual(TEXT("No stagger timer on a funded hit"), Combat->GetGuardBreakStaggerRemaining(), 0.f, 1e-4f);
	}

	// Guard breaks accumulate: two funded-then-unfunded hits.
	{
		UAshStatsComponent* Stats = MakeStats(30);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 0.5f, 1.0f);
		TestTrue(TEXT("Guard entered cumulative"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("First hit leaves 12"), Stats->GetStamina(), 12.f, 1e-4f);
		TestTrue(TEXT("First hit holds"), Combat->IsGuarding());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("Second hit breaks to zero"), Stats->GetStamina(), 0.f, 1e-4f);
		TestEqual(TEXT("Second hit staggers"), (int32)Combat->GetState(), (int32)EAshCombatState::Stagger);
	}

	// Zero guard strength costs MaxFloat: any poise hit breaks.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 0.65f, 0.f);
		TestTrue(TEXT("Guard entered zero strength"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("Zero strength drains to zero"), Stats->GetStamina(), 0.f, 1e-4f);
		TestEqual(TEXT("Zero strength staggers"), (int32)Combat->GetState(), (int32)EAshCombatState::Stagger);
	}

	// A plain stagger entry (not a guard break) has no timer:
	// it waits for an explicit transition out.
	{
		UAshCombatComponent* Combat = MakeCombat();
		TestTrue(TEXT("Guard entered plain stagger"), Combat->TryGuard());
		TestTrue(TEXT("Plain stagger entry"), Combat->TryTransitionTo(EAshCombatState::Stagger));
		TestEqual(TEXT("Plain stagger has no timer"), Combat->GetGuardBreakStaggerRemaining(), 0.f, 1e-4f);
		Combat->Advance(2.0f);
		TestEqual(TEXT("Plain stagger does not auto-return"), (int32)Combat->GetState(),
			(int32)EAshCombatState::Stagger);
	}
	return true;
}
