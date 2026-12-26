#include "AshEnemyCharacter.h"
#include "AshEnemySensesComponent.h"

AAshEnemyCharacter::AAshEnemyCharacter()
{
	SensesComponent = CreateDefaultSubobject<UAshEnemySensesComponent>(TEXT("AshEnemySenses"));
}
