#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AshStatsComponent.generated.h"

// Health, stamina and focus for one character. Poise is M1-05 and the
// full ApplyHit(FAshHit&) pipeline is M1-08; TakeDamage here is only
// the health reduction those will build on.
//
// Stamina follows document 02: it regenerates after a delay, more
// slowly while guarding, and sprinting in combat drains it instead.
// Advance(DeltaSeconds) is the whole time-driven update, and Tick
// just forwards to it, so tests can drive simulated time with no
// graphics or world tick. Maxima come from UAshMath; the rates are
// document 02's starting values, editable on the component.
UCLASS(ClassGroup=(Ashes), meta=(BlueprintSpawnableComponent))
class ASHESOFOLYMPUS_API UAshStatsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAshStatsComponent();

	// Set the maxima from UAshMath for the given stats and refill
	// everything. Calling again refills (a hearth rest, later).
	void InitializeFromStats(int32 Vitality, int32 Endurance, int32 Devotion, int32 Cunning);

	// Set the maxima directly and refill everything.
	void InitializeWithMaxima(int32 MaxHealth, int32 MaxStamina, int32 MaxFocus);

	float GetHealth() const { return Health; }
	int32 GetMaxHealth() const { return MaxHealth; }
	float GetStamina() const { return Stamina; }
	int32 GetMaxStamina() const { return MaxStamina; }
	float GetFocus() const { return Focus; }
	int32 GetMaxFocus() const { return MaxFocus; }
	bool IsDead() const { return Health <= 0.f; }

	// Spend stamina for an action. An action may start with any
	// stamina above zero, and a spend may reach zero but not go
	// below it: spending more than the pool, or anything at zero,
	// fails and changes nothing. A successful spend restarts the
	// regen delay.
	bool TrySpendStamina(float Amount);

	// Spend focus for a rite. Same zero rules as stamina. Focus
	// never regenerates with time; only RestoreFocus refills it.
	bool TrySpendFocus(float Amount);

	// Reduce health by Amount, clamped at zero. Negative amounts
	// do nothing. Does not touch the stamina delay.
	void TakeDamage(float Amount);

	// Add health or focus, clamped at the maximum. Negative
	// amounts do nothing.
	void RestoreHealth(float Amount);
	void RestoreFocus(float Amount);

	// While guarding, stamina regens at GuardingStaminaRegenRate
	// instead of StaminaRegenRate. Sprinting in combat drains
	// stamina instead of regening; sprinting outside combat is
	// not a drain, so callers only set this while in combat.
	void SetGuarding(bool bNewGuarding) { bGuarding = bNewGuarding; }
	bool IsGuarding() const { return bGuarding; }
	void SetSprintingInCombat(bool bNewSprinting) { bSprintingInCombat = bNewSprinting; }
	bool IsSprintingInCombat() const { return bSprintingInCombat; }

	// Advance the stamina delay / regen / sprint drain by a
	// simulated DeltaSeconds. Non-positive time is a no-op.
	// Regen applies only to the part of the tick past
	// StaminaRegenDelay, so a tick landing exactly on the delay
	// regens nothing yet.
	void Advance(float DeltaSeconds);

protected:
	void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, Category = "Stamina")
	float StaminaRegenRate = 45.f;      // per second, after the delay

	UPROPERTY(EditAnywhere, Category = "Stamina")
	float GuardingStaminaRegenRate = 15.f; // per second, after the delay

	UPROPERTY(EditAnywhere, Category = "Stamina")
	float StaminaRegenDelay = 0.5f;     // seconds after stamina use

	UPROPERTY(EditAnywhere, Category = "Stamina")
	float SprintDrainRate = 12.f;       // per second, in combat

private:
	int32 MaxHealth = 0;
	int32 MaxStamina = 0;
	int32 MaxFocus = 0;
	float Health = 0.f;
	float Stamina = 0.f;
	float Focus = 0.f;
	float TimeSinceStaminaUse = 0.f;
	bool bGuarding = false;
	bool bSprintingInCombat = false;
};
