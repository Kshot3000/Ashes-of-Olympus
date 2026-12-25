#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "AshCombatComponent.h"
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
