#include "AshCombatComponent.h"

// Drink entry only: the transition table already lets Idle
// enter Drink and nothing else. Sip timing, the heal, and the
// hit cancel live in UAshKylixComponent.
bool UAshCombatComponent::TryDrink()
{
	if (State != EAshCombatState::Idle)
	{
		return false;
	}
	return TryTransitionTo(EAshCombatState::Drink);
}
