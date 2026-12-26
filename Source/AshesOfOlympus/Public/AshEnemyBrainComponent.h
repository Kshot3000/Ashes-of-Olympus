#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AshAttackPicker.h"
#include "AshDataSubsystem.h"
#include "AshEnemyBrainComponent.generated.h"

class UAshCombatComponent;

// Shared cap on how many enemies may attack at once.
//
// Document 02: "At most two enemies attack at a time; the
// rest circle." Enemies share one gate instance; each enemy
// acquires a slot under its InstanceId before it starts an
// attack and releases it when its combat leaves Attack.
// Runs with graphics off: no world queries, no rendering.
UCLASS()
class ASHESOFOLYMPUS_API UAshEnemyAttackGate : public UObject
{
	GENERATED_BODY()

public:
	// How many enemies may attack at once. Document 02
	// says two; kept editable so a level can tune it.
	UPROPERTY(EditAnywhere, Category = "Ash|Enemy")
	int32 MaxAttackers = 2;

	// Takes a slot for OwnerId. False when OwnerId is empty,
	// already attacking, or the gate is full.
	bool TryAcquire(FName OwnerId);

	// Frees OwnerId's slot. Releasing an owner that holds
	// nothing is a no-op.
	void Release(FName OwnerId);

	bool IsAttacking(FName OwnerId) const;
	int32 AttackingCount() const { return Attackers.Num(); }

	// Frees every slot.
	void Reset();

private:
	TSet<FName> Attackers;
};

// Decides when an enemy attacks, and with which move.
//
// The brain holds no numbers of its own: enemy stats come
// from Data/enemies.csv (via SetEnemyRow) and moves from
// Data/moves.csv (via SetMoves). It picks with
// UAshAttackPicker, then starts the attack on the owner's
// UAshCombatComponent. Movement, sensing and hitbox
// wiring are later work; a refused attack leaves the
// enemy Idle, which is where circling will attach.
//
// Runs with graphics off: TryAttack takes a plain
// FAshAttackSituation, so tests drive it directly.
UCLASS()
class ASHESOFOLYMPUS_API UAshEnemyBrainComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAshEnemyBrainComponent();

	// The combat component attacks are started on. The
	// enemy character wires this up in its constructor.
	void SetCombatComponent(UAshCombatComponent* InCombatComponent);

	// Records the enemy's Data/enemies.csv row: Id, hit
	// damage and obols. Stats and the grey-shape capsule
	// are applied by AAshEnemyCharacter::ConfigureFromRow.
	void SetEnemyRow(const FAshEnemyRow& Row);

	// The moves this enemy may pick from (Data/moves.csv).
	void SetMoves(const TArray<FAshMoveRow>& InMoves);
	const TArray<FAshMoveRow>& GetMoves() const { return Moves; }

	// Unique identity for gate slots. Several enemies can
	// share one EnemyId (three Shore Husks), so the gate
	// keys on this, not on the row Id.
	void SetInstanceId(FName InInstanceId) { InstanceId = InInstanceId; }
	FName GetInstanceId() const { return InstanceId; }

	// Seeds the picker's random draw. Tests set this for
	// deterministic picks; levels leave the default.
	void SetRandomSeed(int32 Seed) { RandomStream.Initialize(Seed); }

	FName GetEnemyId() const { return EnemyId; }
	int32 GetHitDamage() const { return HitDamage; }
	int32 GetObols() const { return Obols; }

	FName GetLastMoveId() const { return LastMoveId; }
	FName GetPreviousMoveId() const { return PreviousMoveId; }
	float GetCooldownRemaining(FName MoveId) const;

	bool IsHoldingAttackSlot() const { return bHoldingSlot; }

	// Tries to start an attack at Situation. Refused (no
	// state change) when there is no combat component, the
	// enemy is not Idle, no move is eligible, the gate is
	// full, or the combat component rejects the move.
	// A null Gate means uncapped. On success the enemy is
	// in Attack, holds a gate slot (if a gate was given),
	// and the picked move is on cooldown.
	bool TryAttack(const FAshAttackSituation& Situation, UAshEnemyAttackGate* Gate);

	// Ticks cooldowns and releases the gate slot once the
	// combat component has left Attack. Call from Tick or
	// directly, as the other Ash components do.
	void Advance(float DeltaSeconds);

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

private:
	FName GateKey() const;

	UPROPERTY(EditAnywhere, Category = "Ash|Enemy")
	FName EnemyId;

	UPROPERTY(EditAnywhere, Category = "Ash|Enemy")
	FName InstanceId;

	UPROPERTY()
	int32 HitDamage = 0;

	UPROPERTY()
	int32 Obols = 0;

	UAshCombatComponent* CombatComponent = nullptr;
	TArray<FAshMoveRow> Moves;
	TMap<FName, float> CooldownRemaining;
	FName LastMoveId;
	FName PreviousMoveId;
	FRandomStream RandomStream;
	UAshEnemyAttackGate* HeldGate = nullptr;
	bool bHoldingSlot = false;
};
