#include "AshEnemyCharacter.h"
#include "AshEnemyBrainComponent.h"
#include "AshEnemySensesComponent.h"
#include "AshStatsComponent.h"
#include "Components/CapsuleComponent.h"

AAshEnemyCharacter::AAshEnemyCharacter()
{
	EnemySensesComponent = CreateDefaultSubobject<UAshEnemySensesComponent>(
		TEXT("EnemySensesComponent"));
	BrainComponent = CreateDefaultSubobject<UAshEnemyBrainComponent>(
		TEXT("BrainComponent"));
	BrainComponent->SetCombatComponent(CombatComponent);
}

void AAshEnemyCharacter::ConfigureFromRow(const FAshEnemyRow& Row)
{
	// Numbers come from the CSV row, never from C++.
	StatsComponent->InitializeWithMaxima(Row.HP, 100, 60, Row.Poise);
	StatsComponent->SetDefence(Row.Defence);
	BrainComponent->SetEnemyRow(Row);

	// Grey-box silhouette only, until real art lands.
	if (Row.Id == TEXT("E_ShoreHusk"))
	{
		GetCapsuleComponent()->InitCapsuleSize(48.f, 75.f);
	}
	else if (Row.Id == TEXT("E_CoinEater"))
	{
		GetCapsuleComponent()->InitCapsuleSize(38.f, 95.f);
	}
	else
	{
		GetCapsuleComponent()->InitCapsuleSize(42.f, 90.f);
	}
}
