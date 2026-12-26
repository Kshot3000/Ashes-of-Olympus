#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AshStatsComponent.generated.h"

// Health, stamina, focus and poise for one character. ApplyHit is
// the one damage entry point (document 05's hit pipeline): the
// invulnerable (M1-09 dodge), guarded (M1-10 guard) and
// parried (M1-11 parry) checks all precede the damage step.
//
// Stamina follows document 02: it regenerates after a delay, more
// slowly while guarding, and sprinting in combat drains it instead.
// Poise follows document 02: the pool refills in full after a
// delay with no hit, and at zero the owner staggers (1.0 s, or
// 3.0 s kneeling for bosses) and OnStagger broadcasts the
// duration once. Advance(DeltaSeconds) is the whole time-driven
// update, and Tick just forwards to it, so tests can drive
// simulated time with no graphics or world tick. Maxima come
// from UAshMath; the rates and delays are document 02's
// starting values, editable on the component.

class AActor;
class UAshCombatComponent;

// One hit, as built by UAshHitboxComponent from a FAshMoveRow.
// DamageMult is the effective multiplier: callers fold in the
// critical (3.0) and backstab (2.5) multipliers through
// UAshCombatComponent::GetEffectiveHitMultiplier, so ApplyHit
// stays a plain formula call.
USTRUCT(BlueprintType)
struct FAshHit
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere) TWeakObjectPtr<AActor> Attacker;
	UPROPERTY(EditAnywhere) FName MoveId;
	UPROPERTY(EditAnywhere) float AttackValue = 0.f;
	UPROPERTY(EditAnywhere) float DamageMult = 1.f;
	UPROPERTY(EditAnywhere) float PoiseDamage = 0.f;
	UPROPERTY(EditAnywhere) FVector Direction = FVector::ForwardVector;
	UPROPERTY(EditAnywhere) FName Element;
	UPROPERTY(EditAnywhere) bool bCanBeGuarded = true;
	UPROPERTY(EditAnywhere) bool bCanBeParried = true;
	// Hit-stop tier (M1-16, document 02): a heavy swing or a
	// critical hit freezes longer than a light one. The hitbox
	// sets bIsHeavy from the move's AnimTag ("Heavy" convention,
	// as UAshCombatComponent::IsHeavyMove); a caller that starts
	// a critical attack sets bIsCritical. Both default false, so
	// a plain hit is light.
	UPROPERTY(EditAnywhere) bool bIsHeavy = false;
	UPROPERTY(EditAnywhere) bool bIsCritical = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAshHitResolved, const FAshHit&, Hit, float, DamageDealt);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAshStagger, float, StaggerDuration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAshDied);

UCLASS(ClassGroup=(Ashes), meta=(BlueprintSpawnableComponent))
class ASHESOFOLYMPUS_API UAshStatsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAshStatsComponent();

	// Set the maxima from UAshMath for the given stats and refill
	// everything. Calling again refills (a hearth rest, later).
	void InitializeFromStats(int32 Vitality, int32 Endurance, int32 Devotion, int32 Cunning);

	// Set the maxima directly and refill everything. The
	// 3-argument form leaves the owner with no poise pool
	// (MaxPoise 0); poise comes from the enemy row or, later,
	// from armour, so use the 4-argument form for those.
	void InitializeWithMaxima(int32 MaxHealth, int32 MaxStamina, int32 MaxFocus);
	void InitializeWithMaxima(int32 MaxHealth, int32 MaxStamina, int32 MaxFocus, int32 MaxPoise);

	float GetHealth() const { return Health; }
	int32 GetMaxHealth() const { return MaxHealth; }
	float GetStamina() const { return Stamina; }
	int32 GetMaxStamina() const { return MaxStamina; }
	float GetFocus() const { return Focus; }
	int32 GetMaxFocus() const { return MaxFocus; }
	float GetPoise() const { return Poise; }
	int32 GetMaxPoise() const { return MaxPoise; }
	bool IsStaggered() const { return bStaggered; }
	float GetStaggerRemaining() const { return StaggerRemaining; }

	// Bosses kneel for BossStaggerDuration instead of staggering
	// for NormalStaggerDuration when their poise breaks.
	void SetIsBoss(bool bNewIsBoss) { bIsBoss = bNewIsBoss; }
	bool IsBoss() const { return bIsBoss; }

	// Broadcast once when the pool reaches zero. Fires OnStagger
	// with the duration (NormalStaggerDuration, or
	// BossStaggerDuration for bosses). Hits during a stagger
	// keep the pool at zero but do not re-fire. Non-positive
	// amounts, and owners with no poise pool, do nothing and
	// do not restart the refill wait.
	void ApplyPoiseDamage(float Amount);

	// Fired once per break, with the stagger duration in seconds.
	UPROPERTY(BlueprintAssignable, Category = "Poise")
	FOnAshStagger OnStagger;
	bool IsDead() const { return Health <= 0.f; }

	// Fired once when health crosses to zero, and again for
	// each later death after a refill revives the owner. On
	// death the linked combat component also moves to Dead
	// (M1-21); the player listens here to drop its obols at
	// the death spot. Further damage at zero health does
	// not re-fire it.
	UPROPERTY(BlueprintAssignable, Category = "Death")
	FOnAshDied OnDied;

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

	// Fall damage (document 09): the UAshMath::FallDamage
	// fraction of max health for the distance fallen, taken
	// as direct health loss. Returns the damage dealt.
	float ApplyFallDamage(float FallDistanceM);

	// The one damage entry point. A dead target, a hit with a
	// non-positive attack value or multiplier, or a target
	// inside its dodge's invulnerable window (checked through
	// the linked combat component) does nothing. A hit the
	// guard blocks (linked combat component in Guard, guardable,
	// physical, inside the front arc) takes guarded damage
	// through UAshMath, costs stamina by the hit's poise
	// damage, takes no poise damage, and breaks the guard into
	// a 1.2 s stagger when the cost reaches or exceeds the
	// stamina pool. Else the UAshMath damage formula runs
	// (Defence and ElementalResistance below), poise takes
	// Hit.PoiseDamage, and OnHitResolved broadcasts once with
	// the hit and the damage dealt. A hit inside the defender's
	// parry window (linked combat component, parriable,
	// physical) is parried: no damage, no poise, no stamina,
	// no event, and the parry is consumed. Else the UAshMath
	// damage formula runs (Defence and ElementalResistance
	// below), poise takes Hit.PoiseDamage, and OnHitResolved
	// broadcasts once with the hit and the damage dealt.
	void ApplyHit(const FAshHit& Hit);

	// Link the combat component whose dodge invulnerability
	// and guard ApplyHit checks, and whose Guard state
	// IsGuarding reports. Usually set by
	// UAshCombatComponent::SetStatsComponent; may be null, in
	// which case hits always land (as before M1-09).
	void SetCombatComponent(UAshCombatComponent* InCombat) { CombatComponent = InCombat; }
	UAshCombatComponent* GetCombatComponent() const { return CombatComponent; }

	// Fired once per hit that lands, with the hit and the damage
	// it dealt. Sound, sparks, hit-stop and shake all listen to
	// this one event (M1-16); they never change the outcome.
	UPROPERTY(BlueprintAssignable, Category = "Hits")
	FOnAshHitResolved OnHitResolved;

	// Damage inputs for ApplyHit: flat defence (enemy row, later
	// armour) and elemental resistance as a fraction. Resistance
	// is clamped to 0..1.
	void SetDefence(int32 InDefence) { Defence = FMath::Max(0, InDefence); }
	int32 GetDefence() const { return Defence; }
	void SetElementalResistance(float InResistance) { ElementalResistance = FMath::Clamp(InResistance, 0.f, 1.f); }
	float GetElementalResistance() const { return ElementalResistance; }

	// Add health or focus, clamped at the maximum. Negative
	// amounts do nothing.
	void RestoreHealth(float Amount);
	void RestoreFocus(float Amount);

	// Refill health, stamina, focus and poise to their maxima
	// and clear any stagger. Unlike InitializeWithMaxima this
	// keeps the maxima (and the boss flag); a hearth rest
	// (M1-20) uses it, and respawning an enemy uses it too.
	// A dead owner is revived by the refill.
	void RefillAll();

	// While guarding, stamina regens at GuardingStaminaRegenRate
	// instead of StaminaRegenRate. Guards when SetGuarding(true)
	// was called, or when a linked combat component is in
	// Guard. Sprinting in combat drains stamina instead of
	// regening; sprinting outside combat is not a drain, so
	// callers only set this while in combat.
	void SetGuarding(bool bNewGuarding) { bGuarding = bNewGuarding; }
	bool IsGuarding() const;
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

	UPROPERTY(EditAnywhere, Category = "Poise")
	float PoiseRefillDelay = 6.f;      // seconds without a hit before refill

	UPROPERTY(EditAnywhere, Category = "Poise")
	float NormalStaggerDuration = 1.0f; // seconds, normal enemies

	UPROPERTY(EditAnywhere, Category = "Poise")
	float BossStaggerDuration = 3.0f;   // seconds, bosses kneel

private:
	int32 MaxHealth = 0;
	int32 MaxStamina = 0;
	int32 MaxFocus = 0;
	int32 MaxPoise = 0;
	float Health = 0.f;
	float Stamina = 0.f;
	float Focus = 0.f;
	float Poise = 0.f;
	float TimeSinceStaminaUse = 0.f;
	float TimeSincePoiseHit = 0.f;
	float StaggerRemaining = 0.f;
	bool bGuarding = false;
	bool bSprintingInCombat = false;
	bool bIsBoss = false;
	bool bStaggered = false;
	UAshCombatComponent* CombatComponent = nullptr;
	int32 Defence = 0;
	float ElementalResistance = 0.f;
};
