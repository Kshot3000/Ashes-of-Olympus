#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshCombatComponent.h"
#include "AshObolComponent.h"
#include "AshPlayerCharacter.h"
#include "AshStatsComponent.h"
#include "AshTestHelpers.h"

// M1-21: death drops all carried obols at the death spot,
// picking them up returns them, and dying again before the
// pickup loses the old drop (document 02: "If you die again
// before you collect them, they're gone"). All logic is
// graphics-off: the drop is data on the component, not a
// world actor, so tests drive it directly.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshDeathDropsObolsTest,
	"System.Ashes.Obols.DeathDropsAllCarried",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshDeathDropsObolsTest::RunTest(const FString& Parameters)
{
	UAshObolComponent* Obols = NewObject<UAshObolComponent>();
	TestEqual(TEXT("Wallet starts empty"), Obols->GetObols(), 0);
	TestFalse(TEXT("No drop at start"), Obols->HasDroppedObols());
	TestEqual(TEXT("No dropped obols at start"), Obols->GetDroppedObols(), 0);

	TestFalse(TEXT("Adding zero obols is refused"), Obols->AddObols(0));
	TestFalse(TEXT("Adding negative obols is refused"), Obols->AddObols(-10));
	TestEqual(TEXT("Refused adds changed nothing"), Obols->GetObols(), 0);
	TestTrue(TEXT("Adding obols succeeds"), Obols->AddObols(250));
	TestTrue(TEXT("Adding more obols succeeds"), Obols->AddObols(30));
	TestEqual(TEXT("Wallet accumulates"), Obols->GetObols(), 280);

	UObolRecorder* Recorder = NewObject<UObolRecorder>();
	Obols->OnObolsDropped.AddDynamic(Recorder, &UObolRecorder::HandleDropped);
	Obols->OnObolsPickedUp.AddDynamic(Recorder, &UObolRecorder::HandlePickedUp);

	const FVector DeathSpot(1200.f, 450.f, 0.f);
	TestEqual(TEXT("Death drops every carried obol"), Obols->DropAllAt(DeathSpot), 280);
	TestEqual(TEXT("Wallet emptied by the drop"), Obols->GetObols(), 0);
	TestTrue(TEXT("A drop waits after death"), Obols->HasDroppedObols());
	TestEqual(TEXT("Dropped amount is everything carried"), Obols->GetDroppedObols(), 280);
	TestEqual(TEXT("Drop waits at the death spot"),
		Obols->GetDropLocation(), DeathSpot, 1e-4f);
	TestEqual(TEXT("Dropped event fired once"), Recorder->DroppedEventCount, 1);
	TestEqual(TEXT("Dropped event amount"), Recorder->LastDroppedAmount, 280);
	TestEqual(TEXT("Dropped event location"), Recorder->LastDropLocation, DeathSpot, 1e-4f);
	TestEqual(TEXT("No pickup event yet"), Recorder->PickedUpEventCount, 0);

	// Dying with nothing carried creates no drop and fires
	// nothing, and the existing drop is not disturbed here
	// because this is a fresh component with an empty wallet.
	UAshObolComponent* Empty = NewObject<UAshObolComponent>();
	TestEqual(TEXT("Death with no obols drops nothing"), Empty->DropAllAt(DeathSpot), 0);
	TestFalse(TEXT("No drop when nothing was carried"), Empty->HasDroppedObols());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshPickupDroppedObolsTest,
	"System.Ashes.Obols.PickupReturnsDropped",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshPickupDroppedObolsTest::RunTest(const FString& Parameters)
{
	UAshObolComponent* Obols = NewObject<UAshObolComponent>();
	TestEqual(TEXT("Pickup with no drop returns nothing"), Obols->PickupDropped(), 0);

	TestTrue(TEXT("Carry 180"), Obols->AddObols(180));
	TestEqual(TEXT("Drop 180 on death"), Obols->DropAllAt(FVector(300.f, 0.f, 0.f)), 180);
	TestTrue(TEXT("Carry more while the drop waits"), Obols->AddObols(20));

	UObolRecorder* Recorder = NewObject<UObolRecorder>();
	Obols->OnObolsPickedUp.AddDynamic(Recorder, &UObolRecorder::HandlePickedUp);

	TestEqual(TEXT("Pickup returns the whole drop"), Obols->PickupDropped(), 180);
	TestEqual(TEXT("Wallet has old plus new obols"), Obols->GetObols(), 200);
	TestFalse(TEXT("Drop is gone after pickup"), Obols->HasDroppedObols());
	TestEqual(TEXT("Dropped amount cleared"), Obols->GetDroppedObols(), 0);
	TestEqual(TEXT("Picked-up event fired once"), Recorder->PickedUpEventCount, 1);
	TestEqual(TEXT("Picked-up event amount"), Recorder->LastPickedUpAmount, 180);

	TestEqual(TEXT("A second pickup finds nothing"), Obols->PickupDropped(), 0);
	TestEqual(TEXT("Second pickup changes nothing"), Obols->GetObols(), 200);
	TestEqual(TEXT("No second pickup event"), Recorder->PickedUpEventCount, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshSecondDeathLosesObolsTest,
	"System.Ashes.Obols.SecondDeathLosesOldDrop",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshSecondDeathLosesObolsTest::RunTest(const FString& Parameters)
{
	UAshObolComponent* Obols = NewObject<UAshObolComponent>();
	TestTrue(TEXT("Carry 250"), Obols->AddObols(250));
	TestEqual(TEXT("First death drops 250"), Obols->DropAllAt(FVector(100.f, 100.f, 0.f)), 250);

	// Earn a few more after waking at the hearth, then die
	// again before picking the first drop up: the old 250
	// are gone, only the newly carried 40 drop.
	TestTrue(TEXT("Carry 40 after respawn"), Obols->AddObols(40));
	TestEqual(TEXT("Second death drops only what is carried now"),
		Obols->DropAllAt(FVector(900.f, 100.f, 0.f)), 40);
	TestEqual(TEXT("Wallet emptied again"), Obols->GetObols(), 0);
	TestEqual(TEXT("Old drop replaced, not added"), Obols->GetDroppedObols(), 40);
	TestEqual(TEXT("New drop waits at the second death spot"),
		Obols->GetDropLocation(), FVector(900.f, 100.f, 0.f), 1e-4f);
	TestEqual(TEXT("Pickup after second death gets only the new drop"),
		Obols->PickupDropped(), 40);
	TestEqual(TEXT("Lost obols never come back"), Obols->GetObols(), 40);

	// Dying again with nothing carried loses the waiting drop
	// entirely: nothing is left to pick up.
	TestTrue(TEXT("Carry 90 more (130 with the picked-up 40)"), Obols->AddObols(90));
	TestEqual(TEXT("Third death drops all 130 carried"), Obols->DropAllAt(FVector(0.f, 500.f, 0.f)), 130);
	TestEqual(TEXT("Fourth death with empty wallet drops nothing"),
		Obols->DropAllAt(FVector(0.f, 900.f, 0.f)), 0);
	TestFalse(TEXT("Waiting drop lost on the empty-wallet death"),
		Obols->HasDroppedObols());
	TestEqual(TEXT("Nothing left to pick up"), Obols->PickupDropped(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshStatsDeathTest,
	"System.Ashes.Obols.StatsDeathFiresOnceAndKillsCombat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshStatsDeathTest::RunTest(const FString& Parameters)
{
	UAshStatsComponent* Stats = NewObject<UAshStatsComponent>();
	Stats->InitializeWithMaxima(100, 50, 30);
	UAshCombatComponent* Combat = NewObject<UAshCombatComponent>();
	Combat->SetStatsComponent(Stats);

	UDiedRecorder* Recorder = NewObject<UDiedRecorder>();
	Stats->OnDied.AddDynamic(Recorder, &UDiedRecorder::HandleDied);

	Stats->TakeDamage(40.f);
	TestEqual(TEXT("Non-lethal damage fires no death"), Recorder->EventCount, 0);
	TestFalse(TEXT("Still alive at 60 health"), Stats->IsDead());
	TestEqual(TEXT("Combat still Idle"), Combat->GetState(), EAshCombatState::Idle);

	Stats->TakeDamage(60.f);
	TestTrue(TEXT("Health at zero is dead"), Stats->IsDead());
	TestEqual(TEXT("Death fires once at zero health"), Recorder->EventCount, 1);
	TestEqual(TEXT("Combat moves to Dead"), Combat->GetState(), EAshCombatState::Dead);

	Stats->TakeDamage(25.f);
	TestEqual(TEXT("Further damage does not re-fire death"), Recorder->EventCount, 1);
	TestEqual(TEXT("Health stays at zero"), Stats->GetHealth(), 0.f, 1e-4f);

	// A hearth refill revives, and the next death fires again.
	Stats->RefillAll();
	TestFalse(TEXT("RefillAll revives"), Stats->IsDead());
	Stats->TakeDamage(100.f);
	TestEqual(TEXT("Death after revival fires again"), Recorder->EventCount, 2);
	TestEqual(TEXT("Combat is Dead again"), Combat->GetState(), EAshCombatState::Dead);

	// Negative damage never kills or fires.
	UAshStatsComponent* Safe = NewObject<UAshStatsComponent>();
	Safe->InitializeWithMaxima(10, 10, 10);
	UDiedRecorder* SafeRecorder = NewObject<UDiedRecorder>();
	Safe->OnDied.AddDynamic(SafeRecorder, &UDiedRecorder::HandleDied);
	Safe->TakeDamage(-5.f);
	TestFalse(TEXT("Negative damage does not kill"), Safe->IsDead());
	TestEqual(TEXT("Negative damage fires no death"), SafeRecorder->EventCount, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshPlayerDeathDropsObolsTest,
	"System.Ashes.Obols.PlayerDeathDropsWiredComponent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshPlayerDeathDropsObolsTest::RunTest(const FString& Parameters)
{
	AAshPlayerCharacter* Player = NewObject<AAshPlayerCharacter>();
	TestNotNull(TEXT("Player built"), Player);
	if (Player == nullptr)
	{
		return false;
	}
	UAshObolComponent* Obols = Player->GetAshObolComponent();
	TestNotNull(TEXT("Player carries an obol component"), Obols);
	if (Obols == nullptr)
	{
		return false;
	}
	TestTrue(TEXT("Player carries 120"), Obols->AddObols(120));
	TestEqual(TEXT("Death drops the player's obols"), Player->DropObolsOnDeath(), 120);
	TestEqual(TEXT("Player wallet emptied"), Obols->GetObols(), 0);
	TestTrue(TEXT("Player drop waits"), Obols->HasDroppedObols());
	TestEqual(TEXT("Player drop amount"), Obols->GetDroppedObols(), 120);
	TestEqual(TEXT("Player pickup returns them"), Obols->PickupDropped(), 120);
	TestEqual(TEXT("Player wallet refilled by pickup"), Obols->GetObols(), 120);
	return true;
}
