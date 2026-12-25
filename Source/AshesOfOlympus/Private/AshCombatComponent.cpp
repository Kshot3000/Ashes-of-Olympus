#include "AshCombatComponent.h"

UAshCombatComponent::UAshCombatComponent()
{
	// No tick: M1-06 has no timing. Later tasks drive their
	// own clocks through Advance-style calls, as the stats
	// component does, so combat stays testable with no tick.
	PrimaryComponentTick.bCanEverTick = false;
}

bool UAshCombatComponent::IsTransitionAllowed(EAshCombatState From, EAshCombatState To)
{
	switch (From)
	{
	case EAshCombatState::Idle:
		// Idle enters every other state, but not itself.
		return To != EAshCombatState::Idle;
	case EAshCombatState::Attack:
		// Finish to Idle, cancel into Dodge or a next attack,
		// or be interrupted by Stagger or Dead.
		return To == EAshCombatState::Idle
			|| To == EAshCombatState::Attack
			|| To == EAshCombatState::Dodge
			|| To == EAshCombatState::Stagger
			|| To == EAshCombatState::Dead;
	case EAshCombatState::Dodge:
	case EAshCombatState::Parry:
	case EAshCombatState::Drink:
		// Finish to Idle, or be interrupted by Stagger or Dead.
		return To == EAshCombatState::Idle
			|| To == EAshCombatState::Stagger
			|| To == EAshCombatState::Dead;
	case EAshCombatState::Guard:
		// Release to Idle, dodge out, or be interrupted.
		return To == EAshCombatState::Idle
			|| To == EAshCombatState::Dodge
			|| To == EAshCombatState::Stagger
			|| To == EAshCombatState::Dead;
	case EAshCombatState::Stagger:
		// The stagger ends to Idle, or death.
		return To == EAshCombatState::Idle
			|| To == EAshCombatState::Dead;
	case EAshCombatState::Dead:
		// Terminal: nothing leaves Dead.
		return false;
	}
	return false;
}

bool UAshCombatComponent::TryTransitionTo(EAshCombatState NewState)
{
	if (!IsTransitionAllowed(State, NewState))
	{
		return false;
	}
	const EAshCombatState PreviousState = State;
	State = NewState;
	OnStateChanged.Broadcast(PreviousState, NewState);
	return true;
}
