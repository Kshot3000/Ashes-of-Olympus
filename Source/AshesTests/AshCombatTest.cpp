#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshCombatComponent.h"
#include "AshStatsComponent.h"
#include "AshTestHelpers.h"

namespace
{
UAshCombatComponent* MakeCombat()
{
	return NewObject<UAshCombatComponent>();
}

// Enum order in EAshCombatState: Idle, Attack, Dodge, Guard,
// Parry, Stagger, Drink, Dead.
const TCHAR* StateNames[] =
{
	TEXT("Idle"), TEXT("Attack"), TEXT("Dodge"), TEXT("Guard"),
	TEXT("Parry"), TEXT("Stagger"), TEXT("Drink"), TEXT("Dead"),
};
constexpr int32 NumStates = 8;

// Expected[From][To]: every allowed change, and nothing else.
// Idle enters every other state. An action that finishes returns
// to Idle; an attack may cancel into a dodge or a next attack.
// Any state except Dead can be interrupted by Stagger or Dead.
// Every other cross-action change is refused until the task
// that owns it (attacks, dodge, guard, parry, drink) adds it.
bool ExpectedTransition[NumStates][NumStates] =
{
	// To: Idle Attack Dodge Guard Parry Stagger Drink Dead
	{ false, true,  true,  true,  true,  true,  true,  true  }, // Idle
	{ true,  true,  true,  false, false, true,  false, true  }, // Attack
	{ true,  false, false, false, false, true,  false, true  }, // Dodge
	{ true,  false, true,  false, false, true,  false, true  }, // Guard
	{ true,  false, false, false, false, true,  false, true  }, // Parry
	{ true,  false, false, false, false, false, false, true  }, // Stagger
	{ true,  false, false, false, false, true,  false, true  }, // Drink
	{ false, false, false, false, false, false, false, false }, // Dead
};

// Drive a fresh component (which starts in Idle) into Target.
// Every state except Idle is reachable from Idle, and Idle
// needs no drive.
// Drive a fresh component (which starts in Idle) into Target
// and report whether it landed there. Every state except Idle
// is reachable from Idle, and Idle needs no drive. Assertions
// stay in RunTest, so this takes no test object.
bool DriveTo(UAshCombatComponent* Combat, EAshCombatState Target)
{
	if (Target == EAshCombatState::Idle)
	{
		return Combat->GetState() == EAshCombatState::Idle;
	}
	return Combat->TryTransitionTo(Target) && Combat->GetState() == Target;
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshCombatTransitionsTest,
	"System.Ashes.Combat.StateTransitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshCombatTransitionsTest::RunTest(const FString& Parameters)
{
	// The pure predicate and TryTransitionTo must agree on all
	// 64 pairs. A fresh component per pair, because Dead is
	// terminal and a refused attempt must leave the state alone.
	for (int32 From = 0; From < NumStates; ++From)
	{
		for (int32 To = 0; To < NumStates; ++To)
		{
			const EAshCombatState FromState = static_cast<EAshCombatState>(From);
			const EAshCombatState ToState = static_cast<EAshCombatState>(To);
			const FString Pair = FString::Printf(TEXT("%s -> %s"), StateNames[From], StateNames[To]);

			TestEqual(FString::Printf(TEXT("IsTransitionAllowed agrees: %s"), *Pair),
				UAshCombatComponent::IsTransitionAllowed(FromState, ToState), ExpectedTransition[From][To]);

			UAshCombatComponent* Combat = MakeCombat();
			TestNotNull(FString::Printf(TEXT("Component created for %s"), *Pair), Combat);
			if (Combat == nullptr || !DriveTo(Combat, FromState))
			{
				return false;
			}
			const bool Result = Combat->TryTransitionTo(ToState);
			if (ExpectedTransition[From][To])
			{
				TestTrue(FString::Printf(TEXT("Allowed: %s"), *Pair), Result);
				TestEqual(FString::Printf(TEXT("State after allowed %s"), *Pair),
					static_cast<int32>(Combat->GetState()), To);
			}
			else
			{
				TestFalse(FString::Printf(TEXT("Refused: %s"), *Pair), Result);
				TestEqual(FString::Printf(TEXT("Refused %s leaves the state alone"), *Pair),
					static_cast<int32>(Combat->GetState()), From);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshCombatStateChangedTest,
	"System.Ashes.Combat.StateChangedEvent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshCombatStateChangedTest::RunTest(const FString& Parameters)
{
	UAshCombatComponent* Combat = MakeCombat();
	TestNotNull(TEXT("Combat component created"), Combat);
	if (Combat == nullptr)
	{
		return false;
	}
	TestEqual(TEXT("Starts in Idle"), static_cast<int32>(Combat->GetState()),
		static_cast<int32>(EAshCombatState::Idle));

	UCombatStateRecorder* Recorder = NewObject<UCombatStateRecorder>();
	TestNotNull(TEXT("Recorder created"), Recorder);
	Combat->OnStateChanged.AddDynamic(Recorder, &UCombatStateRecorder::HandleStateChanged);

	// A successful transition fires once, with previous and new.
	TestTrue(TEXT("Idle -> Guard succeeds"), Combat->TryTransitionTo(EAshCombatState::Guard));
	TestEqual(TEXT("One event after one transition"), Recorder->EventCount, 1);
	TestEqual(TEXT("Event previous is Idle"), static_cast<int32>(Recorder->LastPrevious),
		static_cast<int32>(EAshCombatState::Idle));
	TestEqual(TEXT("Event new is Guard"), static_cast<int32>(Recorder->LastNew),
		static_cast<int32>(EAshCombatState::Guard));

	// A refused transition fires nothing and changes nothing.
	TestFalse(TEXT("Guard -> Attack refused"), Combat->TryTransitionTo(EAshCombatState::Attack));
	TestEqual(TEXT("No event from a refused transition"), Recorder->EventCount, 1);
	TestEqual(TEXT("Still guarding after refusal"), static_cast<int32>(Combat->GetState()),
		static_cast<int32>(EAshCombatState::Guard));

	// A self-transition is refused too (only Attack re-enters).
	TestFalse(TEXT("Guard -> Guard refused"), Combat->TryTransitionTo(EAshCombatState::Guard));
	TestEqual(TEXT("No event from a self-transition"), Recorder->EventCount, 1);

	// Attack -> Attack (next attack after the cancel point) is
	// the one re-entry, and it fires like any other transition.
	TestTrue(TEXT("Guard -> Idle"), Combat->TryTransitionTo(EAshCombatState::Idle));
	TestTrue(TEXT("Idle -> Attack"), Combat->TryTransitionTo(EAshCombatState::Attack));
	TestTrue(TEXT("Attack -> Attack re-entry"), Combat->TryTransitionTo(EAshCombatState::Attack));
	TestEqual(TEXT("Attack re-entry fired an event"), Recorder->EventCount, 4);
	TestEqual(TEXT("Re-entry previous is Attack"), static_cast<int32>(Recorder->LastPrevious),
		static_cast<int32>(EAshCombatState::Attack));
	TestEqual(TEXT("Re-entry new is Attack"), static_cast<int32>(Recorder->LastNew),
		static_cast<int32>(EAshCombatState::Attack));

	// Dead is terminal: every attempt is refused and silent.
	TestTrue(TEXT("Attack -> Dead"), Combat->TryTransitionTo(EAshCombatState::Dead));
	TestEqual(TEXT("Death fired an event"), Recorder->EventCount, 5);
	TestFalse(TEXT("Dead -> Idle refused"), Combat->TryTransitionTo(EAshCombatState::Idle));
	TestFalse(TEXT("Dead -> Dead refused"), Combat->TryTransitionTo(EAshCombatState::Dead));
	TestEqual(TEXT("No events after death"), Recorder->EventCount, 5);
	TestEqual(TEXT("Dead stays Dead"), static_cast<int32>(Combat->GetState()),
		static_cast<int32>(EAshCombatState::Dead));
	return true;
}
