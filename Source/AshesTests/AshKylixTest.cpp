#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshCombatComponent.h"
#include "AshHearth.h"
#include "AshKylixComponent.h"
#include "AshPlayerCharacter.h"
#include "AshStatsComponent.h"
#include "AshTestHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"

// M1-22: the Kylix (document 02). A sip takes 1.3 seconds and
// heals at 0.8 seconds (45% of max health + 60, through
// UAshMath), starting with 4 sips and reaching 14. Being hit
// before 0.8 seconds cancels the heal but still uses the sip.
// All timing is graphics-off: tests drive Advance directly,
// and hits go through the real UAshStatsComponent::ApplyHit.

namespace
{
UAshKylixComponent* MakeKylix(UAshStatsComponent* Stats, UAshCombatComponent* Combat, int32 MaxHealth = 400)
{
	UAshKylixComponent* Kylix = NewObject<UAshKylixComponent>();
	if (Stats != nullptr)
	{
		Stats->InitializeWithMaxima(MaxHealth, 100, 60);
	}
	Kylix->SetStatsComponent(Stats);
	Kylix->SetCombatComponent(Combat);
	return Kylix;
}

FAshHit MakeHit(float AttackValue)
{
	FAshHit Hit;
	Hit.AttackValue = AttackValue;
	Hit.DamageMult = 1.f;
	Hit.PoiseDamage = 0.f;
	return Hit;
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshKylixSipsTest,
	"System.Ashes.Kylix.SipsStartFourMaxFourteen",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshKylixSipsTest::RunTest(const FString& Parameters)
{
	UAshKylixComponent* Kylix = NewObject<UAshKylixComponent>();
	TestEqual(TEXT("Kylix starts with 4 sips"), Kylix->GetSips(), 4);
	TestEqual(TEXT("Kylix reaches 14 sips"), Kylix->GetMaxSips(), 14);

	Kylix->SetSips(2);
	TestEqual(TEXT("Sips set to 2"), Kylix->GetSips(), 2);
	Kylix->SetSips(99);
	TestEqual(TEXT("Sips clamp at the max"), Kylix->GetSips(), 14);
	Kylix->SetSips(-3);
	TestEqual(TEXT("Sips clamp at zero"), Kylix->GetSips(), 0);

	Kylix->RefillSips();
	TestEqual(TEXT("Refill restores every sip"), Kylix->GetSips(), 14);
	Kylix->SetMaxSips(6);
	TestEqual(TEXT("Max sips can be raised by an upgrade"), Kylix->GetMaxSips(), 6);
	TestEqual(TEXT("Raising the max does not invent sips"), Kylix->GetSips(), 6);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshKylixSipTimingTest,
	"System.Ashes.Kylix.SipHealsAtPointEightFinishesAtOnePointThree",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshKylixSipTimingTest::RunTest(const FString& Parameters)
{
	UAshStatsComponent* Stats = NewObject<UAshStatsComponent>();
	UAshCombatComponent* Combat = NewObject<UAshCombatComponent>();
	Combat->SetStatsComponent(Stats);
	UAshKylixComponent* Kylix = MakeKylix(Stats, Combat);
	Stats->TakeDamage(300.f);
	TestEqual(TEXT("Health at 100 before the sip"), Stats->GetHealth(), 100.f, 1e-4f);

	UDrinkRecorder* Recorder = NewObject<UDrinkRecorder>();
	Kylix->OnDrinkStarted.AddDynamic(Recorder, &UDrinkRecorder::HandleDrinkStarted);
	Kylix->OnDrinkHealed.AddDynamic(Recorder, &UDrinkRecorder::HandleDrinkHealed);
	Kylix->OnDrinkEnded.AddDynamic(Recorder, &UDrinkRecorder::HandleDrinkEnded);

	TestTrue(TEXT("Sip starts from Idle"), Kylix->TryDrink());
	TestEqual(TEXT("Sip is spent at the start"), Kylix->GetSips(), 3);
	TestTrue(TEXT("Drinking reported"), Kylix->IsDrinking());
	TestEqual(TEXT("Combat enters Drink"), Combat->GetState(), EAshCombatState::Drink);
	TestEqual(TEXT("Started event fired once"), Recorder->StartedEventCount, 1);

	Kylix->Advance(0.79f);
	TestEqual(TEXT("No heal before 0.8 seconds"), Stats->GetHealth(), 100.f, 1e-4f);
	TestTrue(TEXT("Still drinking at 0.79"), Kylix->IsDrinking());

	Kylix->Advance(0.01f);
	// 45% of 400 + 60 = 240.
	TestEqual(TEXT("Heal lands at exactly 0.8 seconds"), Stats->GetHealth(), 340.f, 1e-4f);
	TestEqual(TEXT("Heal amount reported"), Recorder->LastHealAmount, 240.f, 1e-4f);
	TestEqual(TEXT("Healed event fired once"), Recorder->HealedEventCount, 1);
	TestTrue(TEXT("Still drinking after the heal"), Kylix->IsDrinking());
	TestEqual(TEXT("Not ended yet"), Recorder->EndedEventCount, 0);

	Kylix->Advance(0.49f);
	TestTrue(TEXT("Still drinking at 1.29 seconds"), Kylix->IsDrinking());
	Kylix->Advance(0.01f);
	TestFalse(TEXT("Drink finishes at exactly 1.3 seconds"), Kylix->IsDrinking());
	TestEqual(TEXT("Combat returns to Idle"), Combat->GetState(), EAshCombatState::Idle);
	TestEqual(TEXT("Ended event fired once"), Recorder->EndedEventCount, 1);
	TestTrue(TEXT("Ended as healed"), Recorder->LastEndedHealed);

	// The heal clamps at maximum health.
	UAshStatsComponent* FullStats = NewObject<UAshStatsComponent>();
	UAshCombatComponent* FullCombat = NewObject<UAshCombatComponent>();
	FullCombat->SetStatsComponent(FullStats);
	UAshKylixComponent* FullKylix = MakeKylix(FullStats, FullCombat);
	FullStats->TakeDamage(10.f);
	TestTrue(TEXT("Sip starts at 390 health"), FullKylix->TryDrink());
	FullKylix->Advance(0.8f);
	TestEqual(TEXT("Heal clamps at maximum health"), FullStats->GetHealth(), 400.f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshKylixHitBeforeHealTest,
	"System.Ashes.Kylix.HitBeforePointEightCancelsHealUsesSip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshKylixHitBeforeHealTest::RunTest(const FString& Parameters)
{
	UAshStatsComponent* Stats = NewObject<UAshStatsComponent>();
	UAshCombatComponent* Combat = NewObject<UAshCombatComponent>();
	Combat->SetStatsComponent(Stats);
	UAshKylixComponent* Kylix = MakeKylix(Stats, Combat);
	Stats->TakeDamage(100.f); // 300 health, room for the hit to land.

	UDrinkRecorder* Recorder = NewObject<UDrinkRecorder>();
	Kylix->OnDrinkHealed.AddDynamic(Recorder, &UDrinkRecorder::HandleDrinkHealed);
	Kylix->OnDrinkEnded.AddDynamic(Recorder, &UDrinkRecorder::HandleDrinkEnded);

	TestTrue(TEXT("Sip starts"), Kylix->TryDrink());
	Kylix->Advance(0.79f);
	// A landed hit (100 attack, mult 1, no defence: 100 damage).
	Stats->ApplyHit(MakeHit(100.f));
	TestEqual(TEXT("Hit deals its damage"), Stats->GetHealth(), 200.f, 1e-4f);
	TestEqual(TEXT("Heal is cancelled, not applied"), Recorder->HealedEventCount, 0);
	TestFalse(TEXT("Drink ends on the hit"), Kylix->IsDrinking());
	TestEqual(TEXT("Combat returns to Idle"), Combat->GetState(), EAshCombatState::Idle);
	TestEqual(TEXT("Sip is still used"), Kylix->GetSips(), 3);
	TestEqual(TEXT("Ended event fired once"), Recorder->EndedEventCount, 1);
	TestFalse(TEXT("Ended as unhealed"), Recorder->LastEndedHealed);

	// No late heal once the drink has been cancelled.
	Kylix->Advance(1.0f);
	TestEqual(TEXT("No late heal after a cancel"), Stats->GetHealth(), 200.f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshKylixHitAfterHealTest,
	"System.Ashes.Kylix.HitAfterHealKeepsHeal",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshKylixHitAfterHealTest::RunTest(const FString& Parameters)
{
	UAshStatsComponent* Stats = NewObject<UAshStatsComponent>();
	UAshCombatComponent* Combat = NewObject<UAshCombatComponent>();
	Combat->SetStatsComponent(Stats);
	UAshKylixComponent* Kylix = MakeKylix(Stats, Combat);
	Stats->TakeDamage(300.f); // 100 health.

	UDrinkRecorder* Recorder = NewObject<UDrinkRecorder>();
	Kylix->OnDrinkHealed.AddDynamic(Recorder, &UDrinkRecorder::HandleDrinkHealed);
	Kylix->OnDrinkEnded.AddDynamic(Recorder, &UDrinkRecorder::HandleDrinkEnded);

	TestTrue(TEXT("Sip starts"), Kylix->TryDrink());
	Kylix->Advance(0.8f);
	TestEqual(TEXT("Heal landed at 0.8"), Stats->GetHealth(), 340.f, 1e-4f);
	Stats->ApplyHit(MakeHit(50.f)); // 50 damage, after the heal.
	TestEqual(TEXT("Hit after the heal still hurts"), Stats->GetHealth(), 290.f, 1e-4f);
	TestFalse(TEXT("Drink ends on the hit"), Kylix->IsDrinking());
	TestEqual(TEXT("Sip is still used"), Kylix->GetSips(), 3);
	TestEqual(TEXT("Ended event fired once"), Recorder->EndedEventCount, 1);
	TestTrue(TEXT("Ended as healed (heal had landed)"), Recorder->LastEndedHealed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshKylixRefusalsTest,
	"System.Ashes.Kylix.RefusalsSpendNothing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshKylixRefusalsTest::RunTest(const FString& Parameters)
{
	UAshStatsComponent* Stats = NewObject<UAshStatsComponent>();
	UAshCombatComponent* Combat = NewObject<UAshCombatComponent>();
	Combat->SetStatsComponent(Stats);
	UAshKylixComponent* Kylix = MakeKylix(Stats, Combat);

	Kylix->SetSips(0);
	TestFalse(TEXT("No sips, no drink"), Kylix->TryDrink());
	TestFalse(TEXT("Not drinking after refusal"), Kylix->IsDrinking());

	Kylix->SetSips(4);
	UAshKylixComponent* Unlinked = NewObject<UAshKylixComponent>();
	TestFalse(TEXT("Drink refused without a stats link"), Unlinked->TryDrink());
	TestEqual(TEXT("Refused drink spends nothing"), Unlinked->GetSips(), 4);
	TestTrue(TEXT("Sip starts once sips return"), Kylix->TryDrink());
	TestFalse(TEXT("Second drink refused while drinking"), Kylix->TryDrink());
	TestEqual(TEXT("Refused second drink spends nothing"), Kylix->GetSips(), 3);
	Kylix->Advance(0.f);
	TestTrue(TEXT("Non-positive Advance is a no-op"), Kylix->IsDrinking());
	Kylix->Advance(-1.f);
	TestTrue(TEXT("Negative Advance is a no-op"), Kylix->IsDrinking());

	UAshStatsComponent* BusyStats = NewObject<UAshStatsComponent>();
	UAshCombatComponent* BusyCombat = NewObject<UAshCombatComponent>();
	BusyCombat->SetStatsComponent(BusyStats);
	UAshKylixComponent* BusyKylix = MakeKylix(BusyStats, BusyCombat);
	TestTrue(TEXT("Combat enters Dodge"), BusyCombat->TryTransitionTo(EAshCombatState::Dodge));
	TestFalse(TEXT("Drink refused from Dodge"), BusyKylix->TryDrink());
	TestEqual(TEXT("Refusal from Dodge spends nothing"), BusyKylix->GetSips(), 4);
	TestFalse(TEXT("Not drinking after Dodge refusal"), BusyKylix->IsDrinking());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshKylixPlayerWiringTest,
	"System.Ashes.Kylix.PlayerWiringAndDrinkSpeed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshKylixPlayerWiringTest::RunTest(const FString& Parameters)
{
	AAshPlayerCharacter* Player = NewObject<AAshPlayerCharacter>();
	UAshKylixComponent* Kylix = Player->GetAshKylixComponent();
	TestNotNull(TEXT("Player carries a Kylix component"), Kylix);
	if (Kylix == nullptr)
	{
		return false;
	}
	TestEqual(TEXT("Kylix linked to the player's stats"), Kylix->GetStatsComponent(),
		Player->GetAshStatsComponent());
	TestEqual(TEXT("Kylix linked to the player's combat"), Kylix->GetCombatComponent(),
		Player->GetAshCombatComponent());
	TestEqual(TEXT("Player Kylix starts with 4 sips"), Kylix->GetSips(), 4);

	TestEqual(TEXT("Drinking speed is the slow walk"),
		AAshPlayerCharacter::GetMoveSpeed(false, false, true, 320.f, 600.f, 160.f, 160.f), 160.f, 1e-4f);
	TestEqual(TEXT("Drinking wins over sprinting"),
		AAshPlayerCharacter::GetMoveSpeed(true, false, true, 320.f, 600.f, 160.f, 160.f), 160.f, 1e-4f);
	TestEqual(TEXT("Not drinking walks normally"),
		AAshPlayerCharacter::GetMoveSpeed(false, false, false, 320.f, 600.f, 160.f, 160.f), 320.f, 1e-4f);

	Player->GetAshStatsComponent()->InitializeWithMaxima(400, 100, 60);
	Player->GetAshStatsComponent()->TakeDamage(100.f);
	TestTrue(TEXT("Player drinks"), Player->TryDrink());
	TestTrue(TEXT("Player reports drinking"), Player->IsDrinking());
	TestEqual(TEXT("Movement slows while drinking"),
		Player->GetCharacterMovement()->MaxWalkSpeed, 160.f, 1e-4f);
	Kylix->Advance(0.8f);
	// 300 health + 240 heal clamps at the 400 maximum.
	TestEqual(TEXT("Player heals at 0.8"), Player->GetAshStatsComponent()->GetHealth(), 400.f, 1e-4f);
	Kylix->Advance(0.5f);
	TestFalse(TEXT("Player stops drinking at 1.3"), Player->IsDrinking());
	// The BeginPlay OnDrinkEnded handler re-applies settings in
	// a world; with no world the test applies them directly.
	Player->ApplyMovementSettings();
	TestEqual(TEXT("Walk speed restored after the sip"),
		Player->GetCharacterMovement()->MaxWalkSpeed, 320.f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshKylixHearthRestTest,
	"System.Ashes.Kylix.HearthRestRefillsSips",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshKylixHearthRestTest::RunTest(const FString& Parameters)
{
	AAshHearth* Hearth = NewObject<AAshHearth>();
	UAshStatsComponent* Stats = NewObject<UAshStatsComponent>();
	UAshCombatComponent* Combat = NewObject<UAshCombatComponent>();
	Combat->SetStatsComponent(Stats);
	UAshKylixComponent* Kylix = MakeKylix(Stats, Combat);
	Kylix->SetSips(1);

	TestTrue(TEXT("Rest with the Kylix succeeds"), Hearth->Rest(Stats, Kylix));
	TestEqual(TEXT("Rest refills sips to the max"), Kylix->GetSips(), 14);

	// The single-argument Rest knows no Kylix, so it leaves
	// sips alone (the player path passes the component).
	Kylix->SetSips(2);
	TestTrue(TEXT("Single-argument rest still works"), Hearth->Rest(Stats));
	TestEqual(TEXT("Single-argument rest leaves sips alone"), Kylix->GetSips(), 2);
	return true;
}
