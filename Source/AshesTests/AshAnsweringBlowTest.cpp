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

UAshStatsComponent* MakeStats(int32 MaxStamina, int32 MaxHealth = 400, int32 MaxPoise = 30)
{
	UAshStatsComponent* Stats = NewObject<UAshStatsComponent>();
	Stats->InitializeWithMaxima(MaxHealth, MaxStamina, 60, MaxPoise);
	return Stats;
}

UAshCombatComponent* MakeLinkedGuard(UAshStatsComponent* Stats, float Protection, float Strength)
{
	UAshCombatComponent* Combat = MakeCombat();
	Combat->SetStatsComponent(Stats);
	Combat->SetFacing(FVector::ForwardVector);
	Combat->SetGuardStats(Protection, Strength);
	return Combat;
}

// Move rows with the exact values of Data/moves.csv.
FAshMoveRow MakeMove(const TCHAR* Id, const TCHAR* AnimTag, float WindUp, float Active,
	float Recovery, float CancelAt, float DamageMult, float PoiseDamage, float StaminaCost)
{
	FAshMoveRow Move;
	Move.Id = Id;
	Move.Owner = TEXT("Player");
	Move.AnimTag = AnimTag;
	Move.WindUp = WindUp;
	Move.Active = Active;
	Move.Recovery = Recovery;
	Move.CancelAt = CancelAt;
	Move.DamageMult = DamageMult;
	Move.PoiseDamage = PoiseDamage;
	Move.StaminaCost = StaminaCost;
	return Move;
}

FAshMoveRow SwordLight1()
{
	return MakeMove(TEXT("M_SwordLight1"), TEXT("SwordLight1"), 0.35f, 0.12f, 0.45f, 0.60f, 1.0f, 20.f, 14.f);
}

FAshMoveRow SwordHeavy()
{
	return MakeMove(TEXT("M_SwordHeavy"), TEXT("SwordHeavy"), 0.55f, 0.14f, 0.65f, 0.95f, 1.5f, 38.f, 22.f);
}

FAshMoveRow SwordHeavyCharged()
{
	return MakeMove(TEXT("M_SwordHeavyCharged"), TEXT("SwordHeavyCharged"), 1.15f, 0.16f, 0.70f, 1.60f, 2.3f, 65.f, 30.f);
}

FAshMoveRow JumpAttack()
{
	return MakeMove(TEXT("M_JumpAttack"), TEXT("JumpAttack"), 0.0f, 0.18f, 0.55f, 0.35f, 1.4f, 40.f, 20.f);
}

// A hit travelling from an attacker AngleDegrees away from the
// defender's facing (0 = straight ahead).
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshTwoHandedMathTest,
	"System.Ashes.Math.TwoHandedStrength",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshTwoHandedMathTest::RunTest(const FString& Parameters)
{
	// Strength x 1.5 for scaling, up to 99 (document 09).
	TestEqual(TEXT("Two-handed strength 0"), UAshMath::TwoHandedStrength(0.f), 0.f, 1e-4f);
	TestEqual(TEXT("Two-handed strength 10"), UAshMath::TwoHandedStrength(10.f), 15.f, 1e-4f);
	TestEqual(TEXT("Two-handed strength 20"), UAshMath::TwoHandedStrength(20.f), 30.f, 1e-4f);
	TestEqual(TEXT("Two-handed strength 40"), UAshMath::TwoHandedStrength(40.f), 60.f, 1e-4f);
	TestEqual(TEXT("Two-handed strength 65"), UAshMath::TwoHandedStrength(65.f), 97.5f, 1e-4f);
	TestEqual(TEXT("Two-handed strength 66 caps at 99"), UAshMath::TwoHandedStrength(66.f), 99.f, 1e-4f);
	TestEqual(TEXT("Two-handed strength 67 stays capped"), UAshMath::TwoHandedStrength(67.f), 99.f, 1e-4f);
	TestEqual(TEXT("Two-handed strength 99"), UAshMath::TwoHandedStrength(99.f), 99.f, 1e-4f);
	TestEqual(TEXT("Two-handed strength above 99"), UAshMath::TwoHandedStrength(120.f), 99.f, 1e-4f);

	// Fed into AttackValue, two-handing lifts the scaling curve:
	// Strength 40 one-handed is S=0.60, two-handed (60) is S=0.85.
	TestEqual(TEXT("Attack one-handed Strength 40"), UAshMath::AttackValue(100.f, 0, 1.f, 0.f, 0.f, 0.f, 40, 10, 10, 10), 160.f, 1e-3f);
	TestEqual(TEXT("Attack two-handed Strength 40"), UAshMath::AttackValue(100.f, 0, 1.f, 0.f, 0.f, 0.f, UAshMath::TwoHandedStrength(40.f), 10, 10, 10), 185.f, 1e-3f);
	TestEqual(TEXT("Attack two-handed Strength 66 caps scaling"), UAshMath::AttackValue(100.f, 0, 1.f, 0.f, 0.f, 0.f, UAshMath::TwoHandedStrength(66.f), 10, 10, 10), 200.f, 1e-3f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshFallMathTest,
	"System.Ashes.Math.FallDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshFallMathTest::RunTest(const FString& Parameters)
{
	// Under 6 m no harm; 6 to 16 m a straight line 0% to 60% of
	// max health; 16 to 20 m stays at that 60% cap; over 20 m kills.
	TestEqual(TEXT("Fall fraction negative"), UAshMath::FallDamageFraction(-1.f), 0.f, 1e-4f);
	TestEqual(TEXT("Fall fraction 0 m"), UAshMath::FallDamageFraction(0.f), 0.f, 1e-4f);
	TestEqual(TEXT("Fall fraction just under 6 m"), UAshMath::FallDamageFraction(5.99f), 0.f, 1e-4f);
	TestEqual(TEXT("Fall fraction exactly 6 m"), UAshMath::FallDamageFraction(6.f), 0.f, 1e-4f);
	TestEqual(TEXT("Fall fraction 11 m (middle of the ramp)"), UAshMath::FallDamageFraction(11.f), 0.30f, 1e-4f);
	TestEqual(TEXT("Fall fraction 16 m"), UAshMath::FallDamageFraction(16.f), 0.60f, 1e-4f);
	TestEqual(TEXT("Fall fraction 18 m stays at cap"), UAshMath::FallDamageFraction(18.f), 0.60f, 1e-4f);
	TestEqual(TEXT("Fall fraction 20 m stays at cap"), UAshMath::FallDamageFraction(20.f), 0.60f, 1e-4f);
	TestEqual(TEXT("Fall fraction just over 20 m kills"), UAshMath::FallDamageFraction(20.01f), 1.0f, 1e-4f);
	TestEqual(TEXT("Fall fraction 25 m kills"), UAshMath::FallDamageFraction(25.f), 1.0f, 1e-4f);
	TestEqual(TEXT("Fall fraction 100 m kills"), UAshMath::FallDamageFraction(100.f), 1.0f, 1e-4f);

	TestEqual(TEXT("Fall damage 5 m of 400"), UAshMath::FallDamage(5.f, 400.f), 0.f, 1e-4f);
	TestEqual(TEXT("Fall damage 11 m of 400"), UAshMath::FallDamage(11.f, 400.f), 120.f, 1e-4f);
	TestEqual(TEXT("Fall damage 16 m of 400"), UAshMath::FallDamage(16.f, 400.f), 240.f, 1e-4f);
	TestEqual(TEXT("Fall damage 21 m of 400"), UAshMath::FallDamage(21.f, 400.f), 400.f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshFallDamageStatsTest,
	"System.Ashes.Stats.FallDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshFallDamageStatsTest::RunTest(const FString& Parameters)
{
	// A fall touches health only: no stamina, poise or hit event.
	{
		UAshStatsComponent* Stats = MakeStats(100, 400);
		TestEqual(TEXT("Fall 5.99 m deals nothing"), Stats->ApplyFallDamage(5.99f), 0.f, 1e-4f);
		TestEqual(TEXT("Health unchanged after 5.99 m"), Stats->GetHealth(), 400.f, 1e-4f);
		TestEqual(TEXT("Fall 6 m deals nothing"), Stats->ApplyFallDamage(6.f), 0.f, 1e-4f);
		TestEqual(TEXT("Fall 11 m deals 120"), Stats->ApplyFallDamage(11.f), 120.f, 1e-4f);
		TestEqual(TEXT("Health after 11 m"), Stats->GetHealth(), 280.f, 1e-4f);
		TestEqual(TEXT("Fall leaves stamina alone"), Stats->GetStamina(), 100.f, 1e-4f);
		TestEqual(TEXT("Fall leaves poise alone"), Stats->GetPoise(), 30.f, 1e-4f);
		TestFalse(TEXT("11 m fall does not kill"), Stats->IsDead());
	}

	{
		UAshStatsComponent* Stats = MakeStats(100, 400);
		TestEqual(TEXT("Fall 16 m deals 60%"), Stats->ApplyFallDamage(16.f), 240.f, 1e-4f);
		TestEqual(TEXT("Health after 16 m"), Stats->GetHealth(), 160.f, 1e-4f);
	}

	{
		UAshStatsComponent* Stats = MakeStats(100, 400);
		TestEqual(TEXT("Fall 20 m deals 60%"), Stats->ApplyFallDamage(20.f), 240.f, 1e-4f);
		TestEqual(TEXT("Health after 20 m"), Stats->GetHealth(), 160.f, 1e-4f);
		TestFalse(TEXT("20 m fall does not kill"), Stats->IsDead());
	}

	{
		UAshStatsComponent* Stats = MakeStats(100, 400);
		TestEqual(TEXT("Fall 20.01 m kills"), Stats->ApplyFallDamage(20.01f), 400.f, 1e-4f);
		TestEqual(TEXT("Health after lethal fall"), Stats->GetHealth(), 0.f, 1e-4f);
		TestTrue(TEXT("Lethal fall kills"), Stats->IsDead());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshAnsweringBlowParamsTest,
	"System.Ashes.Combat.AnsweringBlowParams",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshAnsweringBlowParamsTest::RunTest(const FString& Parameters)
{
	// Document 09: window 0.4 s, wind-up 0.30, 160%, 55 poise, 20 stamina.
	const UAshMath::FAnsweringBlowParams Params = UAshMath::GetAnsweringBlowParams();
	TestEqual(TEXT("Answering Blow window"), Params.Window, 0.4f, 1e-4f);
	TestEqual(TEXT("Answering Blow wind-up"), Params.WindUp, 0.30f, 1e-4f);
	TestEqual(TEXT("Answering Blow damage multiplier"), Params.DamageMult, 1.6f, 1e-4f);
	TestEqual(TEXT("Answering Blow poise damage"), Params.PoiseDamage, 55.f, 1e-4f);
	TestEqual(TEXT("Answering Blow stamina cost"), Params.StaminaCost, 20.f, 1e-4f);

	TestTrue(TEXT("SwordHeavy is a heavy"), UAshCombatComponent::IsHeavyMove(SwordHeavy()));
	TestTrue(TEXT("Charged heavy is a heavy"), UAshCombatComponent::IsHeavyMove(SwordHeavyCharged()));
	TestFalse(TEXT("Light is not a heavy"), UAshCombatComponent::IsHeavyMove(SwordLight1()));
	TestFalse(TEXT("Jump attack is not a heavy"), UAshCombatComponent::IsHeavyMove(JumpAttack()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshAnsweringBlowWindowTest,
	"System.Ashes.Combat.AnsweringBlowWindow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshAnsweringBlowWindowTest::RunTest(const FString& Parameters)
{
	// No window before any block: a heavy is an ordinary refusal.
	{
		UAshCombatComponent* Combat = MakeCombat();
		TestFalse(TEXT("No window initially"), Combat->IsAnsweringBlowWindowOpen());
		TestEqual(TEXT("No time remaining initially"), Combat->GetAnsweringBlowTimeRemaining(), 0.f, 1e-4f);
		TestFalse(TEXT("Heavy refused with no window"), Combat->TryAnsweringBlow(SwordHeavy()));
		TestEqual(TEXT("Refusal leaves Idle"), (int32)Combat->GetState(), (int32)EAshCombatState::Idle);
	}

	// A funded blocked hit arms the window; it runs out at 0.4 s,
	// inclusive at exactly 0.4 and closed at 0.41.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedGuard(Stats, 0.5f, 1.0f);
		TestTrue(TEXT("Guard entered for window"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestTrue(TEXT("Block opens the window"), Combat->IsAnsweringBlowWindowOpen());
		TestEqual(TEXT("Window remaining at the block"), Combat->GetAnsweringBlowTimeRemaining(), 0.4f, 1e-4f);
		Combat->Advance(0.39f);
		TestTrue(TEXT("Window open at 0.39 s"), Combat->IsAnsweringBlowWindowOpen());
		Combat->Advance(0.01f);
		TestTrue(TEXT("Window open at exactly 0.4 s"), Combat->IsAnsweringBlowWindowOpen());
		Combat->Advance(0.01f);
		TestFalse(TEXT("Window closed at 0.41 s"), Combat->IsAnsweringBlowWindowOpen());
		TestFalse(TEXT("Heavy refused after the window"), Combat->TryAnsweringBlow(SwordHeavy()));
		TestTrue(TEXT("Expired refusal leaves the guard held"), Combat->IsGuarding());
		TestEqual(TEXT("Expired refusal spends nothing"), Stats->GetStamina(), 82.f, 1e-4f);
	}

	// At exactly 0.4 s the blow still starts, directly from Guard.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedGuard(Stats, 0.5f, 1.0f);
		TestTrue(TEXT("Guard entered for edge start"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		Combat->Advance(0.40f);
		TestTrue(TEXT("Answering Blow starts at exactly 0.4 s"), Combat->TryAnsweringBlow(SwordHeavy()));
		TestEqual(TEXT("Answering Blow enters Attack"), (int32)Combat->GetState(), (int32)EAshCombatState::Attack);
	}

	// A second block refreshes the window.
	{
		UAshStatsComponent* Stats = MakeStats(200);
		UAshCombatComponent* Combat = MakeLinkedGuard(Stats, 0.5f, 1.0f);
		TestTrue(TEXT("Guard entered for refresh"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		Combat->Advance(0.30f);
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("Second block resets the window"), Combat->GetAnsweringBlowTimeRemaining(), 0.4f, 1e-4f);
		Combat->Advance(0.39f);
		TestTrue(TEXT("Refreshed window still open at 0.39 s"), Combat->IsAnsweringBlowWindowOpen());
	}

	// A hit outside the guard arc, and a guard-breaking hit, do
	// not open the window.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedGuard(Stats, 0.5f, 1.0f);
		TestTrue(TEXT("Guard entered for behind hit"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(180.f, 100.f, 1.f, 20.f));
		TestFalse(TEXT("Hit from behind opens no window"), Combat->IsAnsweringBlowWindowOpen());
		TestEqual(TEXT("Behind hit lands in full"), Stats->GetHealth(), 300.f, 1e-4f);
	}

	{
		UAshStatsComponent* Stats = MakeStats(18);
		UAshCombatComponent* Combat = MakeLinkedGuard(Stats, 0.5f, 1.0f);
		TestTrue(TEXT("Guard entered for break"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("Breaking hit staggers"), (int32)Combat->GetState(), (int32)EAshCombatState::Stagger);
		TestFalse(TEXT("Guard break opens no window"), Combat->IsAnsweringBlowWindowOpen());
		TestFalse(TEXT("No Answering Blow out of the stagger"), Combat->TryAnsweringBlow(SwordHeavy()));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshAnsweringBlowAttackTest,
	"System.Ashes.Combat.AnsweringBlowAttack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshAnsweringBlowAttackTest::RunTest(const FString& Parameters)
{
	// The blow runs the heavy's active/recovery but with the
	// document 09 wind-up, damage, poise and cost; the window is
	// consumed and the flag clears when the attack finishes.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedGuard(Stats, 0.5f, 1.0f);
		TestTrue(TEXT("Guard entered for blow"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestEqual(TEXT("Stamina after the guard cost"), Stats->GetStamina(), 82.f, 1e-4f);
		TestTrue(TEXT("Answering Blow starts"), Combat->TryAnsweringBlow(SwordHeavy()));
		TestTrue(TEXT("Is an Answering Blow attack"), Combat->IsCurrentAnsweringBlow());
		TestFalse(TEXT("Window consumed on start"), Combat->IsAnsweringBlowWindowOpen());
		TestEqual(TEXT("Answering Blow spends 20 stamina"), Stats->GetStamina(), 62.f, 1e-4f);
		FAshMoveRow Current;
		TestTrue(TEXT("Current move exists"), Combat->GetCurrentMove(Current));
		TestEqual(TEXT("Wind-up is the Answering Blow 0.30"), Current.WindUp, 0.30f, 1e-4f);
		TestEqual(TEXT("Active kept from the heavy"), Current.Active, 0.14f, 1e-4f);
		TestEqual(TEXT("Recovery kept from the heavy"), Current.Recovery, 0.65f, 1e-4f);
		TestEqual(TEXT("Damage is 160%"), Current.DamageMult, 1.6f, 1e-4f);
		TestEqual(TEXT("Poise damage is 55"), Current.PoiseDamage, 55.f, 1e-4f);
		TestEqual(TEXT("Stamina cost is 20"), Current.StaminaCost, 20.f, 1e-4f);
		TestEqual(TEXT("Total duration is 1.09"), Combat->GetAttackTotalDuration(), 1.09f, 1e-4f);
		TestEqual(TEXT("Phase is wind-up at start"), (int32)Combat->GetCurrentPhase(), (int32)EAshAttackPhase::WindUp);
		Combat->Advance(0.30f);
		TestEqual(TEXT("Active at exactly 0.30"), (int32)Combat->GetCurrentPhase(), (int32)EAshAttackPhase::Active);
		Combat->Advance(0.78f);
		TestEqual(TEXT("Still attacking at 1.08"), (int32)Combat->GetState(), (int32)EAshCombatState::Attack);
		Combat->Advance(0.01f);
		TestEqual(TEXT("Back to Idle at 1.09"), (int32)Combat->GetState(), (int32)EAshCombatState::Idle);
		TestFalse(TEXT("Flag clears on finish"), Combat->IsCurrentAnsweringBlow());
		TestFalse(TEXT("No second blow without a new block"), Combat->TryAnsweringBlow(SwordHeavy()));
	}

	// A light move does not spend the window; a heavy after it
	// still lands, and releasing the guard first also works.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedGuard(Stats, 0.5f, 1.0f);
		TestTrue(TEXT("Guard entered for light refusal"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 20.f));
		TestFalse(TEXT("Light refused as an Answering Blow"), Combat->TryAnsweringBlow(SwordLight1()));
		TestTrue(TEXT("Light refusal keeps the window"), Combat->IsAnsweringBlowWindowOpen());
		TestTrue(TEXT("Light refusal keeps the guard"), Combat->IsGuarding());
		TestTrue(TEXT("Release guard within the window"), Combat->TryReleaseGuard());
		TestTrue(TEXT("Heavy from Idle still answers"), Combat->TryAnsweringBlow(SwordHeavy()));
	}

	// Stamina below 20 refuses without leaving Guard or spending;
	// the window survives for a later attempt.
	{
		UAshStatsComponent* Stats = MakeStats(19);
		UAshCombatComponent* Combat = MakeLinkedGuard(Stats, 0.5f, 1.0f);
		TestTrue(TEXT("Guard entered for stamina refusal"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 0.f));
		TestTrue(TEXT("Zero-poise block opens the window"), Combat->IsAnsweringBlowWindowOpen());
		TestFalse(TEXT("Heavy refused at 19 stamina"), Combat->TryAnsweringBlow(SwordHeavy()));
		TestTrue(TEXT("Stamina refusal keeps the guard"), Combat->IsGuarding());
		TestEqual(TEXT("Stamina refusal spends nothing"), Stats->GetStamina(), 19.f, 1e-4f);
		TestTrue(TEXT("Stamina refusal keeps the window"), Combat->IsAnsweringBlowWindowOpen());
	}

	// Exactly 20 stamina spends to zero and starts.
	{
		UAshStatsComponent* Stats = MakeStats(20);
		UAshCombatComponent* Combat = MakeLinkedGuard(Stats, 0.5f, 1.0f);
		TestTrue(TEXT("Guard entered for exact stamina"), Combat->TryGuard());
		Stats->ApplyHit(MakeHitAtAngle(0.f, 100.f, 1.f, 0.f));
		TestTrue(TEXT("Heavy starts at exactly 20 stamina"), Combat->TryAnsweringBlow(SwordHeavy()));
		TestEqual(TEXT("Exact stamina spends to zero"), Stats->GetStamina(), 0.f, 1e-4f);
	}
	return true;
}
