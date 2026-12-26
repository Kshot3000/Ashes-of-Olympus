#include "AshKylixComponent.h"
#include "AshCombatComponent.h"
#include "AshMath.h"
#include "AshStatsComponent.h"

UAshKylixComponent::UAshKylixComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	Sips = FMath::Clamp(StartingSips, 0, FMath::Max(0, MaxSips));
}

void UAshKylixComponent::SetSips(int32 NewSips)
{
	Sips = FMath::Clamp(NewSips, 0, FMath::Max(0, MaxSips));
}

void UAshKylixComponent::SetMaxSips(int32 NewMaxSips)
{
	MaxSips = FMath::Max(1, NewMaxSips);
	if (Sips > MaxSips)
	{
		Sips = MaxSips;
	}
}

void UAshKylixComponent::SetStatsComponent(UAshStatsComponent* NewStats)
{
	if (StatsComponent == NewStats)
	{
		return;
	}
	if (StatsComponent != nullptr)
	{
		StatsComponent->OnHitResolved.RemoveDynamic(this, &UAshKylixComponent::HandleHitResolved);
	}
	StatsComponent = NewStats;
	if (StatsComponent != nullptr)
	{
		StatsComponent->OnHitResolved.AddDynamic(this, &UAshKylixComponent::HandleHitResolved);
	}
}

void UAshKylixComponent::SetCombatComponent(UAshCombatComponent* NewCombat)
{
	CombatComponent = NewCombat;
}

bool UAshKylixComponent::TryDrink()
{
	if (bDrinking || Sips <= 0 || StatsComponent == nullptr)
	{
		return false;
	}
	if (SipDuration <= 0.f || HealAtTime < 0.f || HealAtTime >= SipDuration)
	{
		return false;
	}
	if (CombatComponent != nullptr && CombatComponent->GetState() != EAshCombatState::Idle)
	{
		return false;
	}

	// The sip is spent up front: being hit before the heal
	// cancels the heal, not the cost.
	--Sips;
	if (CombatComponent != nullptr && !CombatComponent->TryDrink())
	{
		++Sips;
		return false;
	}
	bDrinking = true;
	bHealed = false;
	DrinkElapsed = 0.f;
	OnDrinkStarted.Broadcast();
	return true;
}

void UAshKylixComponent::Advance(float DeltaSeconds)
{
	if (!bDrinking || DeltaSeconds <= 0.f)
	{
		return;
	}
	// Combat left Drink by another path (rest, death): the sip
	// is over, and no heal lands on a drink that is no longer
	// being drunk.
	if (CombatComponent != nullptr && CombatComponent->GetState() != EAshCombatState::Drink)
	{
		EndDrink();
		return;
	}
	DrinkElapsed += DeltaSeconds;
	if (!bHealed && DrinkElapsed + 1e-4f >= HealAtTime)
	{
		const float Amount = UAshMath::KylixHealthRestore(StatsComponent->GetMaxHealth());
		StatsComponent->RestoreHealth(Amount);
		bHealed = true;
		OnDrinkHealed.Broadcast(Amount);
	}
	if (DrinkElapsed + 1e-4f >= SipDuration)
	{
		EndDrink();
	}
}

void UAshKylixComponent::HandleHitResolved(const FAshHit& Hit, float DamageDealt)
{
	if (!bDrinking || DamageDealt <= 0.f)
	{
		return;
	}
	EndDrink();
}

void UAshKylixComponent::EndDrink()
{
	const bool bWasHealed = bHealed;
	bDrinking = false;
	bHealed = false;
	DrinkElapsed = 0.f;
	if (CombatComponent != nullptr && CombatComponent->GetState() == EAshCombatState::Drink)
	{
		CombatComponent->TryTransitionTo(EAshCombatState::Idle);
	}
	OnDrinkEnded.Broadcast(bWasHealed);
}

void UAshKylixComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Advance(DeltaTime);
}
