#include "AshHearth.h"
#include "AshCombatComponent.h"
#include "AshEnemyCharacter.h"
#include "AshKylixComponent.h"
#include "AshStatsComponent.h"

AAshHearth::AAshHearth()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AAshHearth::BeginPlay()
{
	Super::BeginPlay();
	// An editor-placed hearth wakes at its own position
	// unless a script set the respawn point explicitly.
	if (!bHasRespawnLocation)
	{
		SetRespawnLocation(GetActorLocation(), GetActorRotation());
	}
}

void AAshHearth::SetRespawnLocation(const FVector& InLocation, const FRotator& InRotation)
{
	RespawnLocation = InLocation;
	RespawnRotation = InRotation;
	bHasRespawnLocation = true;
}

bool AAshHearth::RegisterEnemy(AAshEnemyCharacter* Enemy)
{
	if (Enemy == nullptr || IsRegistered(Enemy))
	{
		return false;
	}
	RegisteredEnemies.Add(Enemy);
	return true;
}

bool AAshHearth::UnregisterEnemy(AAshEnemyCharacter* Enemy)
{
	if (Enemy == nullptr)
	{
		return false;
	}
	const int32 Index = RegisteredEnemies.Find(Enemy);
	if (Index == INDEX_NONE)
	{
		return false;
	}
	RegisteredEnemies.RemoveAt(Index);
	return true;
}

bool AAshHearth::IsRegistered(AAshEnemyCharacter* Enemy) const
{
	return Enemy != nullptr && RegisteredEnemies.Contains(Enemy);
}

int32 AAshHearth::RespawnEnemies()
{
	int32 Respawned = 0;
	// Prune dead entries first so they are not counted or
	// revived; TWeakObjectPtr keeps this safe in a world.
	for (int32 I = RegisteredEnemies.Num() - 1; I >= 0; --I)
	{
		if (!RegisteredEnemies[I].IsValid())
		{
			RegisteredEnemies.RemoveAt(I);
		}
	}
	for (const TWeakObjectPtr<AAshEnemyCharacter>& Entry : RegisteredEnemies)
	{
		AAshEnemyCharacter* Enemy = Entry.Get();
		if (Enemy == nullptr)
		{
			continue;
		}
		UAshStatsComponent* Stats = Enemy->GetAshStatsComponent();
		// Bosses never reset (document 02). A boss flag on
		// either component marks the enemy as one.
		if (Stats != nullptr && Stats->IsBoss())
		{
			continue;
		}
		UAshCombatComponent* Combat = Enemy->GetAshCombatComponent();
		if (Combat != nullptr && Combat->IsBoss())
		{
			continue;
		}
		if (Stats != nullptr)
		{
			Stats->RefillAll();
		}
		if (Combat != nullptr)
		{
			Combat->ResetToIdle();
		}
		++Respawned;
	}
	return Respawned;
}

bool AAshHearth::Rest(UAshStatsComponent* PlayerStats)
{
	return Rest(PlayerStats, nullptr);
}

bool AAshHearth::Rest(UAshStatsComponent* PlayerStats, UAshKylixComponent* PlayerKylix)
{
	if (PlayerStats == nullptr || PlayerStats->IsDead())
	{
		return false;
	}
	PlayerStats->RefillAll();
	if (PlayerKylix != nullptr)
	{
		PlayerKylix->RefillSips();
	}
	if (UAshCombatComponent* PlayerCombat = PlayerStats->GetCombatComponent())
	{
		PlayerCombat->ResetToIdle();
	}
	if (!bHasRespawnLocation)
	{
		SetRespawnLocation(GetActorLocation(), GetActorRotation());
	}
	bHasBeenRested = true;
	const int32 Respawned = RespawnEnemies();
	OnRested.Broadcast(HearthId, Respawned);
	return true;
}
