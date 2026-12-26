#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AshDataSubsystem.h"
#include "AshMath.h"
// FAshHit (defined here) is a parameter of the OnParrySucceeded
// dynamic delegate below, so it must be complete before the
// delegate is declared. AshStatsComponent.h only forward-
// declares this class, so there is no cycle.
#include "AshStatsComponent.h"
#include "AshCombatComponent.generated.h"

// The action state machine from document 05: Idle, Attack,
// Dodge, Guard, Parry, Stagger, Drink, Dead. M1-06 built the
// states and the allowed changes between them. M1-07 adds attack
// timing on top: an attack runs from a FAshMoveRow, through
// wind-up, active and recovery, and may cancel into a next
// attack or a dodge after its cancel point. M1-09 adds dodge
// timing, cost and invulnerability on top: a dodge runs for the
// load class's total length and is invulnerable inside its
// window. M1-10 guard and M1-11 parry add their own rules on
// top, through TryTransitionTo, which stays the one place a
// state changes.
//
// The allowed set is deliberately the smallest one document 02
// supports, so every later gate has something to build on:
//   - Idle enters every other state.
//   - An action that finishes returns to Idle.
//   - An attack may cancel into a dodge or a next attack
//     (document 02: "After the cancel point, a buffered dodge
//     or next attack may start") -- Attack is the only state
//     that may re-enter itself, for a chain.
//   - Any state except Dead can be interrupted by Stagger
//     (poise break or a hit that staggers) or by Dead.
// Every other cross-action change is refused. A refused
// attempt changes nothing and fires no event. Dead is
// terminal: nothing leaves it through TryTransitionTo.
//
// IsTransitionAllowed is the pure pair table, with no engine
// state, so tests can check all 64 pairs without mutating
// anything. TryTransitionTo applies it and broadcasts
// OnStateChanged once per successful change.
//
// Attack timing (M1-07): Advance(DeltaSeconds) is the whole
// time-driven update, and Tick just forwards to it, so combat
// runs with graphics off and tests drive simulated time. Every
// move time is scaled by the weapon time multiplier (default
// 1.0; Data/weapons.csv TimeMult), wind-up, active, recovery
// and the cancel point together. A press before the cancel
// point is buffered for InputBufferDuration (0.35 s, document
// 02) measured from the press: a press exactly that long
// before the cancel point is still live when it arrives, a
// press any earlier has expired. A buffered attack is checked
// for stamina again when it fires; if the pool cannot cover
// it, the buffer is consumed and the current attack runs on.
// The latest buffered input wins. When a stats component is
// linked, starting an attack spends the move's StaminaCost;
// without one, timing still runs. The light chain is
// SwordLight1 -> SwordLight2 -> SwordLight3 -> SwordLight1;
// starting a light after a non-light move, or breaking a light
// into a heavy, starts fresh. Facing during wind-up (document
// 02) is a character concern and is not modelled here.
//
// Dodge timing (M1-09): the load class (SetEquipLoad, default
// Light) picks the document 02 row through UAshMath, and
// starting a dodge spends its stamina cost on the linked stats
// component, re-checked when a buffered dodge fires. Entering
// Dodge through TryTransitionTo starts the timing without a
// cost; TryDodge is the gated entry. Advance runs the dodge
// down to Idle, and IsInvulnerable reports the window (inclusive
// at both ends). Stats components linked through
// SetStatsComponent check IsInvulnerable in ApplyHit.
//
// Guard (M1-10): TryGuard enters Guard from Idle. A hit is
// blocked only when it is guardable, physical, and comes from
// the front 120-degree arc (IsInGuardArc, inclusive at +/-60
// degrees from the facing set by SetFacing). UAshStatsComponent
// applies the guard in ApplyHit, through UAshMath: damage is
// reduced by GuardProtection, stamina is lost by the hit's
// poise damage through GuardStaminaCost, and a hit whose cost
// reaches or exceeds the stamina pool drains it to zero and
// calls BreakGuard, staggering for GuardBreakStaggerDuration
// (1.2 s, document 02). The guard values default to the
// Wicker Pelta row in Data/shields.csv until equipment reports
// a shield (M2-G05).
//
// Parry (M1-11): TryParry enters Parry from Idle, and the
// active window is 0.08-0.24 s (inclusive), the Turning Hand
// form row in Data/forms.csv, whose total length is
// ParryTotalDuration (0.74 s). Inside the window a physical,
// parriable hit is parried by UAshStatsComponent::ApplyHit: no
// damage, no poise, no stamina, and the parry is consumed.
// The attacker is staggered for ParryStaggerDuration (2.5 s,
// document 02) and open to a critical hit; bosses need three
// parries. Critical hits fold UAshMath::CriticalMultiplier()
// (3.0) into the move's DamageMult through
// GetEffectiveHitMultiplier and make the attacker invulnerable
// for the attack, while backstabs fold
// UAshMath::BackstabMultiplier() (2.5) after
// UAshMath::IsBackstab's 1.5 m / 45-degree / unaware check.
class UAshStatsComponent;
struct FAshHit;

UENUM(BlueprintType)
enum class EAshCombatState : uint8
{
	Idle,
	Attack,
	Dodge,
	Guard,
	Parry,
	Stagger,
	Drink,
	Dead
};

UENUM(BlueprintType)
enum class EAshAttackPhase : uint8
{
	None,
	WindUp,
	Active,
	Recovery
};

UENUM(BlueprintType)
enum class EAshBufferedInput : uint8
{
	None,
	Attack,
	Dodge
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAshCombatStateChanged, EAshCombatState, PreviousState, EAshCombatState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAshAttackPhaseChanged, EAshAttackPhase, PreviousPhase, EAshAttackPhase, NewPhase, FName, MoveId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAshParrySucceeded, const FAshHit&, Hit);

UCLASS(ClassGroup=(Ashes), meta=(BlueprintSpawnableComponent))
class ASHESOFOLYMPUS_API UAshCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAshCombatComponent();

	// Pure pair table: is From -> To allowed? See the header
	// comment for the rules. The 64-pair test checks this
	// against TryTransitionTo.
	static bool IsTransitionAllowed(EAshCombatState From, EAshCombatState To);

	// Move to NewState if the pair is allowed. On success the
	// state changes and OnStateChanged broadcasts once with
	// the previous and new states. On refusal nothing changes
	// and no event fires. Entering or leaving Attack clears
	// any current attack, so a direct TryTransitionTo(Attack)
	// enters Attack with no move; use TryStartAttack to run
	// a move.
	bool TryTransitionTo(EAshCombatState NewState);

	EAshCombatState GetState() const { return State; }

	// Force the state back to Idle, clearing every current
	// attack, dodge, parry, stagger timer, buffered input and
	// the open-to-critical flag. Unlike TryTransitionTo this
	// leaves Dead too, so a hearth rest (M1-20) and a respawn
	// can use it; combat rules never call it. Fires
	// OnStateChanged once, and only when the state changed.
	void ResetToIdle();

	// Fired once per successful transition, with the previous
	// and new states.
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnAshCombatStateChanged OnStateChanged;

	// Start Move from Idle, or chain into it from an attack
	// that has reached its cancel point. A press during an
	// attack before the cancel point is buffered instead and
	// returns false; a press from any other state, a malformed
	// move, an invalid chain step, or a stamina cost the
	// linked stats component cannot cover is refused and
	// changes nothing. A successful start spends the move's
	// StaminaCost on the linked stats component, if any.
	bool TryStartAttack(const FAshMoveRow& Move);

	// Dodge from Idle or Guard, or cancel into it from an
	// attack that has reached its cancel point. Before the
	// cancel point the dodge is buffered and this returns
	// false. A dodge whose stamina cost the linked stats
	// component cannot cover is refused and changes nothing;
	// the cost is re-checked when a buffered dodge fires.
	bool TryDodge();

	// The load class the next dodge uses, from the equip-load
	// ratio through UAshMath. Default Light until equipment
	// reports a load (M2-G03).
	void SetEquipLoad(float EquipLoad, float MaxEquipLoad);
	UAshMath::EAshLoadClass GetDodgeLoadClass() const { return DodgeLoadClass; }

	// Dodge timing of the dodge in progress, 0 with no dodge.
	// IsInvulnerable is true only inside the dodge's window,
	// inclusive at both ends.
	float GetDodgeElapsed() const { return DodgeElapsed; }
	float GetDodgeTotalDuration() const { return bHasCurrentDodge ? CurrentDodgeParams.TotalDuration : 0.f; }
	float GetDodgeDistance() const { return bHasCurrentDodge ? CurrentDodgeParams.Distance : 0.f; }
	bool IsInvulnerable() const;

	// Guard from Idle. Refused from every other state (the
	// transition table only lets Idle enter Guard) and changes
	// nothing when refused.
	bool TryGuard();

	// Release a guard: Guard back to Idle. Refused from every
	// other state, so it cannot end an attack or a dodge.
	bool TryReleaseGuard();

	bool IsGuarding() const { return State == EAshCombatState::Guard; }

	// Enters the Drink state from Idle only. The Kylix owns the
	// sip timing and leaves Drink when the sip ends or is hit.
	bool TryDrink();
	bool IsDrinking() const { return State == EAshCombatState::Drink; }

	// The shield values a guarded hit uses (see the header
	// comment). Protection is clamped to 0..1, strength to
	// >= 0. Defaults are the Wicker Pelta row in
	// Data/shields.csv until equipment reports a shield.
	void SetGuardStats(float InGuardProtection, float InGuardStrength);
	float GetGuardProtection() const { return GuardProtection; }
	float GetGuardStrength() const { return GuardStrength; }

	// Facing for the guard arc, normalized. A zero vector is
	// ignored, keeping the current facing.
	void SetFacing(const FVector& InFacing);
	FVector GetFacing() const { return Facing; }

	// True when Hit is blocked by the current guard: guarding,
	// guardable, physical, and inside the front arc. This is
	// the check UAshStatsComponent::ApplyHit runs.
	bool IsHitBlocked(const FAshHit& Hit) const;

	// Pure front-arc test: HitDirection is the direction of
	// travel (attacker to defender); the hit is guarded when
	// the attacker's bearing (-HitDirection) lies within 60
	// degrees of Facing, inclusive. Zero vectors block nothing.
	static bool IsInGuardArc(const FVector& Facing, const FVector& HitDirection);

	// Break a guard: Guard to Stagger for
	// GuardBreakStaggerDuration. No-op outside Guard. The
	// caller (UAshStatsComponent::ApplyHit) has already
	// drained the stamina; Advance counts the stagger down to
	// Idle. A plain TryTransitionTo(Stagger) has no timer.
	void BreakGuard();
	float GetGuardBreakStaggerRemaining() const { return GuardBreakStaggerRemaining; }

	// Parry from Idle. Refused from every other state (the
	// transition table only lets Idle enter Parry) and changes
	// nothing when refused. Costs no stamina (document 02
	// gives the window, not a cost).
	bool TryParry();

	bool IsParrying() const { return State == EAshCombatState::Parry; }

	// Parry timing of the parry in progress, 0 with no parry.
	// IsParryActive is true only inside the window
	// [ParryActiveFrom, ParryActiveTo], inclusive at both ends.
	float GetParryElapsed() const;
	float GetParryActiveFrom() const { return ParryActiveFrom; }
	float GetParryActiveTo() const { return ParryActiveTo; }
	float GetParryTotalDuration() const { return ParryTotalDuration; }
	float GetParryStaggerDuration() const { return ParryStaggerDuration; }
	bool IsParryActive() const;

	// Fired once per parried hit, after the parry is consumed
	// and the state returns to Idle.
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnAshParrySucceeded OnParrySucceeded;

	// Record a parry success on the defender: consume the parry
	// (Parry back to Idle) and fire OnParrySucceeded once.
	// Called by UAshStatsComponent::ApplyHit; no-op outside
	// Parry or outside the active window.
	void HandleParrySuccess(const FAshHit& Hit);

	// Stagger this component as the attacker of a parried hit:
	// Stagger for ParryStaggerDuration and open to a critical
	// hit. Bosses take three parries: the first two do not
	// stagger, and the count resets on the staggering third.
	void StaggerFromParry();
	float GetParryStaggerRemaining() const { return ParryStaggerRemaining; }
	int32 GetParryHitsTaken() const { return ParryHitsTaken; }
	void SetIsBoss(bool bInIsBoss);
	bool IsBoss() const { return bIsBoss; }

	// Open to a critical hit: set by a parry stagger and by a
	// poise break (UAshStatsComponent), cleared when the
	// stagger ends or when a critical hit consumes it.
	bool IsOpenToCritical() const { return bOpenToCritical; }
	bool ConsumeOpenToCritical();
	void SetOpenToCritical(bool bOpen);
	void ClearOpenToCritical() { bOpenToCritical = false; }

	// Critical hit: start Move only when TargetCombat is open
	// to a critical hit. On success the opening is consumed,
	// the attack runs, IsInCriticalAttack reports it, the
	// attacker is invulnerable for the attack, and
	// GetEffectiveHitMultiplier folds in
	// UAshMath::CriticalMultiplier() (3.0).
	bool TryCriticalHit(const FAshMoveRow& Move, UAshCombatComponent* TargetCombat);
	bool IsInCriticalAttack() const { return State == EAshCombatState::Attack && CriticalAttackRemaining > 0.f; }

	// Backstab: start Move only when UAshMath::IsBackstab
	// accepts the range, angle and awareness. On success
	// GetEffectiveHitMultiplier folds in
	// UAshMath::BackstabMultiplier() (2.5). Unlike a critical
	// hit, a backstab grants no invulnerability.
	bool TryBackstab(const FAshMoveRow& Move, float DistanceM, float AngleBehindDegrees, bool bTargetAware);
	bool IsCurrentAttackBackstab() const { return State == EAshCombatState::Attack && BackstabAttackRemaining > 0.f; }

	// Answering Blow (document 09): after a blocked hit that does
	// not break the guard, UAshStatsComponent calls
	// RecordBlockedHit, opening a 0.4 second window. A heavy move
	// started in Guard or Idle inside the window runs with the
	// UAshMath::GetAnsweringBlowParams wind-up, damage, poise
	// and cost, keeping the heavy's active and recovery. A
	// refusal spends nothing and keeps the window; a start
	// consumes it. IsCurrentAnsweringBlow reports the running
	// blow, whose values live on the current move.
	static bool IsHeavyMove(const FAshMoveRow& Move);
	bool TryAnsweringBlow(const FAshMoveRow& Move);
	bool IsAnsweringBlowWindowOpen() const { return bAnsweringBlowWindowArmed; }
	float GetAnsweringBlowTimeRemaining() const;
	bool IsCurrentAnsweringBlow() const { return State == EAshCombatState::Attack && AnsweringBlowAttackRemaining > 0.f; }
	// Arms the Answering Blow window. Called by
	// UAshStatsComponent::ApplyHit only for a guarded hit that
	// does not break the guard; a second block refreshes it.
	void RecordBlockedHit();

	// The DamageMult a hit built from Move carries right now:
	// the move's own, folded by 3.0 during a critical attack
	// or 2.5 during a backstab, else unchanged. Callers fold
	// the multiplier into FAshHit before ApplyHit.
	float GetEffectiveHitMultiplier(const FAshMoveRow& Move) const;

	// Pure light-chain rule: two SwordLight moves chain only
	// in 1 -> 2 -> 3 -> 1 order; any other pairing (a light
	// after a non-light move, a light into a heavy, or two
	// non-light moves) starts fresh and is allowed.
	static bool IsValidChainNext(const FAshMoveRow& Current, const FAshMoveRow& Next);

	// Advance attack and dodge timing by simulated DeltaSeconds.
	// Non-positive time is a no-op. In any state but Attack
	// (with a current move) and Dodge (with a current dodge)
	// nothing happens. Reaching the total duration returns to
	// Idle; reaching an attack's cancel point fires a live
	// buffered input.
	void Advance(float DeltaSeconds);

	// Link the stats component whose stamina attacks and dodges
	// spend from, and wire the reverse link so ApplyHit can
	// check this component's invulnerability. May be null:
	// timing then runs on cost-free starts.
	void SetStatsComponent(UAshStatsComponent* InStats);
	UAshStatsComponent* GetStatsComponent() const { return StatsComponent; }

	// Scale every move time (wind-up, active, recovery and
	// cancel point) by this factor, from Data/weapons.csv
	// TimeMult. Non-positive values are ignored.
	void SetTimeMultiplier(float InMultiplier);
	float GetTimeMultiplier() const { return TimeMultiplier; }

	bool HasCurrentMove() const { return bHasCurrentMove; }
	bool GetCurrentMove(FAshMoveRow& OutMove) const;
	EAshAttackPhase GetCurrentPhase() const { return CurrentPhase; }
	float GetAttackElapsed() const { return AttackElapsed; }
	// Effective (time-multiplier-scaled) durations, 0 with no
	// current move.
	float GetAttackTotalDuration() const;
	float GetCancelAt() const;
	bool IsInActiveTime() const { return CurrentPhase == EAshAttackPhase::Active; }
	bool IsCancelable() const;

	bool HasBufferedInput() const { return BufferedInput != EAshBufferedInput::None; }
	EAshBufferedInput GetBufferedInput() const { return BufferedInput; }
	// Time left on the buffer, 0 when none is buffered.
	float GetBufferedTimeRemaining() const;

	// Fired once per phase change of the current attack,
	// including None -> first phase on start and -> None on
	// finish. Interruption by TryTransitionTo clears the
	// attack without a phase event.
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnAshAttackPhaseChanged OnAttackPhaseChanged;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float InputBufferDuration = 0.35f; // seconds, document 02

	UPROPERTY(EditAnywhere, Category = "Combat")
	float GuardBreakStaggerDuration = 1.2f; // seconds, document 02

	// Parry window and lengths, seconds. The window and total
	// are the Turning Hand form row in Data/forms.csv
	// (wind-up 0.08, active 0.16, recovery 0.50); the attacker
	// stagger is document 02.
	UPROPERTY(EditAnywhere, Category = "Combat")
	float ParryActiveFrom = 0.08f;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float ParryActiveTo = 0.24f;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float ParryTotalDuration = 0.74f;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float ParryStaggerDuration = 2.5f;

protected:
	void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	static constexpr float AttackEpsilon = 1e-4f;

	// Counts a guard-break stagger down to Idle. Returns true
	// when the stagger was armed (handled, whether or not it
	// finished), false when there is no armed stagger.
	bool AdvanceGuardBreakStagger(float DeltaSeconds);

	// Counts a parry stagger down to Idle, clearing the
	// open-to-critical flag on expiry. Returns true when a
	// parry stagger was armed.
	bool AdvanceParryStagger(float DeltaSeconds);

	// Counts a parry in progress down to Idle. Returns true
	// while Parry is the current state.
	bool AdvanceParry(float DeltaSeconds);

	// Counts critical and backstab attack timers down while
	// an attack runs, and clears them when it does not. Also
	// counts the Answering Blow window down (it runs in Guard
	// and Idle too), so this pass must stay in the Advance
	// handler chain. Never consumes the Advance tick.
	bool AdvanceCounterAttackTimers(float DeltaSeconds);

	// Counts the Answering Blow window down and closes it once
	// it passes the document 09 duration, inclusive at the edge.
	// Called from AdvanceCounterAttackTimers.
	void AdvanceAnsweringBlowWindow(float DeltaSeconds);

	bool IsMoveWellFormed(const FAshMoveRow& Move) const;
	bool StartAttackInternal(const FAshMoveRow& Move);
	bool StartDodgeInternal();
	EAshAttackPhase ComputePhase(float Elapsed, const FAshMoveRow& Move) const;
	float Scaled(float RawTime) const { return RawTime * TimeMultiplier; }
	void ClearAttackState();
	void ClearDodgeState();
	void ClearBufferedInput();

	EAshCombatState State = EAshCombatState::Idle;
	UAshStatsComponent* StatsComponent = nullptr;
	float TimeMultiplier = 1.f;

	float GuardProtection = 0.65f; // Wicker Pelta, Data/shields.csv
	float GuardStrength = 0.80f;   // Wicker Pelta, Data/shields.csv
	FVector Facing = FVector::ForwardVector;
	float GuardBreakStaggerRemaining = 0.f;

	// Parry timing: bHasCurrentParry marks a parry started
	// through TryParry or a direct TryTransitionTo(Parry).
	bool bHasCurrentParry = false;
	float ParryElapsed = 0.f;
	// Parry stagger on the attacker (StaggerFromParry).
	float ParryStaggerRemaining = 0.f;
	int32 ParryHitsTaken = 0;
	bool bIsBoss = false;
	bool bOpenToCritical = false;
	// Time left in the current critical / backstab attack.
	// The critical timer also drives IsInvulnerable.
	float CriticalAttackRemaining = 0.f;
	float BackstabAttackRemaining = 0.f;
	// Answering Blow: time since the last funded blocked hit,
	// and time left in the current Answering Blow attack.
	bool bAnsweringBlowWindowArmed = false;
	float AnsweringBlowElapsed = 0.f;
	float AnsweringBlowAttackRemaining = 0.f;

	UAshMath::EAshLoadClass DodgeLoadClass = UAshMath::EAshLoadClass::Light;
	UAshMath::FDodgeParams CurrentDodgeParams{};
	bool bHasCurrentDodge = false;
	float DodgeElapsed = 0.f;

	FAshMoveRow CurrentMove;
	bool bHasCurrentMove = false;
	float AttackElapsed = 0.f;
	EAshAttackPhase CurrentPhase = EAshAttackPhase::None;

	EAshBufferedInput BufferedInput = EAshBufferedInput::None;
	FAshMoveRow BufferedMove;
	// AttackElapsed at which the buffer expires, inclusive.
	float BufferedExpiresAt = 0.f;
};
