#include "AshCombatComponent.h"
#include "AshMath.h"

// Parry, parry stagger, critical hits and backstabs (M1-11).
// Kept in their own file so AshCombatComponent.cpp stays under
// the 400-line limit, as the guard (M1-10) does. Every state
// change here goes through TryTransitionTo, and every timing
// update through Advance, like the dodge and guard code.

bool UAshCombatComponent::TryParry()
{
	if (State != EAshCombatState::Idle)
	{
		return false;
	}
	if (!TryTransitionTo(EAshCombatState::Parry))
	{
		return false;
	}
	bHasCurrentParry = true;
	ParryElapsed = 0.f;
	return true;
}

float UAshCombatComponent::GetParryElapsed() const
{
	return (State == EAshCombatState::Parry && bHasCurrentParry) ? ParryElapsed : 0.f;
}

bool UAshCombatComponent::IsParryActive() const
{
	return State == EAshCombatState::Parry && bHasCurrentParry &&
		ParryElapsed + AttackEpsilon >= ParryActiveFrom &&
		ParryElapsed <= ParryActiveTo + AttackEpsilon;
}

bool UAshCombatComponent::AdvanceParry(float DeltaSeconds)
{
	if (State != EAshCombatState::Parry)
	{
		// An interruption (Stagger, Dead, ...) drops the parry.
		bHasCurrentParry = false;
		ParryElapsed = 0.f;
		return false;
	}
	if (!bHasCurrentParry)
	{
		// Entered through a direct TryTransitionTo(Parry):
		// start the timing on the first Advance.
		bHasCurrentParry = true;
		ParryElapsed = 0.f;
	}
	ParryElapsed += DeltaSeconds;
	if (ParryElapsed + AttackEpsilon >= ParryTotalDuration)
	{
		bHasCurrentParry = false;
		ParryElapsed = 0.f;
		TryTransitionTo(EAshCombatState::Idle);
	}
	return true;
}

void UAshCombatComponent::HandleParrySuccess(const FAshHit& Hit)
{
	if (!IsParryActive())
	{
		return;
	}
	// Consume the parry, then report it.
	bHasCurrentParry = false;
	ParryElapsed = 0.f;
	TryTransitionTo(EAshCombatState::Idle);
	OnParrySucceeded.Broadcast(Hit);
}

void UAshCombatComponent::SetIsBoss(bool bInIsBoss)
{
	bIsBoss = bInIsBoss;
}

bool UAshCombatComponent::ConsumeOpenToCritical()
{
	if (!bOpenToCritical)
	{
		return false;
	}
	bOpenToCritical = false;
	return true;
}

void UAshCombatComponent::SetOpenToCritical(bool bOpen)
{
	bOpenToCritical = bOpen;
}

void UAshCombatComponent::StaggerFromParry()
{
	if (State == EAshCombatState::Dead)
	{
		return;
	}
	if (bIsBoss)
	{
		// Bosses take three parries: the first two do not
		// stagger, and the count restarts on the third.
		++ParryHitsTaken;
		if (ParryHitsTaken < 3)
		{
			return;
		}
		ParryHitsTaken = 0;
	}
	if (!TryTransitionTo(EAshCombatState::Stagger))
	{
		return;
	}
	ParryStaggerRemaining = ParryStaggerDuration;
	bOpenToCritical = true;
}

bool UAshCombatComponent::AdvanceParryStagger(float DeltaSeconds)
{
	if (State != EAshCombatState::Stagger || ParryStaggerRemaining <= 0.f)
	{
		return false;
	}
	ParryStaggerRemaining -= DeltaSeconds;
	if (ParryStaggerRemaining <= AttackEpsilon)
	{
		ParryStaggerRemaining = 0.f;
		bOpenToCritical = false;
		TryTransitionTo(EAshCombatState::Idle);
	}
	return true;
}

bool UAshCombatComponent::TryCriticalHit(const FAshMoveRow& Move, UAshCombatComponent* TargetCombat)
{
	if (TargetCombat == nullptr || !TargetCombat->IsOpenToCritical() ||
		TargetCombat->GetState() == EAshCombatState::Dead)
	{
		return false;
	}
	if (State != EAshCombatState::Idle || !IsMoveWellFormed(Move))
	{
		return false;
	}
	if (!StartAttackInternal(Move))
	{
		// The stamina gate refused the start: leave the
		// opening unconsumed for a later attempt.
		return false;
	}
	// The attack is running: consume the opening and run the
	// critical timer for the attack's scaled total duration.
	TargetCombat->ConsumeOpenToCritical();
	CriticalAttackRemaining = Scaled(Move.WindUp + Move.Active + Move.Recovery);
	return true;
}

bool UAshCombatComponent::TryBackstab(const FAshMoveRow& Move, float DistanceM, float AngleBehindDegrees, bool bTargetAware)
{
	if (!UAshMath::IsBackstab(DistanceM, AngleBehindDegrees, bTargetAware))
	{
		return false;
	}
	if (State != EAshCombatState::Idle || !IsMoveWellFormed(Move))
	{
		return false;
	}
	if (!StartAttackInternal(Move))
	{
		return false;
	}
	BackstabAttackRemaining = Scaled(Move.WindUp + Move.Active + Move.Recovery);
	return true;
}

float UAshCombatComponent::GetEffectiveHitMultiplier(const FAshMoveRow& Move) const
{
	float Multiplier = Move.DamageMult;
	if (IsInCriticalAttack())
	{
		Multiplier *= UAshMath::CriticalMultiplier();
	}
	else if (IsCurrentAttackBackstab())
	{
		Multiplier *= UAshMath::BackstabMultiplier();
	}
	return Multiplier;
}

bool UAshCombatComponent::AdvanceCounterAttackTimers(float DeltaSeconds)
{
	// The Answering Blow window runs in Guard and Idle too,
	// so it ticks here, in the pass Advance always reaches
	// when no stagger or parry is consuming the tick.
	AdvanceAnsweringBlowWindow(DeltaSeconds);

	if (State != EAshCombatState::Attack || !bHasCurrentMove)
	{
		// An interruption or a finished attack ends all
		// timers, so a stale flag can never fold a
		// multiplier into a later, ordinary attack.
		CriticalAttackRemaining = 0.f;
		BackstabAttackRemaining = 0.f;
		AnsweringBlowAttackRemaining = 0.f;
		return false;
	}
	CriticalAttackRemaining = FMath::Max(0.f, CriticalAttackRemaining - DeltaSeconds);
	BackstabAttackRemaining = FMath::Max(0.f, BackstabAttackRemaining - DeltaSeconds);
	AnsweringBlowAttackRemaining = FMath::Max(0.f, AnsweringBlowAttackRemaining - DeltaSeconds);
	return false;
}
