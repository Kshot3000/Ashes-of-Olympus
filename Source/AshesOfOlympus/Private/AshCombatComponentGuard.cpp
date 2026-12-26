#include "AshCombatComponent.h"
#include "AshStatsComponent.h"

// Guard (M1-10), kept in its own translation unit so
// AshCombatComponent.cpp stays under the 400-line limit.
// The state changes themselves still go through
// TryTransitionTo in that file.

bool UAshCombatComponent::TryGuard()
{
	if (State != EAshCombatState::Idle)
	{
		return false;
	}
	return TryTransitionTo(EAshCombatState::Guard);
}

bool UAshCombatComponent::TryReleaseGuard()
{
	if (State != EAshCombatState::Guard)
	{
		return false;
	}
	return TryTransitionTo(EAshCombatState::Idle);
}

void UAshCombatComponent::SetGuardStats(float InGuardProtection, float InGuardStrength)
{
	GuardProtection = FMath::Clamp(InGuardProtection, 0.f, 1.f);
	GuardStrength = FMath::Max(0.f, InGuardStrength);
}

void UAshCombatComponent::SetFacing(const FVector& InFacing)
{
	FVector Normalized = InFacing;
	if (Normalized.Normalize(AttackEpsilon))
	{
		Facing = Normalized;
	}
}

bool UAshCombatComponent::IsInGuardArc(const FVector& FacingDir, const FVector& HitDirection)
{
	FVector F = FacingDir;
	FVector H = HitDirection;
	if (!F.Normalize(AttackEpsilon) || !H.Normalize(AttackEpsilon))
	{
		return false;
	}
	// The hit is guarded when the attacker, which lies along
	// -HitDirection, is within half of the 120-degree front
	// arc: dot >= cos(60 degrees) = 0.5, inclusive.
	return F.Dot(-H) >= 0.5f - AttackEpsilon;
}

bool UAshCombatComponent::IsHitBlocked(const FAshHit& Hit) const
{
	if (!IsGuarding() || !Hit.bCanBeGuarded)
	{
		return false;
	}
	// Guard reduces physical damage only; an unset element
	// counts as physical (the hitbox sets "Physical").
	if (!Hit.Element.IsNone() && !Hit.Element.ToString().Equals(TEXT("Physical"), ESearchCase::IgnoreCase))
	{
		return false;
	}
	return IsInGuardArc(Facing, Hit.Direction);
}

void UAshCombatComponent::BreakGuard()
{
	if (State != EAshCombatState::Guard)
	{
		return;
	}
	if (!TryTransitionTo(EAshCombatState::Stagger))
	{
		return;
	}
	// Armed after the transition, so TryTransitionTo's
	// leaving-Stagger clear does not wipe it.
	GuardBreakStaggerRemaining = GuardBreakStaggerDuration;
}

bool UAshCombatComponent::AdvanceGuardBreakStagger(float DeltaSeconds)
{
	if (State != EAshCombatState::Stagger || GuardBreakStaggerRemaining <= 0.f)
	{
		return false;
	}
	GuardBreakStaggerRemaining -= DeltaSeconds;
	if (GuardBreakStaggerRemaining <= AttackEpsilon)
	{
		GuardBreakStaggerRemaining = 0.f;
		TryTransitionTo(EAshCombatState::Idle);
	}
	return true;
}
