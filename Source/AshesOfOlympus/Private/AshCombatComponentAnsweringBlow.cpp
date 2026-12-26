#include "AshCombatComponent.h"
#include "AshDataSubsystem.h"
#include "AshMath.h"
#include "AshStatsComponent.h"

bool UAshCombatComponent::IsHeavyMove(const FAshMoveRow& Move)
{
	// The moves.csv convention: heavy rows carry "Heavy" in
	// their AnimTag (SwordHeavy, SwordHeavyCharged).
	return Move.AnimTag.ToString().Contains(TEXT("Heavy"));
}

void UAshCombatComponent::RecordBlockedHit()
{
	bAnsweringBlowWindowArmed = true;
	AnsweringBlowElapsed = 0.f;
}

float UAshCombatComponent::GetAnsweringBlowTimeRemaining() const
{
	if (!bAnsweringBlowWindowArmed)
	{
		return 0.f;
	}
	return FMath::Max(0.f, UAshMath::GetAnsweringBlowParams().Window - AnsweringBlowElapsed);
}

void UAshCombatComponent::AdvanceAnsweringBlowWindow(float DeltaSeconds)
{
	if (!bAnsweringBlowWindowArmed)
	{
		return;
	}
	AnsweringBlowElapsed += DeltaSeconds;
	// Inclusive at the window edge, like the dodge and parry
	// windows: only a tick past it closes the window.
	if (AnsweringBlowElapsed > UAshMath::GetAnsweringBlowParams().Window + AttackEpsilon)
	{
		bAnsweringBlowWindowArmed = false;
	}
}

bool UAshCombatComponent::TryAnsweringBlow(const FAshMoveRow& Move)
{
	const UAshMath::FAnsweringBlowParams Params = UAshMath::GetAnsweringBlowParams();

	// Only a heavy, only inside the window, only from Guard or
	// Idle. Refusals spend nothing, keep the window, and do
	// not release a held guard.
	if (!IsAnsweringBlowWindowOpen() || !IsHeavyMove(Move))
	{
		return false;
	}
	if (State != EAshCombatState::Idle && State != EAshCombatState::Guard)
	{
		return false;
	}

	// The blow runs the heavy's active and recovery with the
	// document 09 wind-up, damage, poise and stamina cost.
	FAshMoveRow Blow = Move;
	Blow.WindUp = Params.WindUp;
	Blow.DamageMult = Params.DamageMult;
	Blow.PoiseDamage = Params.PoiseDamage;
	Blow.StaminaCost = Params.StaminaCost;
	if (!IsMoveWellFormed(Blow))
	{
		return false;
	}
	// Pre-check the cost so a stamina refusal leaves a held
	// guard in place; StartAttackInternal spends it for real.
	if (StatsComponent != nullptr && Params.StaminaCost > 0.f
		&& StatsComponent->GetStamina() < Params.StaminaCost)
	{
		return false;
	}

	// Guard has no transition into Attack, so release first
	// (Guard to Idle is allowed), then start the blow.
	if (State == EAshCombatState::Guard && !TryTransitionTo(EAshCombatState::Idle))
	{
		return false;
	}
	if (!StartAttackInternal(Blow))
	{
		return false;
	}

	AnsweringBlowAttackRemaining = Scaled(Blow.WindUp + Blow.Active + Blow.Recovery);
	// A started blow consumes the window.
	bAnsweringBlowWindowArmed = false;
	return true;
}
