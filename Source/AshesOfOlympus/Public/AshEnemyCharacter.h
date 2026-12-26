#pragma once

#include "CoreMinimal.h"
#include "AshCharacterBase.h"
#include "AshEnemyCharacter.generated.h"

class UAshEnemySensesComponent;

// The enemy base (document 05): AAshCharacterBase's stats,
// combat and hit feedback, plus the senses, home and giving-up
// rules of UAshEnemySensesComponent. Grey shapes, movement and
// attack scoring are later tasks (M1-19, M1-18); this class
// only joins what exists.
UCLASS()
class ASHESOFOLYMPUS_API AAshEnemyCharacter : public AAshCharacterBase
{
	GENERATED_BODY()

public:
	AAshEnemyCharacter();

	UAshEnemySensesComponent* GetAshEnemySensesComponent() const { return SensesComponent; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ashes")
	TObjectPtr<UAshEnemySensesComponent> SensesComponent;
};
