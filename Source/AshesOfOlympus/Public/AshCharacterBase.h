#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AshCharacterBase.generated.h"

class UAshCombatComponent;
class UAshStatsComponent;

// Joining point for every character (document 05): an ACharacter with
// the stats and combat components wired together, so health, stamina,
// poise and the action state machine travel with the actor. The player
// adds input and camera; enemies add AI later. The capsule is 1.8 m
// tall (document 03: "The player is 1.8 m tall"), 42 cm radius.
UCLASS(Abstract, Blueprintable)
class ASHESOFOLYMPUS_API AAshCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	AAshCharacterBase();

	UAshStatsComponent* GetAshStatsComponent() const { return StatsComponent; }
	UAshCombatComponent* GetAshCombatComponent() const { return CombatComponent; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ashes")
	TObjectPtr<UAshStatsComponent> StatsComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ashes")
	TObjectPtr<UAshCombatComponent> CombatComponent;
};
