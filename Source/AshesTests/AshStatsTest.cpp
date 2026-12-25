#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshStatsComponent.h"
#include "AshTestHelpers.h"

namespace
{
UAshStatsComponent* MakeStats()
{
	return NewObject<UAshStatsComponent>();
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshStatsMaximaAndHealthTest,
	"System.Ashes.Stats.MaximaAndHealth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshStatsMaximaAndHealthTest::RunTest(const FString& Parameters)
{
	// Maxima come from UAshMath (document 02): base 10 in every stat.
	UAshStatsComponent* Stats = MakeStats();
	TestNotNull(TEXT("Stats component created"), Stats);
	if (Stats == nullptr)
	{
		return false;
	}
	Stats->InitializeFromStats(10, 10, 10, 10);
	TestEqual(TEXT("Health max at Vitality 10"), Stats->GetMaxHealth(), 400);
	TestEqual(TEXT("Stamina max at Endurance 10"), Stats->GetMaxStamina(), 100);
	TestEqual(TEXT("Focus max at Devotion/Cunning 10"), Stats->GetMaxFocus(), 60);
	TestEqual(TEXT("Health starts full"), Stats->GetHealth(), 400.f, 1e-4f);
	TestEqual(TEXT("Stamina starts full"), Stats->GetStamina(), 100.f, 1e-4f);
	TestEqual(TEXT("Focus starts full"), Stats->GetFocus(), 60.f, 1e-4f);
	TestFalse(TEXT("Not dead at full health"), Stats->IsDead());

	// Higher stats, including the caps UAshMath applies.
	Stats->InitializeFromStats(40, 40, 40, 10);
	TestEqual(TEXT("Health max at Vitality 40"), Stats->GetMaxHealth(), 1000);
	TestEqual(TEXT("Stamina max at Endurance 40"), Stats->GetMaxStamina(), 160);
	TestEqual(TEXT("Focus max at Devotion 40"), Stats->GetMaxFocus(), 150);
	Stats->InitializeFromStats(99, 99, 99, 99);
	TestEqual(TEXT("Health max at Vitality 99"), Stats->GetMaxHealth(), 1356);
	TestEqual(TEXT("Stamina max capped at Endurance 99"), Stats->GetMaxStamina(), 190);
	TestEqual(TEXT("Focus max capped"), Stats->GetMaxFocus(), 220);

	// Direct maxima, for callers that do not derive them from stats.
	Stats->InitializeWithMaxima(120, 90, 50);
	TestEqual(TEXT("Direct health max"), Stats->GetMaxHealth(), 120);
	TestEqual(TEXT("Direct stamina max"), Stats->GetMaxStamina(), 90);
	TestEqual(TEXT("Direct focus max"), Stats->GetMaxFocus(), 50);
	TestEqual(TEXT("Direct maxima start full"), Stats->GetHealth(), 120.f, 1e-4f);

	// Damage reduces health, clamps at zero, and death is Health <= 0.
	Stats->TakeDamage(150.f);
	TestEqual(TEXT("Damage reduces health"), Stats->GetHealth(), 0.f, 1e-4f);
	TestTrue(TEXT("Dead at zero health"), Stats->IsDead());
	Stats->TakeDamage(10.f);
	TestEqual(TEXT("Damage at zero stays zero"), Stats->GetHealth(), 0.f, 1e-4f);
	Stats->TakeDamage(-5.f);
	TestEqual(TEXT("Negative damage does nothing"), Stats->GetHealth(), 0.f, 1e-4f);

	// Healing clamps at the maximum and ignores negative amounts.
	Stats->RestoreHealth(50.f);
	TestEqual(TEXT("Healing restores health"), Stats->GetHealth(), 50.f, 1e-4f);
	TestFalse(TEXT("Alive again after healing"), Stats->IsDead());
	Stats->RestoreHealth(9999.f);
	TestEqual(TEXT("Healing clamps at max"), Stats->GetHealth(), 120.f, 1e-4f);
	Stats->RestoreHealth(-10.f);
	TestEqual(TEXT("Negative healing does nothing"), Stats->GetHealth(), 120.f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshStatsStaminaTest,
	"System.Ashes.Stats.StaminaSpendAndDelay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshStatsStaminaTest::RunTest(const FString& Parameters)
{
	// Spending: any stamina above zero can start an action, and a spend
	// may reach zero but never go below it.
	UAshStatsComponent* Stats = MakeStats();
	Stats->InitializeFromStats(10, 10, 10, 10);
	TestTrue(TEXT("Spend 14 succeeds"), Stats->TrySpendStamina(14.f));
	TestEqual(TEXT("Stamina after spending 14"), Stats->GetStamina(), 86.f, 1e-4f);
	TestTrue(TEXT("Spend may reach exactly zero"), Stats->TrySpendStamina(86.f));
	TestEqual(TEXT("Stamina at zero"), Stats->GetStamina(), 0.f, 1e-4f);
	TestFalse(TEXT("Spend at zero refused"), Stats->TrySpendStamina(1.f));
	TestEqual(TEXT("Refused spend changes nothing"), Stats->GetStamina(), 0.f, 1e-4f);
	TestFalse(TEXT("Zero spend refused"), Stats->TrySpendStamina(0.f));
	TestFalse(TEXT("Negative spend refused"), Stats->TrySpendStamina(-5.f));
	TestFalse(TEXT("Spend above pool refused"), Stats->TrySpendStamina(101.f));

	// Regen waits 0.5 s after a spend, then runs at 45 a second. A
	// tick that lands exactly on the delay has no regen portion yet.
	// A 300 stamina pool keeps these values below the cap.
	Stats->InitializeWithMaxima(400, 300, 60);
	TestTrue(TEXT("Spend 80 for delay test"), Stats->TrySpendStamina(80.f));
	Stats->Advance(0.49f);
	TestEqual(TEXT("No regen before 0.5 s delay"), Stats->GetStamina(), 220.f, 1e-4f);
	Stats->Advance(0.01f);
	TestEqual(TEXT("No regen on the tick landing on 0.5 s"), Stats->GetStamina(), 220.f, 1e-4f);
	Stats->Advance(0.5f);
	TestEqual(TEXT("Regen 45/s after the delay"), Stats->GetStamina(), 242.5f, 1e-4f);
	Stats->Advance(1.0f);
	TestEqual(TEXT("Regen continues at 45/s"), Stats->GetStamina(), 287.5f, 1e-4f);

	// Regen clamps at the maximum.
	Stats->InitializeFromStats(10, 10, 10, 10);
	TestTrue(TEXT("Spend 10 for cap test"), Stats->TrySpendStamina(10.f));
	Stats->Advance(3.0f);
	TestEqual(TEXT("Regen clamps at max stamina"), Stats->GetStamina(), 100.f, 1e-4f);

	// A failed spend is not a use: it must not restart the delay.
	Stats->InitializeFromStats(10, 10, 10, 10);
	TestTrue(TEXT("Spend 40 for failed-spend test"), Stats->TrySpendStamina(40.f));
	Stats->Advance(0.6f);
	TestEqual(TEXT("Regen portion after 0.6 s"), Stats->GetStamina(), 64.5f, 1e-4f);
	TestFalse(TEXT("Overspend refused"), Stats->TrySpendStamina(999.f));
	Stats->Advance(0.1f);
	TestEqual(TEXT("Failed spend did not restart delay"), Stats->GetStamina(), 69.f, 1e-4f);

	// A successful spend restarts the delay.
	TestTrue(TEXT("Spend 10 restarts delay"), Stats->TrySpendStamina(10.f));
	Stats->Advance(0.4f);
	TestEqual(TEXT("No regen in 0.4 s after spend"), Stats->GetStamina(), 59.f, 1e-4f);
	Stats->Advance(0.2f);
	TestEqual(TEXT("Regen only for the 0.1 s past the delay"), Stats->GetStamina(), 59.f + 4.5f, 1e-4f);

	// Guarding regens at 15 a second instead of 45.
	Stats->InitializeWithMaxima(400, 300, 60);
	TestTrue(TEXT("Spend 80 for guarding test"), Stats->TrySpendStamina(80.f));
	Stats->SetGuarding(true);
	Stats->Advance(1.0f);
	TestEqual(TEXT("Guarding regen 15/s after delay"), Stats->GetStamina(), 227.5f, 1e-4f);
	Stats->Advance(1.0f);
	TestEqual(TEXT("Guarding regen continues at 15/s"), Stats->GetStamina(), 242.5f, 1e-4f);
	Stats->SetGuarding(false);
	Stats->Advance(1.0f);
	TestEqual(TEXT("Unguarded regen back to 45/s"), Stats->GetStamina(), 287.5f, 1e-4f);

	// Sprinting in combat drains 12 a second, clamps at zero, and
	// restarts the delay. Outside combat the flag stays off, so no drain.
	Stats->InitializeWithMaxima(400, 300, 60);
	Stats->SetSprintingInCombat(true);
	Stats->Advance(1.0f);
	TestEqual(TEXT("Sprint drains 12/s"), Stats->GetStamina(), 288.f, 1e-4f);
	Stats->Advance(0.5f);
	TestEqual(TEXT("Sprint keeps draining"), Stats->GetStamina(), 282.f, 1e-4f);
	Stats->SetSprintingInCombat(false);
	Stats->Advance(0.5f);
	TestEqual(TEXT("No regen for 0.5 s after sprinting"), Stats->GetStamina(), 282.f, 1e-4f);
	Stats->Advance(0.3f);
	TestEqual(TEXT("Regen resumes after sprint delay"), Stats->GetStamina(), 295.5f, 1e-4f);

	Stats->InitializeFromStats(10, 10, 10, 10);
	TestTrue(TEXT("Spend 95 for sprint clamp"), Stats->TrySpendStamina(95.f));
	Stats->SetSprintingInCombat(true);
	Stats->Advance(1.0f);
	TestEqual(TEXT("Sprint drain clamps at zero"), Stats->GetStamina(), 0.f, 1e-4f);

	// Non-positive simulated time changes nothing.
	Stats->InitializeFromStats(10, 10, 10, 10);
	TestTrue(TEXT("Spend 40 for no-op ticks"), Stats->TrySpendStamina(40.f));
	Stats->Advance(0.f);
	Stats->Advance(-0.5f);
	TestEqual(TEXT("Zero and negative ticks are no-ops"), Stats->GetStamina(), 60.f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshStatsPoiseTest,
	"System.Ashes.Stats.PoiseDamageAndStagger",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshStatsPoiseTest::RunTest(const FString& Parameters)
{
	// Poise follows document 02: a pool that refills 6 seconds after
	// the last hit, and breaks into a 1.0 s stagger (3.0 s kneel
	// for bosses) at zero.
	UAshStatsComponent* Stats = MakeStats();
	Stats->InitializeWithMaxima(400, 100, 60, 20);
	TestEqual(TEXT("Poise max set from the 4-argument initialize"), Stats->GetMaxPoise(), 20);
	TestEqual(TEXT("Poise starts full"), Stats->GetPoise(), 20.f, 1e-4f);
	TestFalse(TEXT("Not staggered at full poise"), Stats->IsStaggered());
	TestEqual(TEXT("No stagger time remaining"), Stats->GetStaggerRemaining(), 0.f, 1e-4f);

	UStaggerRecorder* Recorder = NewObject<UStaggerRecorder>();
	Stats->OnStagger.AddDynamic(Recorder, &UStaggerRecorder::HandleStagger);

	// Non-positive poise damage is a no-op.
	Stats->ApplyPoiseDamage(0.f);
	Stats->ApplyPoiseDamage(-5.f);
	TestEqual(TEXT("Zero and negative poise damage do nothing"), Stats->GetPoise(), 20.f, 1e-4f);
	TestEqual(TEXT("No stagger event from non-positive damage"), Recorder->EventCount, 0);

	// Damage that leaves poise above zero does not stagger.
	Stats->ApplyPoiseDamage(10.f);
	TestEqual(TEXT("Poise reduced by damage"), Stats->GetPoise(), 10.f, 1e-4f);
	Stats->ApplyPoiseDamage(9.f);
	TestEqual(TEXT("Poise at one"), Stats->GetPoise(), 1.f, 1e-4f);
	TestFalse(TEXT("Not staggered above zero poise"), Stats->IsStaggered());
	TestEqual(TEXT("No stagger event above zero"), Recorder->EventCount, 0);

	// The hit that reaches zero staggers once, for the normal 1.0 s.
	Stats->ApplyPoiseDamage(1.f);
	TestEqual(TEXT("Poise clamps at zero"), Stats->GetPoise(), 0.f, 1e-4f);
	TestTrue(TEXT("Staggered at zero poise"), Stats->IsStaggered());
	TestEqual(TEXT("Stagger event fired once"), Recorder->EventCount, 1);
	TestEqual(TEXT("Normal stagger lasts 1.0 s"), Recorder->LastDuration, 1.0f, 1e-4f);
	TestEqual(TEXT("Stagger time remaining at break"), Stats->GetStaggerRemaining(), 1.0f, 1e-4f);
	TestEqual(TEXT("Poise damage does not touch health"), Stats->GetHealth(), 400.f, 1e-4f);

	// Hits during a stagger keep poise at zero but do not re-fire.
	Stats->ApplyPoiseDamage(5.f);
	TestEqual(TEXT("Poise stays zero during stagger"), Stats->GetPoise(), 0.f, 1e-4f);
	TestEqual(TEXT("No second stagger event while staggered"), Recorder->EventCount, 1);
	TestEqual(TEXT("Stagger remaining untouched by hits during stagger"), Stats->GetStaggerRemaining(), 1.0f, 1e-4f);

	// Non-positive ticks are no-ops for the stagger timer.
	Stats->Advance(0.f);
	Stats->Advance(-1.f);
	TestTrue(TEXT("Zero and negative ticks keep the stagger"), Stats->IsStaggered());
	TestEqual(TEXT("Stagger remaining unchanged by no-op ticks"), Stats->GetStaggerRemaining(), 1.0f, 1e-4f);

	Stats->Advance(0.99f);
	TestTrue(TEXT("Still staggered at 0.99 s"), Stats->IsStaggered());
	TestEqual(TEXT("Stagger remaining after 0.99 s"), Stats->GetStaggerRemaining(), 0.01f, 1e-4f);
	Stats->Advance(0.01f);
	TestFalse(TEXT("Stagger ends at 1.0 s"), Stats->IsStaggered());
	TestEqual(TEXT("Stagger remaining cleared"), Stats->GetStaggerRemaining(), 0.f, 1e-4f);

	// Bosses kneel for 3.0 s instead of staggering for 1.0 s.
	Stats->InitializeWithMaxima(1250, 100, 60, 120);
	Stats->SetIsBoss(true);
	TestTrue(TEXT("Boss flag set"), Stats->IsBoss());
	Stats->ApplyPoiseDamage(119.f);
	TestEqual(TEXT("Boss poise at one"), Stats->GetPoise(), 1.f, 1e-4f);
	TestFalse(TEXT("Boss not staggered above zero"), Stats->IsStaggered());
	Stats->ApplyPoiseDamage(1.f);
	TestTrue(TEXT("Boss staggered at zero"), Stats->IsStaggered());
	TestEqual(TEXT("Boss stagger event fired"), Recorder->EventCount, 2);
	TestEqual(TEXT("Boss kneel lasts 3.0 s"), Recorder->LastDuration, 3.0f, 1e-4f);
	Stats->Advance(2.99f);
	TestTrue(TEXT("Boss still kneeling at 2.99 s"), Stats->IsStaggered());
	Stats->Advance(0.01f);
	TestFalse(TEXT("Boss kneel ends at 3.0 s"), Stats->IsStaggered());

	// Re-initializing clears the boss flag and refills poise.
	Stats->InitializeWithMaxima(400, 100, 60, 20);
	TestFalse(TEXT("Re-initialize clears the boss flag"), Stats->IsBoss());
	TestEqual(TEXT("Re-initialize refills poise"), Stats->GetPoise(), 20.f, 1e-4f);
	Stats->ApplyPoiseDamage(20.f);
	TestEqual(TEXT("Normal duration again after re-initialize"), Recorder->LastDuration, 1.0f, 1e-4f);

	// A component with no poise pool never staggers.
	UAshStatsComponent* NoPoise = MakeStats();
	NoPoise->InitializeWithMaxima(400, 100, 60);
	TestEqual(TEXT("3-argument initialize has no poise pool"), NoPoise->GetMaxPoise(), 0);
	UStaggerRecorder* NoPoiseRecorder = NewObject<UStaggerRecorder>();
	NoPoise->OnStagger.AddDynamic(NoPoiseRecorder, &UStaggerRecorder::HandleStagger);
	NoPoise->ApplyPoiseDamage(100.f);
	TestEqual(TEXT("No poise pool stays at zero"), NoPoise->GetPoise(), 0.f, 1e-4f);
	TestFalse(TEXT("No poise pool never staggers"), NoPoise->IsStaggered());
	TestEqual(TEXT("No stagger event with no pool"), NoPoiseRecorder->EventCount, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshStatsPoiseRefillTest,
	"System.Ashes.Stats.PoiseRefill",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshStatsPoiseRefillTest::RunTest(const FString& Parameters)
{
	// Refill is instant, but only after 6 seconds without a hit.
	UAshStatsComponent* Stats = MakeStats();
	Stats->InitializeWithMaxima(400, 100, 60, 30);
	Stats->ApplyPoiseDamage(10.f);
	TestEqual(TEXT("Poise reduced before refill test"), Stats->GetPoise(), 20.f, 1e-4f);
	Stats->Advance(5.99f);
	TestEqual(TEXT("No refill at 5.99 s without a hit"), Stats->GetPoise(), 20.f, 1e-4f);
	Stats->Advance(0.01f);
	TestEqual(TEXT("Poise refills in full at 6.0 s"), Stats->GetPoise(), 30.f, 1e-4f);

	// A hit restarts the 6-second wait, even a small one.
	Stats->ApplyPoiseDamage(10.f);
	Stats->Advance(5.9f);
	TestEqual(TEXT("No refill 5.9 s after the second hit"), Stats->GetPoise(), 20.f, 1e-4f);
	Stats->ApplyPoiseDamage(1.f);
	Stats->Advance(5.9f);
	TestEqual(TEXT("A small hit restarts the refill wait"), Stats->GetPoise(), 19.f, 1e-4f);
	Stats->Advance(0.1f);
	TestEqual(TEXT("Refill 6.0 s after the latest hit"), Stats->GetPoise(), 30.f, 1e-4f);

	// Zero and negative hits do not restart the wait.
	Stats->ApplyPoiseDamage(10.f);
	Stats->Advance(5.9f);
	Stats->ApplyPoiseDamage(0.f);
	Stats->ApplyPoiseDamage(-3.f);
	Stats->Advance(0.1f);
	TestEqual(TEXT("Non-positive hits do not restart the refill wait"), Stats->GetPoise(), 30.f, 1e-4f);

	// After a break, the wait runs from the last hit (including
	// hits during the stagger), not from when the stagger ends.
	Stats->ApplyPoiseDamage(30.f);
	TestTrue(TEXT("Staggered for the refill-after-break test"), Stats->IsStaggered());
	Stats->Advance(0.5f);
	Stats->ApplyPoiseDamage(5.f);
	Stats->Advance(0.5f);
	TestFalse(TEXT("Stagger over at 1.0 s"), Stats->IsStaggered());
	TestEqual(TEXT("No refill when the stagger ends"), Stats->GetPoise(), 0.f, 1e-4f);
	Stats->Advance(5.49f);
	TestEqual(TEXT("No refill 5.99 s after the last hit"), Stats->GetPoise(), 0.f, 1e-4f);
	Stats->Advance(0.01f);
	TestEqual(TEXT("Refill 6.0 s after the last hit"), Stats->GetPoise(), 30.f, 1e-4f);

	// A second break after a refill fires the event again.
	UStaggerRecorder* Recorder = NewObject<UStaggerRecorder>();
	Stats->OnStagger.AddDynamic(Recorder, &UStaggerRecorder::HandleStagger);
	Stats->ApplyPoiseDamage(30.f);
	TestEqual(TEXT("Second break fires a second event"), Recorder->EventCount, 1);
	TestTrue(TEXT("Staggered again after refill"), Stats->IsStaggered());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshStatsFocusTest,
	"System.Ashes.Stats.Focus",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshStatsFocusTest::RunTest(const FString& Parameters)
{
	UAshStatsComponent* Stats = MakeStats();
	Stats->InitializeFromStats(10, 10, 10, 10);

	// Focus spends like stamina: to zero allowed, below zero refused.
	TestTrue(TEXT("Spend 12 focus succeeds"), Stats->TrySpendFocus(12.f));
	TestEqual(TEXT("Focus after spending 12"), Stats->GetFocus(), 48.f, 1e-4f);
	TestTrue(TEXT("Focus spend may reach zero"), Stats->TrySpendFocus(48.f));
	TestEqual(TEXT("Focus at zero"), Stats->GetFocus(), 0.f, 1e-4f);
	TestFalse(TEXT("Focus spend at zero refused"), Stats->TrySpendFocus(1.f));
	TestFalse(TEXT("Zero focus spend refused"), Stats->TrySpendFocus(0.f));
	TestFalse(TEXT("Focus spend above pool refused"), Stats->TrySpendFocus(61.f));

	// Focus has no passive regen: only an explicit restore refills it.
	Stats->Advance(2.0f);
	TestEqual(TEXT("Focus does not regen with time"), Stats->GetFocus(), 0.f, 1e-4f);

	Stats->RestoreFocus(20.f);
	TestEqual(TEXT("Restoring focus"), Stats->GetFocus(), 20.f, 1e-4f);
	Stats->RestoreFocus(9999.f);
	TestEqual(TEXT("Focus restore clamps at max"), Stats->GetFocus(), 60.f, 1e-4f);
	Stats->RestoreFocus(-5.f);
	TestEqual(TEXT("Negative focus restore does nothing"), Stats->GetFocus(), 60.f, 1e-4f);
	return true;
}
