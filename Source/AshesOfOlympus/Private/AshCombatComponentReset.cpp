#include "AshCombatComponent.h"

// Forced reset for hearth rests and respawns (M1-20). The
// transition table keeps Dead terminal and every action in
// its own timing, so this bypasses it on purpose: clear all
// transient state, then return to Idle. Split out of
// AshCombatComponent.cpp, which is at the 400-line limit.
void UAshCombatComponent::ResetToIdle()
{
	const EAshCombatState PreviousState = State;
	ClearAttackState();
	ClearDodgeState();
	ClearBufferedInput();
	GuardBreakStaggerRemaining = 0.f;
	bHasCurrentParry = false;
	ParryElapsed = 0.f;
	ParryStaggerRemaining = 0.f;
	ParryHitsTaken = 0;
	CriticalAttackRemaining = 0.f;
	BackstabAttackRemaining = 0.f;
	bAnsweringBlowWindowArmed = false;
	AnsweringBlowElapsed = 0.f;
	AnsweringBlowAttackRemaining = 0.f;
	bOpenToCritical = false;
	State = EAshCombatState::Idle;
	if (PreviousState != EAshCombatState::Idle)
	{
		OnStateChanged.Broadcast(PreviousState, State);
	}
}
