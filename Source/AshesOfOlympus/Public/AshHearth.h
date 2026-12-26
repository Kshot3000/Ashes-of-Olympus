#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AshHearth.generated.h"

class AAshEnemyCharacter;
class UAshStatsComponent;
class UAshKylixComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAshRested, FName, HearthId, int32, EnemiesRespawned);

// A hearth (document 05): rest, set the respawn point and
// reset enemies. Rest() refills the resting player's health,
// stamina, focus and poise through UAshStatsComponent::
// RefillAll and returns their combat component to Idle,
// then makes this hearth the respawn point and respawns
// every registered ordinary enemy. A dead player cannot
// rest, and a refused rest changes nothing. Bosses never
// respawn (document 02: "Bosses ... never reset"); enemy
// senses and brain cooldowns are not reset here -- they
// belong to later tasks (enemy movement, M2-G12). Level-ups
// are M2-05, and which hearth
// is current across hearths belongs to the save system
// (M2-02); this hearth records only that it was rested.
// Runs with graphics off: enemies are registered, not
// found by a world query.
UCLASS()
class ASHESOFOLYMPUS_API AAshHearth : public AActor
{
	GENERATED_BODY()

public:
	AAshHearth();

	// The respawn point this hearth offers. Set explicitly
	// for tests and level scripts; BeginPlay syncs it from
	// the actor transform when it was never set.
	void SetRespawnLocation(const FVector& InLocation, const FRotator& InRotation);
	FVector GetRespawnLocation() const { return RespawnLocation; }
	FRotator GetRespawnRotation() const { return RespawnRotation; }
	bool HasRespawnLocation() const { return bHasRespawnLocation; }

	// True once Rest() has succeeded at this hearth.
	bool HasBeenRested() const { return bHasBeenRested; }
	bool IsRespawnPoint() const { return bHasBeenRested; }

	// Register an enemy for respawning. Duplicates and null
	// are refused.
	bool RegisterEnemy(AAshEnemyCharacter* Enemy);
	bool UnregisterEnemy(AAshEnemyCharacter* Enemy);
	bool IsRegistered(AAshEnemyCharacter* Enemy) const;
	int32 RegisteredEnemyCount() const { return RegisteredEnemies.Num(); }

	// Refill every registered ordinary enemy (not a boss)
	// and reset its combat to Idle. Returns how many were
	// respawned; dead entries are pruned and not counted.
	int32 RespawnEnemies();

	// Rest PlayerStats at this hearth: refill, combat reset,
	// respawn point, enemy respawn, then OnRested. Refused
	// (no change, no event) when the player is null or dead.
	bool Rest(UAshStatsComponent* PlayerStats);
	// As above, plus a full Kylix when one is passed
	// (document 02: leave a hearth with a full flask). A
	// nullptr Kylix behaves like the single-argument Rest.
	bool Rest(UAshStatsComponent* PlayerStats, UAshKylixComponent* PlayerKylix);

	// Fired once per successful rest, with this hearth's id
	// and how many enemies were respawned.
	UPROPERTY(BlueprintAssignable, Category = "Ash|Hearth")
	FOnAshRested OnRested;

	UPROPERTY(EditAnywhere, Category = "Ash|Hearth")
	FName HearthId;

protected:
	void BeginPlay() override;

private:
	TArray<TWeakObjectPtr<AAshEnemyCharacter>> RegisteredEnemies;
	FVector RespawnLocation = FVector::ZeroVector;
	FRotator RespawnRotation = FRotator::ZeroRotator;
	bool bHasRespawnLocation = false;
	bool bHasBeenRested = false;
};
