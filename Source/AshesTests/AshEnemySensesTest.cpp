#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshEnemyCharacter.h"
#include "AshEnemySensesComponent.h"
#include "AshTestHelpers.h"

namespace
{
UAshEnemySensesComponent* MakeSenses()
{
	UAshEnemySensesComponent* Senses = NewObject<UAshEnemySensesComponent>();
	// Enemy at the origin, facing +X, home at the origin.
	Senses->SetEnemyState(FVector::ZeroVector, FVector(1.f, 0.f, 0.f));
	Senses->SetHomeLocation(FVector::ZeroVector);
	return Senses;
}

FAshSenseTarget TargetAt(const FVector& Location, bool bCrouched = false,
	bool bSprinting = false, bool bInTallWheat = false, bool bHasLineOfSight = true)
{
	FAshSenseTarget Target;
	Target.Location = Location;
	Target.bCrouched = bCrouched;
	Target.bSprinting = bSprinting;
	Target.bInTallWheat = bInTallWheat;
	Target.bHasLineOfSight = bHasLineOfSight;
	return Target;
}

// Point at AngleDegrees from +X, DistanceCm away.
FVector LocationAt(float AngleDegrees, float DistanceCm)
{
	const float Rad = FMath::DegreesToRadians(AngleDegrees);
	return FVector(FMath::Cos(Rad) * DistanceCm, FMath::Sin(Rad) * DistanceCm, 0.f);
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshEnemySightTest,
	"System.Ashes.Enemy.Sight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshEnemySightTest::RunTest(const FString& Parameters)
{
	UAshEnemySensesComponent* Senses = MakeSenses();

	// Document 02: sight reaches 18 m, inclusive at 1800 cm.
	TestTrue(TEXT("Target ahead at 1800 cm is visible"),
		Senses->IsVisible(TargetAt(FVector(1800.f, 0.f, 0.f))));
	TestFalse(TEXT("Target ahead at 1801 cm is not visible"),
		Senses->IsVisible(TargetAt(FVector(1801.f, 0.f, 0.f))));

	// Document 02: a 100-degree cone, i.e. 50 degrees either side
	// of the facing, inclusive at 50.
	TestTrue(TEXT("49 degrees off facing is visible"),
		Senses->IsVisible(TargetAt(LocationAt(49.f, 1000.f))));
	TestTrue(TEXT("50 degrees off facing is visible"),
		Senses->IsVisible(TargetAt(LocationAt(50.f, 1000.f))));
	TestFalse(TEXT("51 degrees off facing is not visible"),
		Senses->IsVisible(TargetAt(LocationAt(51.f, 1000.f))));
	TestFalse(TEXT("Sideways (90 degrees) is not visible"),
		Senses->IsVisible(TargetAt(LocationAt(90.f, 1000.f))));
	TestFalse(TEXT("Behind is not visible"),
		Senses->IsVisible(TargetAt(LocationAt(180.f, 1000.f))));

	// No line of sight is not seen, however close and centred.
	TestFalse(TEXT("No line of sight is not visible"),
		Senses->IsVisible(TargetAt(FVector(1000.f, 0.f, 0.f), false, false, false, false)));

	// A target at the enemy's own position is seen.
	TestTrue(TEXT("Target at the enemy is visible"),
		Senses->IsVisible(TargetAt(FVector::ZeroVector)));

	// Document 09: crouching in tall wheat cuts sight to 40% of
	// 18 m (720 cm); crouching or wheat alone cuts nothing.
	TestTrue(TEXT("Crouched in wheat at 720 cm is visible"),
		Senses->IsVisible(TargetAt(FVector(720.f, 0.f, 0.f), true, false, true)));
	TestFalse(TEXT("Crouched in wheat at 721 cm is not visible"),
		Senses->IsVisible(TargetAt(FVector(721.f, 0.f, 0.f), true, false, true)));
	TestTrue(TEXT("Crouching alone at 1800 cm is visible"),
		Senses->IsVisible(TargetAt(FVector(1800.f, 0.f, 0.f), true, false, false)));
	TestTrue(TEXT("Wheat alone at 1800 cm is visible"),
		Senses->IsVisible(TargetAt(FVector(1800.f, 0.f, 0.f), false, false, true)));

	// A custom half-angle flows through.
	UAshEnemySensesComponent* Narrow = MakeSenses();
	Narrow->SightHalfAngleDegrees = 30.f;
	TestTrue(TEXT("Custom half-angle 30 degrees is visible"),
		Narrow->IsVisible(TargetAt(LocationAt(30.f, 1000.f))));
	TestFalse(TEXT("31 degrees is outside a custom 30-degree half-angle"),
		Narrow->IsVisible(TargetAt(LocationAt(31.f, 1000.f))));

	// A near-zero facing keeps the previous facing.
	Senses->SetEnemyState(FVector::ZeroVector, FVector::ZeroVector);
	TestTrue(TEXT("Near-zero facing keeps the old facing"),
		Senses->IsVisible(TargetAt(FVector(1000.f, 0.f, 0.f))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshEnemyHearingTest,
	"System.Ashes.Enemy.Hearing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshEnemyHearingTest::RunTest(const FString& Parameters)
{
	UAshEnemySensesComponent* Senses = MakeSenses();

	// Document 02: walking is heard at 5 m, inclusive at 500 cm.
	TestTrue(TEXT("Walking at 500 cm is heard"),
		Senses->IsAudible(TargetAt(FVector(500.f, 0.f, 0.f))));
	TestFalse(TEXT("Walking at 501 cm is not heard"),
		Senses->IsAudible(TargetAt(FVector(501.f, 0.f, 0.f))));

	// Sprinting is heard at 12 m.
	TestTrue(TEXT("Sprinting at 1200 cm is heard"),
		Senses->IsAudible(TargetAt(FVector(1200.f, 0.f, 0.f), false, true)));
	TestFalse(TEXT("Sprinting at 1201 cm is not heard"),
		Senses->IsAudible(TargetAt(FVector(1201.f, 0.f, 0.f), false, true)));

	// Crouching is heard at 1.5 m, and crouching wins over
	// sprinting (UAshMath::NoiseDistanceM).
	TestTrue(TEXT("Crouching at 150 cm is heard"),
		Senses->IsAudible(TargetAt(FVector(150.f, 0.f, 0.f), true)));
	TestFalse(TEXT("Crouching at 151 cm is not heard"),
		Senses->IsAudible(TargetAt(FVector(151.f, 0.f, 0.f), true)));
	TestFalse(TEXT("Crouching plus sprinting at 151 cm is not heard"),
		Senses->IsAudible(TargetAt(FVector(151.f, 0.f, 0.f), true, true)));
	TestTrue(TEXT("Crouching plus sprinting at 150 cm is heard"),
		Senses->IsAudible(TargetAt(FVector(150.f, 0.f, 0.f), true, true)));

	// Hearing has no cone: a sound behind the enemy is heard,
	// and line of sight is irrelevant.
	TestTrue(TEXT("Walking behind at 500 cm is heard"),
		Senses->IsAudible(TargetAt(FVector(-500.f, 0.f, 0.f))));
	TestTrue(TEXT("No line of sight still hears"),
		Senses->IsAudible(TargetAt(FVector(500.f, 0.f, 0.f), false, false, false, false)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshEnemyAlertTest,
	"System.Ashes.Enemy.Alert",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshEnemyAlertTest::RunTest(const FString& Parameters)
{
	UAshEnemySensesComponent* Senses = MakeSenses();
	UEnemyAlertRecorder* Recorder = NewObject<UEnemyAlertRecorder>();
	Senses->OnAlertChanged.AddDynamic(Recorder, &UEnemyAlertRecorder::HandleAlertChanged);

	TestFalse(TEXT("Enemy starts unaware"), Senses->IsAlerted());
	TestFalse(TEXT("No last known location at start"), Senses->HasLastKnownLocation());

	// An unseen, unheard target does not alert and fires nothing.
	TestFalse(TEXT("Unseen target is not sensed"),
		Senses->Sense(TargetAt(FVector(1000.f, 0.f, 0.f), false, false, false, false)));
	TestFalse(TEXT("Still unaware after a missed sense"), Senses->IsAlerted());
	TestEqual(TEXT("No alert event on a miss"), Recorder->EventCount, 0);

	// Seeing a target alerts, remembers where it was, and fires
	// once. A second sighting updates the memory without firing
	// again.
	TestTrue(TEXT("Visible target is sensed"),
		Senses->Sense(TargetAt(FVector(1000.f, 0.f, 0.f))));
	TestTrue(TEXT("Alerted after being seen"), Senses->IsAlerted());
	TestTrue(TEXT("Last known location remembered"),
		Senses->GetLastKnownLocation().Equals(FVector(1000.f, 0.f, 0.f), 1e-4f));
	TestEqual(TEXT("One alert event"), Recorder->EventCount, 1);
	TestTrue(TEXT("Alert event carries alerted=true"), Recorder->LastAlerted);

	TestTrue(TEXT("Second sighting is sensed"),
		Senses->Sense(TargetAt(FVector(1200.f, 0.f, 0.f))));
	TestTrue(TEXT("Last known location updated"),
		Senses->GetLastKnownLocation().Equals(FVector(1200.f, 0.f, 0.f), 1e-4f));
	TestEqual(TEXT("No second alert event while already alerted"), Recorder->EventCount, 1);

	// Hearing alone alerts too.
	UAshEnemySensesComponent* Hearing = MakeSenses();
	TestTrue(TEXT("Audible target is sensed"),
		Hearing->Sense(TargetAt(FVector(1200.f, 0.f, 0.f), false, true)));
	TestTrue(TEXT("Alerted by sound alone"), Hearing->IsAlerted());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshEnemyGiveUpByTimeTest,
	"System.Ashes.Enemy.GiveUpByTime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshEnemyGiveUpByTimeTest::RunTest(const FString& Parameters)
{
	UAshEnemySensesComponent* Senses = MakeSenses();
	UEnemyAlertRecorder* Recorder = NewObject<UEnemyAlertRecorder>();
	Senses->OnAlertChanged.AddDynamic(Recorder, &UEnemyAlertRecorder::HandleAlertChanged);

	// Advance while unaware changes nothing.
	Senses->Advance(10.f);
	TestFalse(TEXT("Advance while unaware keeps the enemy unaware"), Senses->IsAlerted());
	TestEqual(TEXT("No event from Advance while unaware"), Recorder->EventCount, 0);

	TestTrue(TEXT("Alerted"), Senses->Sense(TargetAt(FVector(1000.f, 0.f, 0.f))));
	// Document 02: give up after 8 seconds without contact:
	// still alerted at 7.99, given up at 8.00.
	Senses->Advance(7.99f);
	TestTrue(TEXT("Still alerted at 7.99 s without contact"), Senses->IsAlerted());
	Senses->Advance(0.01f);
	TestFalse(TEXT("Gives up at 8.00 s without contact"), Senses->IsAlerted());
	TestFalse(TEXT("Giving up clears the last known location"),
		Senses->HasLastKnownLocation());
	TestEqual(TEXT("Give-up event fired"), Recorder->EventCount, 2);
	TestFalse(TEXT("Give-up event carries alerted=false"), Recorder->LastAlerted);

	// Contact resets the clock: 7 s, a fresh sighting, then a
	// full 8 s are needed again.
	TestTrue(TEXT("Re-alerted"), Senses->Sense(TargetAt(FVector(1000.f, 0.f, 0.f))));
	Senses->Advance(7.f);
	TestTrue(TEXT("Fresh sighting after 7 s"), Senses->Sense(TargetAt(FVector(1100.f, 0.f, 0.f))));
	Senses->Advance(7.99f);
	TestTrue(TEXT("Still alerted 7.99 s after the fresh sighting"), Senses->IsAlerted());
	Senses->Advance(0.01f);
	TestFalse(TEXT("Gives up 8.00 s after the fresh sighting"), Senses->IsAlerted());

	// A missed sense does not reset the clock.
	TestTrue(TEXT("Re-alerted for the missed-sense check"),
		Senses->Sense(TargetAt(FVector(1000.f, 0.f, 0.f))));
	Senses->Advance(7.9f);
	TestFalse(TEXT("Missed sense while alerted"),
		Senses->Sense(TargetAt(FVector(1000.f, 0.f, 0.f), false, false, false, false)));
	Senses->Advance(0.1f);
	TestFalse(TEXT("Missed sense did not reset the give-up clock"), Senses->IsAlerted());

	// Non-positive time is a no-op.
	TestTrue(TEXT("Re-alerted for the negative-time check"),
		Senses->Sense(TargetAt(FVector(1000.f, 0.f, 0.f))));
	Senses->Advance(-5.f);
	TestTrue(TEXT("Negative time does not give up"), Senses->IsAlerted());

	// A custom give-up time flows through.
	UAshEnemySensesComponent* Quick = MakeSenses();
	Quick->GiveUpTimeSeconds = 2.f;
	TestTrue(TEXT("Custom-time enemy alerted"), Quick->Sense(TargetAt(FVector(1000.f, 0.f, 0.f))));
	Quick->Advance(1.99f);
	TestTrue(TEXT("Custom time: still alerted at 1.99 s"), Quick->IsAlerted());
	Quick->Advance(0.01f);
	TestFalse(TEXT("Custom time: gives up at 2.00 s"), Quick->IsAlerted());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshEnemyGiveUpByHomeTest,
	"System.Ashes.Enemy.GiveUpByHome",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshEnemyGiveUpByHomeTest::RunTest(const FString& Parameters)
{
	UAshEnemySensesComponent* Senses = MakeSenses();
	TestTrue(TEXT("Alerted at home"), Senses->Sense(TargetAt(FVector(1000.f, 0.f, 0.f))));

	// Document 02: give up 40 m from home. At exactly 4000 cm
	// the enemy still holds; at 4001 cm the next Advance gives
	// up, with no time limit involved.
	Senses->SetEnemyState(FVector(4000.f, 0.f, 0.f), FVector(1.f, 0.f, 0.f));
	Senses->Advance(0.1f);
	TestTrue(TEXT("Still alerted at exactly 4000 cm from home"), Senses->IsAlerted());
	Senses->SetEnemyState(FVector(4001.f, 0.f, 0.f), FVector(1.f, 0.f, 0.f));
	Senses->Advance(0.1f);
	TestFalse(TEXT("Gives up at 4001 cm from home"), Senses->IsAlerted());

	// The home check does not run while unaware: an enemy far
	// from home stays unaware, and a fresh sighting there
	// alerts until the next Advance.
	Senses->SetEnemyState(FVector(5000.f, 0.f, 0.f), FVector(1.f, 0.f, 0.f));
	Senses->Advance(1.f);
	TestFalse(TEXT("Far from home and unaware stays unaware"), Senses->IsAlerted());
	TestTrue(TEXT("Sighted far from home alerts"),
		Senses->Sense(TargetAt(FVector(6000.f, 0.f, 0.f))));
	TestTrue(TEXT("Alerted until the next Advance"), Senses->IsAlerted());
	Senses->Advance(0.1f);
	TestFalse(TEXT("Next Advance gives up beyond the home radius"),
		Senses->IsAlerted());

	// SetHomeLocation moves the centre the radius measures
	// from.
	UAshEnemySensesComponent* Moved = MakeSenses();
	Moved->SetHomeLocation(FVector(10000.f, 0.f, 0.f));
	TestTrue(TEXT("Home location stored"),
		Moved->GetHomeLocation().Equals(FVector(10000.f, 0.f, 0.f), 1e-4f));
	TestTrue(TEXT("Alerted at the new home"),
		Moved->Sense(TargetAt(FVector(1000.f, 0.f, 0.f))));
	Moved->SetEnemyState(FVector(10000.f, 0.f, 0.f), FVector(1.f, 0.f, 0.f));
	Moved->Advance(0.1f);
	TestTrue(TEXT("At the new home the enemy holds"), Moved->IsAlerted());

	// A custom home radius flows through.
	UAshEnemySensesComponent* Narrow = MakeSenses();
	Narrow->HomeRadiusCm = 1000.f;
	TestTrue(TEXT("Custom-radius enemy alerted"),
		Narrow->Sense(TargetAt(FVector(1000.f, 0.f, 0.f))));
	Narrow->SetEnemyState(FVector(1001.f, 0.f, 0.f), FVector(1.f, 0.f, 0.f));
	Narrow->Advance(0.1f);
	TestFalse(TEXT("Custom radius: gives up past 1000 cm"), Narrow->IsAlerted());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshEnemyCharacterWiringTest,
	"System.Ashes.Enemy.CharacterWiring",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshEnemyCharacterWiringTest::RunTest(const FString& Parameters)
{
	AAshEnemyCharacter* Enemy = NewObject<AAshEnemyCharacter>();
	TestNotNull(TEXT("Enemy has a senses component"), Enemy->GetAshEnemySensesComponent());
	TestNotNull(TEXT("Enemy inherits stats from the base"),
		Enemy->GetAshStatsComponent());
	TestNotNull(TEXT("Enemy inherits combat from the base"),
		Enemy->GetAshCombatComponent());
	TestFalse(TEXT("Enemy starts unaware"),
		Enemy->GetAshEnemySensesComponent()->IsAlerted());
	return true;
}
