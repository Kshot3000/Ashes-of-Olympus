#include "AshStatsComponent.h"
#include "AshCombatComponent.h"
#include "AshMath.h"
#include "GameFramework/Actor.h"

UAshStatsComponent::UAshStatsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UAshStatsComponent::InitializeFromStats(int32 Vitality, int32 Endurance, int32 Devotion, int32 Cunning)
{
	InitializeWithMaxima(UAshMath::HealthMax(Vitality),
		UAshMath::StaminaMax(Endurance),
		UAshMath::FocusMax(Devotion, Cunning));
}

void UAshStatsComponent::InitializeWithMaxima(int32 InMaxHealth, int32 InMaxStamina, int32 InMaxFocus)
{
	InitializeWithMaxima(InMaxHealth, InMaxStamina, InMaxFocus, 0);
}

void UAshStatsComponent::InitializeWithMaxima(int32 InMaxHealth, int32 InMaxStamina, int32 InMaxFocus, int32 InMaxPoise)
{
	MaxHealth = FMath::Max(1, InMaxHealth);
	MaxStamina = FMath::Max(1, InMaxStamina);
	MaxFocus = FMath::Max(1, InMaxFocus);
	MaxPoise = FMath::Max(0, InMaxPoise);
	Health = (float)MaxHealth;
	Stamina = (float)MaxStamina;
	Focus = (float)MaxFocus;
	Poise = (float)MaxPoise;
	TimeSinceStaminaUse = 0.f;
	TimeSincePoiseHit = PoiseRefillDelay;
	StaggerRemaining = 0.f;
	bIsBoss = false;
	bStaggered = false;
}

void UAshStatsComponent::ApplyPoiseDamage(float Amount)
{
	if (Amount <= 0.f || MaxPoise <= 0)
	{
		return;
	}
	TimeSincePoiseHit = 0.f;
	if (bStaggered)
	{
		Poise = 0.f;
		return;
	}
	Poise = FMath::Max(0.f, Poise - Amount);
	if (Poise <= 0.f)
	{
		Poise = 0.f;
		bStaggered = true;
		StaggerRemaining = bIsBoss ? BossStaggerDuration : NormalStaggerDuration;
		if (CombatComponent != nullptr)
		{
			// A broken poise pool opens the target to a
			// critical hit while the stagger lasts.
			CombatComponent->SetOpenToCritical(true);
		}
		OnStagger.Broadcast(StaggerRemaining);
	}
}

bool UAshStatsComponent::TrySpendStamina(float Amount)
{
	if (Amount <= 0.f || Stamina <= 0.f || Amount > Stamina)
	{
		return false;
	}
	Stamina -= Amount;
	TimeSinceStaminaUse = 0.f;
	return true;
}

bool UAshStatsComponent::TrySpendFocus(float Amount)
{
	if (Amount <= 0.f || Focus <= 0.f || Amount > Focus)
	{
		return false;
	}
	Focus -= Amount;
	return true;
}

void UAshStatsComponent::TakeDamage(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}
	const bool bWasAlive = Health > 0.f;
	Health = FMath::Max(0.f, Health - Amount);
	if (bWasAlive && Health <= 0.f)
	{
		// Crossing to zero: combat goes Dead (a no-op when
		// already Dead or unlinked), then OnDied reports the
		// death once, so the player drops its obols here.
		if (CombatComponent != nullptr)
		{
			CombatComponent->TryTransitionTo(EAshCombatState::Dead);
		}
		OnDied.Broadcast();
	}
}

float UAshStatsComponent::ApplyFallDamage(float FallDistanceM)
{
	const float Damage = UAshMath::FallDamage(FallDistanceM, (float)MaxHealth);
	TakeDamage(Damage);
	return Damage;
}

bool UAshStatsComponent::IsGuarding() const
{
	return bGuarding || (CombatComponent != nullptr && CombatComponent->IsGuarding());
}

// A parry needs the window, a parriable hit, and a physical
// one: magic cannot be parried, so non-physical hits land.
// Guarded hits go through IsHitBlocked, which checks the
// element itself.
bool IsParriableHit(const FAshHit& Hit, UAshCombatComponent* Combat)
{
	return Combat != nullptr && Combat->IsParryActive() && Hit.bCanBeParried &&
		(Hit.Element.IsNone() || Hit.Element == TEXT("Physical"));
}

void UAshStatsComponent::ApplyHit(const FAshHit& Hit)
{
	if (CombatComponent != nullptr && CombatComponent->IsInvulnerable())
	{
		return;
	}
	if (IsDead() || Hit.AttackValue <= 0.f || Hit.DamageMult <= 0.f)
	{
		return;
	}
	if (IsParriableHit(Hit, CombatComponent))
	{
		// Parried: no damage, no poise, no stamina, and no
		// OnHitResolved. The defender's parry is consumed
		// and reported; the attacker, when its actor carries
		// a combat component, is staggered for 2.5 s and
		// open to a critical hit (bosses take three parries).
		CombatComponent->HandleParrySuccess(Hit);
		if (AActor* AttackerActor = Hit.Attacker.Get())
		{
			if (UAshCombatComponent* AttackerCombat =
				AttackerActor->FindComponentByClass<UAshCombatComponent>())
			{
				AttackerCombat->StaggerFromParry();
			}
		}
		return;
	}
	if (CombatComponent != nullptr && CombatComponent->IsHitBlocked(Hit))
	{
		// Guarded: damage reduced by the guard protection,
		// stamina lost by the hit's poise damage, and no
		// poise damage to the pool. A cost that reaches or
		// exceeds the pool drains it to zero and breaks the
		// guard; the breaking hit still takes guarded damage.
		const float Cost = UAshMath::GuardStaminaCost(Hit.PoiseDamage, CombatComponent->GetGuardStrength());
		const float Damage = UAshMath::GuardedPhysicalDamage(
			UAshMath::Damage(Hit.AttackValue, Hit.DamageMult, (float)Defence, ElementalResistance),
			CombatComponent->GetGuardProtection());
		const bool bBreaks = Cost > 0.f && Stamina <= Cost;
		if (bBreaks)
		{
			Stamina = 0.f;
			TimeSinceStaminaUse = 0.f;
		}
		else if (Cost > 0.f)
		{
			TrySpendStamina(Cost);
		}
		// Only a funded block opens the Answering Blow
		// window; a breaking hit staggers instead.
		if (!bBreaks)
		{
			CombatComponent->RecordBlockedHit();
		}
		TakeDamage(Damage);
		if (bBreaks)
		{
			CombatComponent->BreakGuard();
		}
		OnHitResolved.Broadcast(Hit, Damage);
		return;
	}
	const float Damage = UAshMath::Damage(Hit.AttackValue, Hit.DamageMult,
		(float)Defence, ElementalResistance);
	TakeDamage(Damage);
	ApplyPoiseDamage(Hit.PoiseDamage);
	OnHitResolved.Broadcast(Hit, Damage);
}

void UAshStatsComponent::RestoreHealth(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}
	Health = FMath::Min((float)MaxHealth, Health + Amount);
}

void UAshStatsComponent::RestoreFocus(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}
	Focus = FMath::Min((float)MaxFocus, Focus + Amount);
}

void UAshStatsComponent::RefillAll()
{
	// Resting at a hearth (M1-20) refills every pool, clears
	// the stagger and its open-to-critical flag, and resets
	// the poise wait. Maxima and the boss flag are kept.
	Health = (float)MaxHealth;
	Stamina = (float)MaxStamina;
	Focus = (float)MaxFocus;
	Poise = (float)MaxPoise;
	StaggerRemaining = 0.f;
	bStaggered = false;
	TimeSinceStaminaUse = 0.f;
	TimeSincePoiseHit = PoiseRefillDelay;
	if (CombatComponent != nullptr)
	{
		CombatComponent->ClearOpenToCritical();
	}
}

void UAshStatsComponent::Advance(float DeltaSeconds)
{
	if (DeltaSeconds <= 0.f)
	{
		return;
	}
	if (bSprintingInCombat)
	{
		// Sprinting drains instead of regening, and the drain is
		// stamina use, so the delay restarts.
		Stamina = FMath::Max(0.f, Stamina - SprintDrainRate * DeltaSeconds);
		TimeSinceStaminaUse = 0.f;
	}
	else
	{
		const float TimeBefore = TimeSinceStaminaUse;
		TimeSinceStaminaUse += DeltaSeconds;
		// Only the part of this tick past the delay regens.
		const float RegenTime = FMath::Max(0.f, TimeSinceStaminaUse - FMath::Max(TimeBefore, StaminaRegenDelay));
		if (RegenTime > 0.f)
		{
			const float Rate = IsGuarding() ? GuardingStaminaRegenRate : StaminaRegenRate;
			Stamina = FMath::Min((float)MaxStamina, Stamina + Rate * RegenTime);
		}
	}

	// Poise runs on its own clock, independent of sprinting:
	// the stagger counts down, then the pool refills in full
	// once PoiseRefillDelay has passed with no hit. Refill
	// waits for the stagger to end, but the clock itself
	// keeps running from the last hit, hits included.
	if (bStaggered)
	{
		StaggerRemaining -= DeltaSeconds;
		if (StaggerRemaining <= 0.f)
		{
			StaggerRemaining = 0.f;
			bStaggered = false;
			if (CombatComponent != nullptr)
			{
				CombatComponent->ClearOpenToCritical();
			}
		}
	}
	TimeSincePoiseHit += DeltaSeconds;
	if (!bStaggered && MaxPoise > 0 && Poise < (float)MaxPoise
		&& TimeSincePoiseHit >= PoiseRefillDelay)
	{
		Poise = (float)MaxPoise;
	}
}

void UAshStatsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Advance(DeltaTime);
}
