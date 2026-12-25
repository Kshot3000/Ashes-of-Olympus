#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AshCombatComponent.generated.h"

// The action state machine from document 05: Idle, Attack,
// Dodge, Guard, Parry, Stagger, Drink, Dead. This task is the
// states and the allowed changes between them only; no attacks
// run yet. M1-07 adds attack timing on top of this, M1-09 the
// dodge, M1-10 guard, M1-11 parry, and M1-22 the drink, each
// adding its own timing or cost gate before calling
// TryTransitionTo, which stays the one place a state changes.
//
// The allowed set is deliberately the smallest one document 02
// supports, so every later gate has something to build on:
//   - Idle enters every other state.
//   - An action that finishes returns to Idle.
//   - An attack may cancel into a dodge or a next attack
//     (document 02: "After the cancel point, a buffered dodge
//     or next attack may start") -- Attack is the only state
//     that may re-enter itself, for a chain.
//   - Any state except Dead can be interrupted by Stagger
//     (poise break or a hit that staggers) or by Dead.
// Every other cross-action change is refused. A refused
// attempt changes nothing and fires no event. Dead is
// terminal: nothing leaves it through TryTransitionTo.
//
// IsTransitionAllowed is the pure pair table, with no engine
// state, so tests can check all 64 pairs without mutating
// anything. TryTransitionTo applies it and broadcasts
// OnStateChanged once per successful change.
UENUM(BlueprintType)
enum class EAshCombatState : uint8
{
	Idle,
	Attack,
	Dodge,
	Guard,
	Parry,
	Stagger,
	Drink,
	Dead
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAshCombatStateChanged, EAshCombatState, PreviousState, EAshCombatState, NewState);

UCLASS(ClassGroup=(Ashes), meta=(BlueprintSpawnableComponent))
class ASHESOFOLYMPUS_API UAshCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAshCombatComponent();

	// Pure pair table: is From -> To allowed? See the header
	// comment for the rules. The 64-pair test checks this
	// against TryTransitionTo.
	static bool IsTransitionAllowed(EAshCombatState From, EAshCombatState To);

	// Move to NewState if the pair is allowed. On success the
	// state changes and OnStateChanged broadcasts once with
	// the previous and new states. On refusal nothing changes
	// and no event fires.
	bool TryTransitionTo(EAshCombatState NewState);

	EAshCombatState GetState() const { return State; }

	// Fired once per successful transition, with the previous
	// and new states.
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnAshCombatStateChanged OnStateChanged;

private:
	EAshCombatState State = EAshCombatState::Idle;
};
