#pragma once

#include "CoreMinimal.h"
#include "AshCharacterBase.h"
#include "AshDataSubsystem.h"
#include "AshEnemyCharacter.generated.h"

class UAshEnemyBrainComponent;
class UAshEnemySensesComponent;

// Grey-shape enemy: a capsule with the shared Ash
// character systems, plus senses and a brain. The two
// M1-19 types are set by ConfigureFromRow from
// Data/enemies.csv; the capsule shape is the only grey-
// box difference between them until art arrives.
UCLASS()
class ASHESOFOLYMPUS_API AAshEnemyCharacter : public AAshCharacterBase
{
	GENERATED_BODY()

public:
	AAshEnemyCharacter();

	// Applies an enemies.csv row: stats and defence, the
	// brain's hit damage and obols, and a distinct grey
	// capsule (Shore Husk short and broad, Coin-Eater tall
	// and thin, 42/90 for any other row). Stamina 100 and
	// focus 60 are the document 02 base values.
	// UFUNCTION so the editor level script can configure
	// spawned grey shapes from Data/enemies.csv values.
	UFUNCTION(BlueprintCallable, Category = "Ash|Enemy")
	void ConfigureFromRow(const FAshEnemyRow& Row);

	UAshEnemySensesComponent* GetAshEnemySensesComponent() const
	{
		return EnemySensesComponent;
	}
	UAshEnemyBrainComponent* GetBrainComponent() const { return BrainComponent; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Ash")
	TObjectPtr<UAshEnemySensesComponent> EnemySensesComponent;

	UPROPERTY(VisibleAnywhere, Category = "Ash")
	TObjectPtr<UAshEnemyBrainComponent> BrainComponent;
};
