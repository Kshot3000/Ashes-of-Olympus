#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "AshCombatComponent.h"
#include "AshHitFeedbackComponent.h"
#include "AshMath.h"
#include "AshStatsComponent.h"
#include "AshTestHelpers.generated.h"

// Records UAshStatsComponent::OnStagger broadcasts so tests can
// count them and read the duration each one carried.
UCLASS()
class UStaggerRecorder : public UObject
{
	GENERATED_BODY()

public:
	int32 EventCount = 0;
	float LastDuration = -1.f;

	UFUNCTION()
	void HandleStagger(float Duration)
	{
		++EventCount;
		LastDuration = Duration;
	}
};

// Records UAshStatsComponent::OnHitResolved broadcasts so tests
// can count them and read the hit and damage each one carried.
UCLASS()
class UHitResolvedRecorder : public UObject
{
	GENERATED_BODY()

public:
	int32 EventCount = 0;
	FAshHit LastHit;
	float LastDamageDealt = -1.f;

	UFUNCTION()
	void HandleHitResolved(const FAshHit& Hit, float DamageDealt)
	{
		++EventCount;
		LastHit = Hit;
		LastDamageDealt = DamageDealt;
	}
};

// Records UAshCombatComponent::OnParrySucceeded broadcasts so tests
// can count them and read the hit each one carried.
UCLASS()
class UParryRecorder : public UObject
{
	GENERATED_BODY()

public:
	int32 EventCount = 0;
	FAshHit LastHit;

	UFUNCTION()
	void HandleParried(const FAshHit& Hit)
	{
		++EventCount;
		LastHit = Hit;
	}
};

// Records UAshCombatComponent::OnAttackPhaseChanged broadcasts so
// tests can count them and read the previous/new phase and move.
UCLASS()
class UAttackPhaseRecorder : public UObject
{
	GENERATED_BODY()

public:
	int32 EventCount = 0;
	EAshAttackPhase LastPrevious = EAshAttackPhase::None;
	EAshAttackPhase LastNew = EAshAttackPhase::None;
	FName LastMoveId;

	UFUNCTION()
	void HandlePhaseChanged(EAshAttackPhase Previous, EAshAttackPhase NewPhase, FName MoveId)
	{
		++EventCount;
		LastPrevious = Previous;
		LastNew = NewPhase;
		LastMoveId = MoveId;
	}
};

// Records UAshLockOnComponent::OnLockChanged broadcasts so tests
// can count them and read the locked state and id each one carried.
UCLASS()
class ULockOnRecorder : public UObject
{
	GENERATED_BODY()

public:
	int32 EventCount = 0;
	bool LastLocked = false;
	FName LastLockedId;

	UFUNCTION()
	void HandleLockChanged(bool bLocked, FName LockedId)
	{
		++EventCount;
		LastLocked = bLocked;
		LastLockedId = LockedId;
	}
};

// Records UAshHitFeedbackComponent::OnHitFeedback broadcasts so
// tests can count them and read the tier, hit and damage each one
// carried. This is the sound / sparks / flinch presentation hook.
UCLASS()
class UHitFeedbackRecorder : public UObject
{
	GENERATED_BODY()

public:
	int32 EventCount = 0;
	EAshHitTier LastTier = EAshHitTier::Light;
	FAshHit LastHit;
	float LastDamageDealt = -1.f;

	UFUNCTION()
	void HandleHitFeedback(EAshHitTier Tier, const FAshHit& Hit, float DamageDealt)
	{
		++EventCount;
		LastTier = Tier;
		LastHit = Hit;
		LastDamageDealt = DamageDealt;
	}
};

// Records UAshEnemySensesComponent::OnAlertChanged broadcasts so
// tests can count them and read the alerted state each one carried.
UCLASS()
class UEnemyAlertRecorder : public UObject
{
	GENERATED_BODY()

public:
	int32 EventCount = 0;
	bool LastAlerted = false;

	UFUNCTION()
	void HandleAlertChanged(bool bAlerted)
	{
		++EventCount;
		LastAlerted = bAlerted;
	}
};

// Records AAshHearth::OnRested broadcasts so tests can count
// them and read the hearth id and respawned count each one
// carried.
UCLASS()
class URestRecorder : public UObject
{
	GENERATED_BODY()

public:
	int32 EventCount = 0;
	FName LastHearthId;
	int32 LastEnemiesRespawned = -1;

	UFUNCTION()
	void HandleRested(FName HearthId, int32 EnemiesRespawned)
	{
		++EventCount;
		LastHearthId = HearthId;
		LastEnemiesRespawned = EnemiesRespawned;
	}
};

// Records UAshStatsComponent::OnDied broadcasts so tests can
// count them (once per crossing to zero health).
UCLASS()
class UDiedRecorder : public UObject
{
	GENERATED_BODY()

public:
	int32 EventCount = 0;

	UFUNCTION()
	void HandleDied()
	{
		++EventCount;
	}
};

// Records UAshKylixComponent::OnDrinkStarted, OnDrinkHealed and
// OnDrinkEnded broadcasts so tests can count them and read the
// heal amount and healed flag each one carried.
UCLASS()
class UDrinkRecorder : public UObject
{
	GENERATED_BODY()

public:
	int32 StartedEventCount = 0;
	int32 HealedEventCount = 0;
	float LastHealAmount = -1.f;
	int32 EndedEventCount = 0;
	bool LastEndedHealed = false;

	UFUNCTION()
	void HandleDrinkStarted()
	{
		++StartedEventCount;
	}

	UFUNCTION()
	void HandleDrinkHealed(float Amount)
	{
		++HealedEventCount;
		LastHealAmount = Amount;
	}

	UFUNCTION()
	void HandleDrinkEnded(bool bHealed)
	{
		++EndedEventCount;
		LastEndedHealed = bHealed;
	}
};

// Records UAshObolComponent::OnObolsDropped and
// OnObolsPickedUp broadcasts so tests can count them and read
// the amount and drop location each one carried.
UCLASS()
class UObolRecorder : public UObject
{
	GENERATED_BODY()

public:
	int32 DroppedEventCount = 0;
	int32 LastDroppedAmount = -1;
	FVector LastDropLocation = FVector::ZeroVector;
	int32 PickedUpEventCount = 0;
	int32 LastPickedUpAmount = -1;

	UFUNCTION()
	void HandleDropped(int32 Amount, const FVector& Location)
	{
		++DroppedEventCount;
		LastDroppedAmount = Amount;
		LastDropLocation = Location;
	}

	UFUNCTION()
	void HandlePickedUp(int32 Amount)
	{
		++PickedUpEventCount;
		LastPickedUpAmount = Amount;
	}
};

// Records UAshCombatComponent::OnStateChanged broadcasts so
// tests can count them and read the previous/new pair.
UCLASS()
class UCombatStateRecorder : public UObject
{
	GENERATED_BODY()

public:
	int32 EventCount = 0;
	EAshCombatState LastPrevious = EAshCombatState::Idle;
	EAshCombatState LastNew = EAshCombatState::Idle;

	UFUNCTION()
	void HandleStateChanged(EAshCombatState Previous, EAshCombatState NewState)
	{
		++EventCount;
		LastPrevious = Previous;
		LastNew = NewState;
	}
};
