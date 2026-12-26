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

UAshStatsComponent* MakeStats(int32 MaxStamina, int32 MaxHealth = 400)
{
	UAshStatsComponent* Stats = NewObject<UAshStatsComponent>();
	Stats->InitializeWithMaxima(MaxHealth, MaxStamina, 60, 30);
	return Stats;
}

UAshCombatComponent* MakeLinkedCombat(UAshStatsComponent* Stats)
{
	UAshCombatComponent* Combat = MakeCombat();
	Combat->SetStatsComponent(Stats);
	return Combat;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshParryTimingTest,
	"System.Ashes.Combat.ParryTiming",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshParryTimingTest::RunTest(const FString& Parameters)
{
	// Document 02: active from 0.08 to 0.24 seconds. The total
	// length (0.74) is the Turning Hand form row in Data/forms.csv:
	// wind-up 0.08 + active 0.16 + recovery 0.50.
	{
		UAshCombatComponent* Combat = MakeCombat();
		TestEqual(TEXT("Parry active from"), Combat->GetParryActiveFrom(), 0.08f, 1e-4f);
		TestEqual(TEXT("Parry active to"), Combat->GetParryActiveTo(), 0.24f, 1e-4f);
		TestEqual(TEXT("Parry total duration"), Combat->GetParryTotalDuration(), 0.74f, 1e-4f);
		TestEqual(TEXT("Parry stagger duration"), Combat->GetParryStaggerDuration(), 2.5f, 1e-4f);
		TestFalse(TEXT("Not parrying before entering Parry"), Combat->IsParrying());
		TestFalse(TEXT("Not active before entering Parry"), Combat->IsParryActive());
		TestEqual(TEXT("Parry elapsed is 0 with no parry"), Combat->GetParryElapsed(), 0.f, 1e-4f);

		TestTrue(TEXT("Parry entered from Idle"), Combat->TryParry());
		TestTrue(TEXT("IsParrying in Parry"), Combat->IsParrying());
		TestFalse(TEXT("Not active at elapsed 0"), Combat->IsParryActive());
		Combat->Advance(0.07f);
		TestFalse(TEXT("Not active at 0.07"), Combat->IsParryActive());
		Combat->Advance(0.01f);
		TestTrue(TEXT("Active at exactly 0.08"), Combat->IsParryActive());
		TestEqual(TEXT("Elapsed at 0.08"), Combat->GetParryElapsed(), 0.08f, 1e-4f);
		Combat->Advance(0.15f);
		TestTrue(TEXT("Active at 0.23"), Combat->IsParryActive());
		Combat->Advance(0.01f);
		TestTrue(TEXT("Active at exactly 0.24"), Combat->IsParryActive());
		Combat->Advance(0.01f);
		TestFalse(TEXT("Not active at 0.25"), Combat->IsParryActive());
		Combat->Advance(0.48f);
		TestEqual(TEXT("Still Parry at 0.73"), (int32)Combat->GetState(),
			(int32)EAshCombatState::Parry);
		Combat->Advance(0.01f);
		TestEqual(TEXT("Back to Idle at exactly 0.74"), (int32)Combat->GetState(),
			(int32)EAshCombatState::Idle);
		TestEqual(TEXT("Parry elapsed cleared after finishing"), Combat->GetParryElapsed(), 0.f, 1e-4f);
		TestFalse(TEXT("Not active after finishing"), Combat->IsParryActive());
	}

	// Parry is an Idle-only entry (the transition table): not from
	// Dodge, Guard, or a second Parry.
	{
		UAshCombatComponent* Combat = MakeCombat();
		TestTrue(TEXT("Dodge starts for parry refusal"), Combat->TryDodge());
		TestFalse(TEXT("Parry refused from Dodge"), Combat->TryParry());
		TestEqual(TEXT("Still dodging after refused parry"), (int32)Combat->GetState(),
			(int32)EAshCombatState::Dodge);

		UAshCombatComponent* Guarding = MakeCombat();
		TestTrue(TEXT("Guard entered for parry refusal"), Guarding->TryGuard());
		TestFalse(TEXT("Parry refused from Guard"), Guarding->TryParry());
		TestTrue(TEXT("Guard still held after refused parry"), Guarding->IsGuarding());

		UAshCombatComponent* Parrying = MakeCombat();
		TestTrue(TEXT("Parry entered for re-entry refusal"), Parrying->TryParry());
		TestFalse(TEXT("Parry cannot be re-entered"), Parrying->TryParry());
		TestEqual(TEXT("Still parrying after refused re-entry"), (int32)Parrying->GetState(),
			(int32)EAshCombatState::Parry);
	}

	// Entering Parry through TryTransitionTo (not TryParry) still
	// starts the timing on the first Advance.
	{
		UAshCombatComponent* Combat = MakeCombat();
		TestTrue(TEXT("Direct transition to Parry"), Combat->TryTransitionTo(EAshCombatState::Parry));
		TestFalse(TEXT("Direct Parry not active at 0"), Combat->IsParryActive());
		Combat->Advance(0.08f);
		TestTrue(TEXT("Direct Parry active at 0.08"), Combat->IsParryActive());
	}

	// An interruption drops the parry.
	{
		UAshCombatComponent* Combat = MakeCombat();
		TestTrue(TEXT("Parry entered for interruption"), Combat->TryParry());
		Combat->Advance(0.15f);
		TestTrue(TEXT("Active before interruption"), Combat->IsParryActive());
		TestTrue(TEXT("Stagger interrupts the parry"), Combat->TryTransitionTo(EAshCombatState::Stagger));
		TestFalse(TEXT("Interrupted parry is not active"), Combat->IsParryActive());
		TestEqual(TEXT("Interrupted parry elapsed cleared"), Combat->GetParryElapsed(), 0.f, 1e-4f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshParryHitTest,
	"System.Ashes.Combat.ParryHits",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshParryHitTest::RunTest(const FString& Parameters)
{
	// Before the window (0.07 < 0.08) a hit lands normally.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats);
		UHitResolvedRecorder* Recorder = NewObject<UHitResolvedRecorder>();
		Stats->OnHitResolved.AddDynamic(Recorder, &UHitResolvedRecorder::HandleHitResolved);
		TestTrue(TEXT("Parry starts"), Combat->TryParry());
		Combat->Advance(0.07f);
		Stats->ApplyHit(MakeHit(100.f, 1.0f, 20.f));
		TestEqual(TEXT("Hit before the window lands"), Stats->GetHealth(), 300.f, 1e-4f);
		TestEqual(TEXT("Hit before the window costs poise"), Stats->GetPoise(), 10.f, 1e-4f);
		TestEqual(TEXT("Hit before the window fires once"), Recorder->EventCount, 1);
		TestTrue(TEXT("Parry not consumed by a missed-window hit"), Combat->IsParrying());
	}

	// At exactly the window start (0.08) the hit is parried: no
	// damage, no poise, no stamina, no OnHitResolved, the parry is
	// consumed, and OnParrySucceeded fires once.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats);
		UHitResolvedRecorder* HitRecorder = NewObject<UHitResolvedRecorder>();
		Stats->OnHitResolved.AddDynamic(HitRecorder, &UHitResolvedRecorder::HandleHitResolved);
		UParryRecorder* ParryRecorder = NewObject<UParryRecorder>();
		Combat->OnParrySucceeded.AddDynamic(ParryRecorder, &UParryRecorder::HandleParried);

		TestTrue(TEXT("Parry starts at window start"), Combat->TryParry());
		Combat->Advance(0.08f);
		Stats->ApplyHit(MakeHit(100.f, 1.0f, 20.f));
		TestEqual(TEXT("Parried hit deals no damage"), Stats->GetHealth(), 400.f, 1e-4f);
		TestEqual(TEXT("Parried hit deals no poise damage"), Stats->GetPoise(), 30.f, 1e-4f);
		TestEqual(TEXT("Parried hit costs no stamina"), Stats->GetStamina(), 100.f, 1e-4f);
		TestEqual(TEXT("Parried hit fires no OnHitResolved"), HitRecorder->EventCount, 0);
		TestEqual(TEXT("Parry success fires once"), ParryRecorder->EventCount, 1);
		TestEqual(TEXT("Parry success carries the hit"), ParryRecorder->LastHit.AttackValue, 100.f, 1e-4f);
		TestEqual(TEXT("Parry consumed back to Idle"), (int32)Combat->GetState(),
			(int32)EAshCombatState::Idle);

		// With the parry consumed, the next hit lands in full.
		Stats->ApplyHit(MakeHit(100.f, 1.0f, 20.f));
		TestEqual(TEXT("Hit after a consumed parry lands"), Stats->GetHealth(), 300.f, 1e-4f);
		TestEqual(TEXT("Hit after a consumed parry fires"), HitRecorder->EventCount, 1);
	}

	// At exactly the window end (0.24) the hit is still parried.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats);
		TestTrue(TEXT("Parry starts at window end"), Combat->TryParry());
		Combat->Advance(0.24f);
		Stats->ApplyHit(MakeHit(100.f, 1.0f, 20.f));
		TestEqual(TEXT("Hit at exactly 0.24 is parried"), Stats->GetHealth(), 400.f, 1e-4f);
		TestEqual(TEXT("Hit at exactly 0.24 consumes the parry"), (int32)Combat->GetState(),
			(int32)EAshCombatState::Idle);
	}

	// One 0.01 after the window (0.25 > 0.24) a hit lands.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats);
		TestTrue(TEXT("Parry starts past window end"), Combat->TryParry());
		Combat->Advance(0.25f);
		Stats->ApplyHit(MakeHit(100.f, 1.0f, 20.f));
		TestEqual(TEXT("Hit at 0.25 lands"), Stats->GetHealth(), 300.f, 1e-4f);
		TestEqual(TEXT("Hit at 0.25 costs poise"), Stats->GetPoise(), 10.f, 1e-4f);
	}

	// A move that cannot be parried lands, and the parry holds.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats);
		TestTrue(TEXT("Parry starts unparriable"), Combat->TryParry());
		Combat->Advance(0.15f);
		FAshHit Hit = MakeHit(100.f, 1.0f, 20.f);
		Hit.bCanBeParried = false;
		Stats->ApplyHit(Hit);
		TestEqual(TEXT("Unparriable hit lands in full"), Stats->GetHealth(), 300.f, 1e-4f);
		TestTrue(TEXT("Unparriable hit does not consume the parry"), Combat->IsParrying());
	}

	// Magic cannot be parried (god bosses' weapons can, their magic
	// cannot): a non-physical hit lands even inside the window.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats);
		TestTrue(TEXT("Parry starts magic"), Combat->TryParry());
		Combat->Advance(0.15f);
		FAshHit Hit = MakeHit(100.f, 1.0f, 20.f);
		Hit.Element = TEXT("Fire");
		Stats->ApplyHit(Hit);
		TestEqual(TEXT("Magic hit lands in full"), Stats->GetHealth(), 300.f, 1e-4f);
		TestTrue(TEXT("Magic hit does not consume the parry"), Combat->IsParrying());
	}

	// An invalid hit (no attack value) does not consume the parry.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats);
		TestTrue(TEXT("Parry starts invalid hit"), Combat->TryParry());
		Combat->Advance(0.15f);
		Stats->ApplyHit(MakeHit(0.f, 1.0f, 20.f));
		TestTrue(TEXT("Invalid hit leaves the parry active"), Combat->IsParryActive());
		TestEqual(TEXT("Invalid hit deals no damage"), Stats->GetHealth(), 400.f, 1e-4f);
	}

	// Not parrying at all: a hit lands normally.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats);
		(void)Combat;
		Stats->ApplyHit(MakeHit(100.f, 1.0f, 20.f));
		TestEqual(TEXT("Hit with no parry lands in full"), Stats->GetHealth(), 300.f, 1e-4f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshParryStaggerTest,
	"System.Ashes.Combat.ParryStagger",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshParryStaggerTest::RunTest(const FString& Parameters)
{
	// A normal attacker staggers on the first parry, for 2.5 s,
	// and is open to a critical hit while staggered.
	{
		UAshCombatComponent* Attacker = MakeCombat();
		TestFalse(TEXT("Not open to critical before a parry"), Attacker->IsOpenToCritical());
		Attacker->StaggerFromParry();
		TestEqual(TEXT("Parried attacker staggers"), (int32)Attacker->GetState(),
			(int32)EAshCombatState::Stagger);
		TestTrue(TEXT("Parried attacker is open to critical"), Attacker->IsOpenToCritical());
		TestEqual(TEXT("Parry stagger lasts 2.5 s"), Attacker->GetParryStaggerRemaining(), 2.5f, 1e-4f);
		Attacker->Advance(2.49f);
		TestEqual(TEXT("Still staggered at 2.49 s"), (int32)Attacker->GetState(),
			(int32)EAshCombatState::Stagger);
		TestTrue(TEXT("Still open to critical at 2.49 s"), Attacker->IsOpenToCritical());
		Attacker->Advance(0.01f);
		TestEqual(TEXT("Back to Idle at exactly 2.5 s"), (int32)Attacker->GetState(),
			(int32)EAshCombatState::Idle);
		TestFalse(TEXT("No longer open to critical at 2.5 s"), Attacker->IsOpenToCritical());
		TestEqual(TEXT("Parry stagger timer cleared"), Attacker->GetParryStaggerRemaining(), 0.f, 1e-4f);
	}

	// Parrying interrupts an attack in progress.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Attacker = MakeLinkedCombat(Stats);
		TestTrue(TEXT("Attack starts for parry interrupt"), Attacker->TryStartAttack(SwordLight1()));
		Attacker->Advance(0.10f);
		Attacker->StaggerFromParry();
		TestEqual(TEXT("Parry interrupts the attack"), (int32)Attacker->GetState(),
			(int32)EAshCombatState::Stagger);
		TestFalse(TEXT("Current move cleared by parry stagger"), Attacker->HasCurrentMove());
	}

	// Bosses take three parries: the first two do not stagger.
	{
		UAshCombatComponent* Boss = MakeCombat();
		Boss->SetIsBoss(true);
		TestTrue(TEXT("Boss flag set"), Boss->IsBoss());
		Boss->StaggerFromParry();
		TestEqual(TEXT("First boss parry does not stagger"), (int32)Boss->GetState(),
			(int32)EAshCombatState::Idle);
		TestEqual(TEXT("Boss parry count is 1"), Boss->GetParryHitsTaken(), 1);
		TestFalse(TEXT("Boss not open to critical after one parry"), Boss->IsOpenToCritical());
		Boss->StaggerFromParry();
		TestEqual(TEXT("Second boss parry does not stagger"), (int32)Boss->GetState(),
			(int32)EAshCombatState::Idle);
		TestEqual(TEXT("Boss parry count is 2"), Boss->GetParryHitsTaken(), 2);
		Boss->StaggerFromParry();
		TestEqual(TEXT("Third boss parry staggers"), (int32)Boss->GetState(),
			(int32)EAshCombatState::Stagger);
		TestTrue(TEXT("Boss open to critical after third parry"), Boss->IsOpenToCritical());
		TestEqual(TEXT("Boss parry count resets on stagger"), Boss->GetParryHitsTaken(), 0);
		Boss->Advance(2.5f);
		Boss->StaggerFromParry();
		TestEqual(TEXT("Next cycle needs three parries again"), (int32)Boss->GetState(),
			(int32)EAshCombatState::Idle);
		TestEqual(TEXT("Boss parry count restarts at 1"), Boss->GetParryHitsTaken(), 1);
	}

	// A dead attacker does not stagger.
	{
		UAshCombatComponent* Attacker = MakeCombat();
		TestTrue(TEXT("Attacker dies"), Attacker->TryTransitionTo(EAshCombatState::Dead));
		Attacker->StaggerFromParry();
		TestEqual(TEXT("Dead attacker stays Dead"), (int32)Attacker->GetState(),
			(int32)EAshCombatState::Dead);
		TestFalse(TEXT("Dead attacker is not open to critical"), Attacker->IsOpenToCritical());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshCriticalBackstabTest,
	"System.Ashes.Combat.CriticalBackstab",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshCriticalBackstabTest::RunTest(const FString& Parameters)
{
	// A broken poise pool opens the target to a critical hit, and
	// the stagger ending closes it again.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Target = MakeLinkedCombat(Stats);
		TestFalse(TEXT("Not open to critical before poise break"), Target->IsOpenToCritical());
		Stats->ApplyPoiseDamage(30.f);
		TestTrue(TEXT("Poise break opens to critical"), Target->IsOpenToCritical());
		Stats->Advance(0.99f);
		TestTrue(TEXT("Still open at 0.99 s of stagger"), Target->IsOpenToCritical());
		Stats->Advance(0.01f);
		TestFalse(TEXT("Poise stagger ending closes critical"), Target->IsOpenToCritical());
	}

	// A critical hit needs an open target, folds 3.0 into the
	// multiplier, consumes the opening, and the player cannot be
	// hurt while it plays.
	{
		UAshStatsComponent* AttackerStats = MakeStats(100);
		UAshCombatComponent* Attacker = MakeLinkedCombat(AttackerStats);
		UAshStatsComponent* TargetStats = MakeStats(100, 1000);
		UAshCombatComponent* Target = MakeLinkedCombat(TargetStats);
		Target->SetOpenToCritical(true);

		TestTrue(TEXT("Critical hit starts on an open target"),
			Attacker->TryCriticalHit(SwordLight1(), Target));
		TestFalse(TEXT("Critical consumes the opening"), Target->IsOpenToCritical());
		TestEqual(TEXT("Critical enters Attack"), (int32)Attacker->GetState(),
			(int32)EAshCombatState::Attack);
		TestTrue(TEXT("Critical attack is in progress"), Attacker->IsInCriticalAttack());
		TestEqual(TEXT("Critical folds 3.0 into the multiplier"),
			Attacker->GetEffectiveHitMultiplier(SwordLight1()), 3.0f, 1e-4f);
		TestTrue(TEXT("Player cannot be hurt while critical plays"), Attacker->IsInvulnerable());
		AttackerStats->ApplyHit(MakeHit(100.f, 1.0f, 20.f));
		TestEqual(TEXT("Hit during critical plays does no damage"), AttackerStats->GetHealth(), 400.f, 1e-4f);

		// The folded hit lands for 300% through the plain formula.
		TargetStats->ApplyHit(MakeHit(100.f, Attacker->GetEffectiveHitMultiplier(SwordLight1()), 20.f));
		TestEqual(TEXT("Folded critical hit deals 3x damage"), TargetStats->GetHealth(), 700.f, 1e-4f);

		Attacker->Advance(0.91f);
		TestTrue(TEXT("Still critical at 0.91 s"), Attacker->IsInCriticalAttack());
		Attacker->Advance(0.01f);
		TestEqual(TEXT("Critical attack finishes at 0.92 s"), (int32)Attacker->GetState(),
			(int32)EAshCombatState::Idle);
		TestFalse(TEXT("No longer critical after finishing"), Attacker->IsInCriticalAttack());
		TestEqual(TEXT("Multiplier back to the move's own"), Attacker->GetEffectiveHitMultiplier(SwordLight1()), 1.0f, 1e-4f);
	}

	// Without an opening a critical hit is refused and changes
	// nothing; the opening survives a stamina refusal.
	{
		UAshStatsComponent* AttackerStats = MakeStats(100);
		UAshCombatComponent* Attacker = MakeLinkedCombat(AttackerStats);
		UAshCombatComponent* Target = MakeCombat();
		TestFalse(TEXT("Critical refused without an opening"),
			Attacker->TryCriticalHit(SwordLight1(), Target));
		TestEqual(TEXT("Refused critical leaves Idle"), (int32)Attacker->GetState(),
			(int32)EAshCombatState::Idle);

		Target->SetOpenToCritical(true);
		UAshStatsComponent* PoorStats = MakeStats(10);
		UAshCombatComponent* PoorAttacker = MakeLinkedCombat(PoorStats);
		TestFalse(TEXT("Critical refused at 10 stamina for a 14-cost move"),
			PoorAttacker->TryCriticalHit(SwordLight1(), Target));
		TestTrue(TEXT("Opening survives a stamina refusal"), Target->IsOpenToCritical());
		TestEqual(TEXT("Stamina refusal spends nothing"), PoorStats->GetStamina(), 10.f, 1e-4f);
	}

	// Backstab: within 1.5 m and 45 degrees behind an unaware
	// enemy, 250%. The edges are UAshMath::IsBackstab's.
	{
		UAshCombatComponent* Attacker = MakeCombat();
		TestTrue(TEXT("Backstab at the edges starts"),
			Attacker->TryBackstab(SwordLight1(), 1.5f, 45.f, false));
		TestTrue(TEXT("Backstab attack is in progress"), Attacker->IsCurrentAttackBackstab());
		TestEqual(TEXT("Backstab folds 2.5 into the multiplier"),
			Attacker->GetEffectiveHitMultiplier(SwordLight1()), 2.5f, 1e-4f);
		TestFalse(TEXT("Backstab does not grant critical invulnerability"), Attacker->IsInvulnerable());
		Attacker->Advance(0.92f);
		TestFalse(TEXT("Backstab flag clears on finish"), Attacker->IsCurrentAttackBackstab());
	}

	{
		UAshCombatComponent* TooFar = MakeCombat();
		TestFalse(TEXT("Backstab refused at 1.51 m"), TooFar->TryBackstab(SwordLight1(), 1.51f, 45.f, false));
		TestEqual(TEXT("Too-far backstab leaves Idle"), (int32)TooFar->GetState(),
			(int32)EAshCombatState::Idle);

		UAshCombatComponent* TooWide = MakeCombat();
		TestFalse(TEXT("Backstab refused at 46 degrees"), TooWide->TryBackstab(SwordLight1(), 1.0f, 46.f, false));

		UAshCombatComponent* Aware = MakeCombat();
		TestFalse(TEXT("Backstab refused against an aware enemy"), Aware->TryBackstab(SwordLight1(), 1.0f, 0.f, true));

		UAshCombatComponent* Negative = MakeCombat();
		TestTrue(TEXT("Backstab at -45 degrees starts"), Negative->TryBackstab(SwordLight1(), 1.0f, -45.f, false));
	}
	return true;
}
