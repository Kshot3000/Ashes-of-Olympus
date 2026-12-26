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

// Link combat to stats the way a character would: SetStatsComponent
// also wires the reverse link ApplyHit uses for invulnerability.
UAshCombatComponent* MakeLinkedCombat(UAshStatsComponent* Stats, float EquipLoad, float MaxEquipLoad)
{
	UAshCombatComponent* Combat = MakeCombat();
	Combat->SetStatsComponent(Stats);
	Combat->SetEquipLoad(EquipLoad, MaxEquipLoad);
	return Combat;
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshDodgeParamsTest,
	"System.Ashes.Combat.DodgeParams",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshDodgeParamsTest::RunTest(const FString& Parameters)
{
	// The document 02 dodge table, as a pure lookup.
	const UAshMath::FDodgeParams Light = UAshMath::GetDodgeParams(UAshMath::EAshLoadClass::Light);
	TestEqual(TEXT("Light total length"), Light.TotalDuration, 0.65f, 1e-4f);
	TestEqual(TEXT("Light invulnerable from"), Light.InvulnerableFrom, 0.03f, 1e-4f);
	TestEqual(TEXT("Light invulnerable to"), Light.InvulnerableTo, 0.45f, 1e-4f);
	TestEqual(TEXT("Light distance"), Light.Distance, 4.5f, 1e-4f);
	TestEqual(TEXT("Light stamina cost"), Light.StaminaCost, 15.f, 1e-4f);

	const UAshMath::FDodgeParams Medium = UAshMath::GetDodgeParams(UAshMath::EAshLoadClass::Medium);
	TestEqual(TEXT("Medium total length"), Medium.TotalDuration, 0.70f, 1e-4f);
	TestEqual(TEXT("Medium invulnerable from"), Medium.InvulnerableFrom, 0.03f, 1e-4f);
	TestEqual(TEXT("Medium invulnerable to"), Medium.InvulnerableTo, 0.40f, 1e-4f);
	TestEqual(TEXT("Medium distance"), Medium.Distance, 4.0f, 1e-4f);
	TestEqual(TEXT("Medium stamina cost"), Medium.StaminaCost, 18.f, 1e-4f);

	const UAshMath::FDodgeParams Heavy = UAshMath::GetDodgeParams(UAshMath::EAshLoadClass::Heavy);
	TestEqual(TEXT("Heavy total length"), Heavy.TotalDuration, 0.95f, 1e-4f);
	TestEqual(TEXT("Heavy invulnerable from"), Heavy.InvulnerableFrom, 0.05f, 1e-4f);
	TestEqual(TEXT("Heavy invulnerable to"), Heavy.InvulnerableTo, 0.30f, 1e-4f);
	TestEqual(TEXT("Heavy distance"), Heavy.Distance, 2.8f, 1e-4f);
	TestEqual(TEXT("Heavy stamina cost"), Heavy.StaminaCost, 24.f, 1e-4f);

	// Load class comes from the equip-load ratio (UAshMath).
	UAshCombatComponent* Combat = MakeCombat();
	TestEqual(TEXT("Default load class is Light"), (int32)Combat->GetDodgeLoadClass(),
		(int32)UAshMath::EAshLoadClass::Light);
	Combat->SetEquipLoad(13.49f, 45.f);
	TestEqual(TEXT("Just under 30% is Light"), (int32)Combat->GetDodgeLoadClass(),
		(int32)UAshMath::EAshLoadClass::Light);
	Combat->SetEquipLoad(13.5f, 45.f);
	TestEqual(TEXT("30% is Medium"), (int32)Combat->GetDodgeLoadClass(),
		(int32)UAshMath::EAshLoadClass::Medium);
	Combat->SetEquipLoad(31.5f, 45.f);
	TestEqual(TEXT("70% is Medium"), (int32)Combat->GetDodgeLoadClass(),
		(int32)UAshMath::EAshLoadClass::Medium);
	Combat->SetEquipLoad(31.6f, 45.f);
	TestEqual(TEXT("Just over 70% is Heavy"), (int32)Combat->GetDodgeLoadClass(),
		(int32)UAshMath::EAshLoadClass::Heavy);
	Combat->SetEquipLoad(1.f, 0.f);
	TestEqual(TEXT("No load capacity is Heavy"), (int32)Combat->GetDodgeLoadClass(),
		(int32)UAshMath::EAshLoadClass::Heavy);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshDodgeTimingTest,
	"System.Ashes.Combat.DodgeTiming",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshDodgeTimingTest::RunTest(const FString& Parameters)
{
	// Light: total 0.65, invulnerable 0.03..0.45, cost 15.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 10.f, 45.f);
		TestFalse(TEXT("Not invulnerable before dodging"), Combat->IsInvulnerable());
		TestEqual(TEXT("Dodge total is 0 with no dodge"), Combat->GetDodgeTotalDuration(), 0.f, 1e-4f);
		TestTrue(TEXT("Light dodge starts from Idle"), Combat->TryDodge());
		TestEqual(TEXT("State is Dodge"), (int32)Combat->GetState(), (int32)EAshCombatState::Dodge);
		TestEqual(TEXT("Light dodge total"), Combat->GetDodgeTotalDuration(), 0.65f, 1e-4f);
		TestEqual(TEXT("Light dodge distance"), Combat->GetDodgeDistance(), 4.5f, 1e-4f);
		TestEqual(TEXT("Light dodge costs 15"), Stats->GetStamina(), 85.f, 1e-4f);
		TestFalse(TEXT("Not invulnerable at elapsed 0"), Combat->IsInvulnerable());
		Combat->Advance(0.02f);
		TestFalse(TEXT("Not invulnerable at 0.02"), Combat->IsInvulnerable());
		Combat->Advance(0.01f);
		TestTrue(TEXT("Invulnerable at exactly 0.03"), Combat->IsInvulnerable());
		Combat->Advance(0.41f);
		TestTrue(TEXT("Invulnerable at 0.44"), Combat->IsInvulnerable());
		Combat->Advance(0.01f);
		TestTrue(TEXT("Invulnerable at exactly 0.45"), Combat->IsInvulnerable());
		Combat->Advance(0.01f);
		TestFalse(TEXT("Not invulnerable at 0.46"), Combat->IsInvulnerable());
		Combat->Advance(0.18f);
		TestEqual(TEXT("Still Dodge at 0.64"), (int32)Combat->GetState(), (int32)EAshCombatState::Dodge);
		Combat->Advance(0.01f);
		TestEqual(TEXT("Back to Idle at exactly 0.65"), (int32)Combat->GetState(), (int32)EAshCombatState::Idle);
		TestEqual(TEXT("Dodge elapsed cleared after finishing"), Combat->GetDodgeElapsed(), 0.f, 1e-4f);
		TestFalse(TEXT("Not invulnerable after finishing"), Combat->IsInvulnerable());
	}

	// Medium: total 0.70, invulnerable 0.03..0.40, cost 18.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 22.5f, 45.f);
		TestTrue(TEXT("Medium dodge starts"), Combat->TryDodge());
		TestEqual(TEXT("Medium dodge total"), Combat->GetDodgeTotalDuration(), 0.70f, 1e-4f);
		TestEqual(TEXT("Medium dodge distance"), Combat->GetDodgeDistance(), 4.0f, 1e-4f);
		TestEqual(TEXT("Medium dodge costs 18"), Stats->GetStamina(), 82.f, 1e-4f);
		Combat->Advance(0.40f);
		TestTrue(TEXT("Medium invulnerable at exactly 0.40"), Combat->IsInvulnerable());
		Combat->Advance(0.01f);
		TestFalse(TEXT("Medium not invulnerable at 0.41"), Combat->IsInvulnerable());
		Combat->Advance(0.29f);
		TestEqual(TEXT("Medium back to Idle at 0.70"), (int32)Combat->GetState(), (int32)EAshCombatState::Idle);
	}

	// Heavy: total 0.95, invulnerable 0.05..0.30, cost 24.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 40.f, 45.f);
		TestTrue(TEXT("Heavy dodge starts"), Combat->TryDodge());
		TestEqual(TEXT("Heavy dodge total"), Combat->GetDodgeTotalDuration(), 0.95f, 1e-4f);
		TestEqual(TEXT("Heavy dodge distance"), Combat->GetDodgeDistance(), 2.8f, 1e-4f);
		TestEqual(TEXT("Heavy dodge costs 24"), Stats->GetStamina(), 76.f, 1e-4f);
		Combat->Advance(0.04f);
		TestFalse(TEXT("Heavy not invulnerable at 0.04"), Combat->IsInvulnerable());
		Combat->Advance(0.01f);
		TestTrue(TEXT("Heavy invulnerable at exactly 0.05"), Combat->IsInvulnerable());
		Combat->Advance(0.25f);
		TestTrue(TEXT("Heavy invulnerable at exactly 0.30"), Combat->IsInvulnerable());
		Combat->Advance(0.01f);
		TestFalse(TEXT("Heavy not invulnerable at 0.31"), Combat->IsInvulnerable());
		Combat->Advance(0.64f);
		TestEqual(TEXT("Heavy back to Idle at 0.95"), (int32)Combat->GetState(), (int32)EAshCombatState::Idle);
	}

	// Without a stats component the timing still runs (M1-06 style).
	UAshCombatComponent* Bare = MakeCombat();
	TestTrue(TEXT("Dodge runs with no stats component"), Bare->TryDodge());
	Bare->Advance(0.65f);
	TestEqual(TEXT("Bare dodge finishes to Idle"), (int32)Bare->GetState(), (int32)EAshCombatState::Idle);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshDodgeInvulnerableHitsTest,
	"System.Ashes.Combat.DodgeInvulnerableHits",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshDodgeInvulnerableHitsTest::RunTest(const FString& Parameters)
{
	UAshStatsComponent* Stats = MakeStats(100);
	UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 10.f, 45.f);
	UHitResolvedRecorder* Recorder = NewObject<UHitResolvedRecorder>();
	Stats->OnHitResolved.AddDynamic(Recorder, &UHitResolvedRecorder::HandleHitResolved);

	// Before the window (0.02 < 0.03) a hit lands normally.
	TestTrue(TEXT("Dodge starts"), Combat->TryDodge());
	Combat->Advance(0.02f);
	Stats->ApplyHit(MakeHit(100.f, 1.0f, 20.f));
	TestEqual(TEXT("Hit before the window lands"), Stats->GetHealth(), 300.f, 1e-4f);
	TestEqual(TEXT("Hit before the window costs poise"), Stats->GetPoise(), 10.f, 1e-4f);
	TestEqual(TEXT("Hit before the window fires once"), Recorder->EventCount, 1);

	// Inside the window a hit does nothing: no damage, no poise,
	// no event -- even repeated.
	Combat->Advance(0.01f); // elapsed 0.03
	Stats->ApplyHit(MakeHit(100.f, 1.0f, 20.f));
	Stats->ApplyHit(MakeHit(100.f, 1.0f, 20.f));
	TestEqual(TEXT("Hits inside the window do no damage"), Stats->GetHealth(), 300.f, 1e-4f);
	TestEqual(TEXT("Hits inside the window do no poise damage"), Stats->GetPoise(), 10.f, 1e-4f);
	TestEqual(TEXT("Hits inside the window fire no event"), Recorder->EventCount, 1);

	// One 0.01 after the window (0.46 > 0.45) a hit lands.
	Combat->Advance(0.43f);
	Stats->ApplyHit(MakeHit(100.f, 1.0f, 10.f));
	TestEqual(TEXT("Hit 0.01 after the window lands"), Stats->GetHealth(), 200.f, 1e-4f);
	TestEqual(TEXT("Hit 0.01 after the window fires"), Recorder->EventCount, 2);

	// After the dodge finishes a hit lands again.
	Combat->Advance(0.19f); // elapsed 0.65, back to Idle
	TestEqual(TEXT("Dodge finished"), (int32)Combat->GetState(), (int32)EAshCombatState::Idle);
	Stats->ApplyHit(MakeHit(100.f, 1.0f, 0.f));
	TestEqual(TEXT("Hit after the dodge lands"), Stats->GetHealth(), 100.f, 1e-4f);
	TestEqual(TEXT("Hit after the dodge fires"), Recorder->EventCount, 3);

	// A dodge interrupted by Stagger loses its invulnerability.
	TestTrue(TEXT("Second dodge starts"), Combat->TryDodge());
	Combat->Advance(0.10f);
	TestTrue(TEXT("Invulnerable mid-dodge"), Combat->IsInvulnerable());
	TestTrue(TEXT("Stagger interrupts the dodge"), Combat->TryTransitionTo(EAshCombatState::Stagger));
	TestFalse(TEXT("Interrupted dodge is not invulnerable"), Combat->IsInvulnerable());
	Stats->ApplyHit(MakeHit(100.f, 1.0f, 0.f));
	TestEqual(TEXT("Hit after interruption lands"), Stats->GetHealth(), 0.f, 1e-4f);
	TestEqual(TEXT("Hit after interruption fires"), Recorder->EventCount, 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshDodgeStaminaGateTest,
	"System.Ashes.Combat.DodgeStaminaGate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshDodgeStaminaGateTest::RunTest(const FString& Parameters)
{
	// Light costs 15: 14 stamina refuses and changes nothing.
	{
		UAshStatsComponent* Stats = MakeStats(14);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 10.f, 45.f);
		TestFalse(TEXT("Dodge refused at 14 stamina"), Combat->TryDodge());
		TestEqual(TEXT("Refused dodge leaves Idle"), (int32)Combat->GetState(), (int32)EAshCombatState::Idle);
		TestEqual(TEXT("Refused dodge spends nothing"), Stats->GetStamina(), 14.f, 1e-4f);
	}

	// Exactly the cost may be spent, down to zero.
	{
		UAshStatsComponent* Stats = MakeStats(15);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 10.f, 45.f);
		TestTrue(TEXT("Dodge may spend the pool to zero"), Combat->TryDodge());
		TestEqual(TEXT("Stamina at zero after exact dodge"), Stats->GetStamina(), 0.f, 1e-4f);
	}

	// Dodge from Guard also spends.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 10.f, 45.f);
		TestTrue(TEXT("Guard entered"), Combat->TryTransitionTo(EAshCombatState::Guard));
		TestTrue(TEXT("Dodge from Guard starts"), Combat->TryDodge());
		TestEqual(TEXT("Dodge from Guard costs 15"), Stats->GetStamina(), 85.f, 1e-4f);
	}

	// A buffered dodge is re-checked when it fires: Light 1
	// (cost 14) leaves 6 of 20, so the Light dodge (15) fails
	// and the attack runs on.
	{
		UAshStatsComponent* Stats = MakeStats(20);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 10.f, 45.f);
		TestTrue(TEXT("Light 1 starts with 20 stamina"), Combat->TryStartAttack(SwordLight1()));
		Combat->Advance(0.50f);
		TestFalse(TEXT("Dodge buffered before the cancel point"), Combat->TryDodge());
		Combat->Advance(0.10f);
		FAshMoveRow Current;
		TestTrue(TEXT("Unfunded buffered dodge does not fire"), Combat->GetCurrentMove(Current)
			&& Current.Id == FName(TEXT("M_SwordLight1")));
		TestEqual(TEXT("Still in the attack after the failed dodge"), (int32)Combat->GetState(),
			(int32)EAshCombatState::Attack);
		TestFalse(TEXT("Buffer consumed by the failed dodge"), Combat->HasBufferedInput());
		TestEqual(TEXT("Stamina untouched by the failed dodge"), Stats->GetStamina(), 6.f, 1e-4f);
		Combat->Advance(0.32f);
		TestEqual(TEXT("Original attack finishes after a failed dodge"), (int32)Combat->GetState(),
			(int32)EAshCombatState::Idle);
	}

	// Funded, the buffered dodge fires at the cancel point.
	{
		UAshStatsComponent* Stats = MakeStats(100);
		UAshCombatComponent* Combat = MakeLinkedCombat(Stats, 10.f, 45.f);
		TestTrue(TEXT("Light 1 starts"), Combat->TryStartAttack(SwordLight1()));
		Combat->Advance(0.50f);
		TestFalse(TEXT("Dodge buffered"), Combat->TryDodge());
		Combat->Advance(0.10f);
		TestEqual(TEXT("Buffered dodge enters Dodge at the cancel point"), (int32)Combat->GetState(),
			(int32)EAshCombatState::Dodge);
		TestEqual(TEXT("Attack and dodge costs both spent"), Stats->GetStamina(), 71.f, 1e-4f);
		TestEqual(TEXT("Dodge elapsed resets on the fire"), Combat->GetDodgeElapsed(), 0.f, 1e-4f);
		Combat->Advance(0.03f);
		TestTrue(TEXT("Dodge invulnerable 0.03 after the fire"), Combat->IsInvulnerable());
	}
	return true;
}
