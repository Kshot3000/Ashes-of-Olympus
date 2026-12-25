#include "AshStatsComponent.h"
#include "AshMath.h"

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
	MaxHealth = FMath::Max(1, InMaxHealth);
	MaxStamina = FMath::Max(1, InMaxStamina);
	MaxFocus = FMath::Max(1, InMaxFocus);
	Health = (float)MaxHealth;
	Stamina = (float)MaxStamina;
	Focus = (float)MaxFocus;
	TimeSinceStaminaUse = 0.f;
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
	Health = FMath::Max(0.f, Health - Amount);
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
		return;
	}
	const float TimeBefore = TimeSinceStaminaUse;
	TimeSinceStaminaUse += DeltaSeconds;
	// Only the part of this tick past the delay regens.
	const float RegenTime = FMath::Max(0.f, TimeSinceStaminaUse - FMath::Max(TimeBefore, StaminaRegenDelay));
	if (RegenTime > 0.f)
	{
		const float Rate = bGuarding ? GuardingStaminaRegenRate : StaminaRegenRate;
		Stamina = FMath::Min((float)MaxStamina, Stamina + Rate * RegenTime);
	}
}

void UAshStatsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Advance(DeltaTime);
}
