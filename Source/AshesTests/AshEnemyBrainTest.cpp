#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "AshCombatComponent.h"
#include "AshDataSubsystem.h"
#include "AshEnemyBrainComponent.h"
#include "AshEnemyCharacter.h"
#include "AshStatsComponent.h"
#include "Components/CapsuleComponent.h"

namespace
{
// Load one enemy row from Data/enemies.csv.
bool LoadEnemyRow(const FName& Id, FAshEnemyRow& OutRow)
{
	TArray<FAshEnemyRow> Rows;
	FString Error;
	if (!UAshDataSubsystem::LoadEnemiesFromFile(
			FPaths::ProjectDir() / TEXT("Data/enemies.csv"), Rows, Error))
	{
		return false;
	}
	for (const FAshEnemyRow& Row : Rows)
	{
		if (Row.Id == Id)
		{
			OutRow = Row;
			return true;
		}
	}
	return false;
}

// Load the real enemy moves for one type from Data/moves.csv
// (Ids starting M_Husk for Shore Husk, M_Coin for Coin-Eater).
TArray<FAshMoveRow> LoadMovesForPrefix(const FString& Prefix)
{
	TArray<FAshMoveRow> Moves;
	FString Error;
	UAshDataSubsystem::LoadMovesFromFile(
		FPaths::ProjectDir() / TEXT("Data/moves.csv"), Moves, Error);
	TArray<FAshMoveRow> Filtered;
	for (const FAshMoveRow& Move : Moves)
	{
		if (Move.Id.ToString().StartsWith(Prefix))
		{
			Filtered.Add(Move);
		}
	}
	return Filtered;
}

AAshEnemyCharacter* MakeConfiguredEnemy(const FName& RowId, const FString& MovePrefix,
	const FName& InstanceId)
{
	FAshEnemyRow Row;
	if (!LoadEnemyRow(RowId, Row))
	{
		return nullptr;
	}
	AAshEnemyCharacter* Enemy = NewObject<AAshEnemyCharacter>();
	Enemy->ConfigureFromRow(Row);
	Enemy->GetBrainComponent()->SetMoves(LoadMovesForPrefix(MovePrefix));
	Enemy->GetBrainComponent()->SetInstanceId(InstanceId);
	Enemy->GetBrainComponent()->SetRandomSeed(12345);
	return Enemy;
}

FAshAttackSituation SituationAt(const FVector& Target)
{
	FAshAttackSituation Situation;
	Situation.SelfLocation = FVector::ZeroVector;
	Situation.SelfFacing = FVector(1.f, 0.f, 0.f);
	Situation.TargetLocation = Target;
	return Situation;
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshEnemyAttackGateTest,
	"System.Ashes.Enemy.AttackGate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshEnemyAttackGateTest::RunTest(const FString& Parameters)
{
	// Document 02: at most two enemies attack at once.
	UAshEnemyAttackGate* Gate = NewObject<UAshEnemyAttackGate>();
	TestEqual(TEXT("Default cap is two attackers"), Gate->MaxAttackers, 2);
	TestEqual(TEXT("Gate starts empty"), Gate->AttackingCount(), 0);

	TestTrue(TEXT("First attacker takes a slot"), Gate->TryAcquire(TEXT("Husk_1")));
	TestTrue(TEXT("Second attacker takes a slot"), Gate->TryAcquire(TEXT("Husk_2")));
	TestEqual(TEXT("Two attackers held"), Gate->AttackingCount(), 2);
	TestTrue(TEXT("Husk_1 is attacking"), Gate->IsAttacking(TEXT("Husk_1")));
	TestFalse(TEXT("Coin_1 is not attacking"), Gate->IsAttacking(TEXT("Coin_1")));

	// The third, fourth and fifth are refused: they circle.
	TestFalse(TEXT("Third attacker refused"), Gate->TryAcquire(TEXT("Husk_3")));
	TestFalse(TEXT("Fourth attacker refused"), Gate->TryAcquire(TEXT("Coin_1")));
	TestFalse(TEXT("Fifth attacker refused"), Gate->TryAcquire(TEXT("Coin_2")));
	TestEqual(TEXT("Cap still holds after refusals"), Gate->AttackingCount(), 2);

	// Re-acquiring the same owner is refused, not double-counted.
	TestFalse(TEXT("Same owner cannot take a second slot"), Gate->TryAcquire(TEXT("Husk_1")));
	TestEqual(TEXT("Still two attackers"), Gate->AttackingCount(), 2);

	// An empty owner id never takes a slot.
	TestFalse(TEXT("Empty owner refused"), Gate->TryAcquire(FName()));

	// Releasing frees a slot for the next enemy; releasing an
	// owner that holds nothing is a no-op.
	Gate->Release(TEXT("Husk_1"));
	TestEqual(TEXT("Release frees one slot"), Gate->AttackingCount(), 1);
	TestFalse(TEXT("Husk_1 no longer attacking"), Gate->IsAttacking(TEXT("Husk_1")));
	Gate->Release(TEXT("Husk_1"));
	TestEqual(TEXT("Double release is a no-op"), Gate->AttackingCount(), 1);
	Gate->Release(TEXT("Nobody"));
	TestEqual(TEXT("Releasing a stranger is a no-op"), Gate->AttackingCount(), 1);
	TestTrue(TEXT("Third enemy takes the freed slot"), Gate->TryAcquire(TEXT("Husk_3")));
	TestEqual(TEXT("Back to two attackers"), Gate->AttackingCount(), 2);

	// Reset clears every slot, and a custom cap flows through.
	Gate->Reset();
	TestEqual(TEXT("Reset clears the gate"), Gate->AttackingCount(), 0);
	Gate->MaxAttackers = 1;
	TestTrue(TEXT("Custom cap: first takes the slot"), Gate->TryAcquire(TEXT("Solo")));
	TestFalse(TEXT("Custom cap: second refused"), Gate->TryAcquire(TEXT("Other")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshEnemyConfigureTest,
	"System.Ashes.Enemy.ConfigureFromRow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshEnemyConfigureTest::RunTest(const FString& Parameters)
{
	FAshEnemyRow HuskRow;
	TestTrue(TEXT("Husk row loads from Data/enemies.csv"),
		LoadEnemyRow(TEXT("E_ShoreHusk"), HuskRow));
	AAshEnemyCharacter* Husk = NewObject<AAshEnemyCharacter>();
	TestNotNull(TEXT("Enemy has a brain component"), Husk->GetBrainComponent());
	TestNotNull(TEXT("Enemy has a combat component"), Husk->GetAshCombatComponent());
	TestNotNull(TEXT("Enemy has a stats component"), Husk->GetAshStatsComponent());
	Husk->ConfigureFromRow(HuskRow);

	// Stats come from the CSV row, never from C++.
	TestEqual(TEXT("Husk HP from enemies.csv"),
		Husk->GetAshStatsComponent()->GetMaxHealth(), 120);
	TestEqual(TEXT("Husk poise from enemies.csv"),
		Husk->GetAshStatsComponent()->GetMaxPoise(), 20);
	TestEqual(TEXT("Husk defence from enemies.csv"),
		Husk->GetAshStatsComponent()->GetDefence(), 20);
	TestEqual(TEXT("Husk health refilled"), Husk->GetAshStatsComponent()->GetHealth(), 120.f, 1e-4f);
	TestEqual(TEXT("Husk brain knows its row"),
		Husk->GetBrainComponent()->GetEnemyId(), TEXT("E_ShoreHusk"));
	TestEqual(TEXT("Husk hit damage from enemies.csv"),
		Husk->GetBrainComponent()->GetHitDamage(), 75);
	TestEqual(TEXT("Husk obols from enemies.csv"),
		Husk->GetBrainComponent()->GetObols(), 30);

	// Grey-shape capsules: the Husk is short and broad,
	// the Coin-Eater tall and thin.
	TestEqual(TEXT("Husk capsule radius 48"), Husk->GetCapsuleComponent()->GetUnscaledCapsuleRadius(), 48.f, 1e-4f);
	TestEqual(TEXT("Husk capsule half height 75"),
		Husk->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), 75.f, 1e-4f);

	FAshEnemyRow CoinRow;
	TestTrue(TEXT("Coin-Eater row loads"), LoadEnemyRow(TEXT("E_CoinEater"), CoinRow));
	AAshEnemyCharacter* Coin = NewObject<AAshEnemyCharacter>();
	Coin->ConfigureFromRow(CoinRow);
	TestEqual(TEXT("Coin-Eater HP from enemies.csv"),
		Coin->GetAshStatsComponent()->GetMaxHealth(), 190);
	TestEqual(TEXT("Coin-Eater poise from enemies.csv"),
		Coin->GetAshStatsComponent()->GetMaxPoise(), 35);
	TestEqual(TEXT("Coin-Eater defence from enemies.csv"),
		Coin->GetAshStatsComponent()->GetDefence(), 25);
	TestEqual(TEXT("Coin-Eater hit damage from enemies.csv"),
		Coin->GetBrainComponent()->GetHitDamage(), 90);
	TestEqual(TEXT("Coin-Eater capsule radius 38"),
		Coin->GetCapsuleComponent()->GetUnscaledCapsuleRadius(), 38.f, 1e-4f);
	TestEqual(TEXT("Coin-Eater capsule half height 95"),
		Coin->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), 95.f, 1e-4f);

	// Enemy moves from Data/moves.csv: two per type, all enemy
	// wind-ups at least 0.4 seconds.
	const TArray<FAshMoveRow> HuskMoves = LoadMovesForPrefix(TEXT("M_Husk"));
	const TArray<FAshMoveRow> CoinMoves = LoadMovesForPrefix(TEXT("M_Coin"));
	TestEqual(TEXT("Two Husk moves in moves.csv"), HuskMoves.Num(), 2);
	TestEqual(TEXT("Two Coin-Eater moves in moves.csv"), CoinMoves.Num(), 2);
	for (const FAshMoveRow& Move : HuskMoves)
	{
		TestTrue(TEXT("Husk move is an enemy move"), Move.Owner == TEXT("Enemy"));
		TestTrue(TEXT("Husk move wind-up is at least 0.4 s"), Move.WindUp >= 0.4f);
	}
	for (const FAshMoveRow& Move : CoinMoves)
	{
		TestTrue(TEXT("Coin-Eater move is an enemy move"), Move.Owner == TEXT("Enemy"));
		TestTrue(TEXT("Coin-Eater move wind-up is at least 0.4 s"), Move.WindUp >= 0.4f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshEnemyFiveAttackTest,
	"System.Ashes.Enemy.FiveAtMostTwoAttack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshEnemyFiveAttackTest::RunTest(const FString& Parameters)
{
	// Five grey-shape enemies in range of one target: three
	// Shore Husks and two Coin-Eaters, sharing one gate.
	AAshEnemyCharacter* Enemies[5] = {
		MakeConfiguredEnemy(TEXT("E_ShoreHusk"), TEXT("M_Husk"), TEXT("Husk_1")),
		MakeConfiguredEnemy(TEXT("E_ShoreHusk"), TEXT("M_Husk"), TEXT("Husk_2")),
		MakeConfiguredEnemy(TEXT("E_ShoreHusk"), TEXT("M_Husk"), TEXT("Husk_3")),
		MakeConfiguredEnemy(TEXT("E_CoinEater"), TEXT("M_Coin"), TEXT("Coin_1")),
		MakeConfiguredEnemy(TEXT("E_CoinEater"), TEXT("M_Coin"), TEXT("Coin_2")),
	};
	for (int32 I = 0; I < 5; ++I)
	{
		TestNotNull(TEXT("Enemy built"), Enemies[I]);
	}
	UAshEnemyAttackGate* Gate = NewObject<UAshEnemyAttackGate>();

	// At 150 cm every move of both types is in range.
	const FAshAttackSituation InRange = SituationAt(FVector(150.f, 0.f, 0.f));
	int32 Started = 0;
	for (int32 I = 0; I < 5; ++I)
	{
		if (Enemies[I]->GetBrainComponent()->TryAttack(InRange, Gate))
		{
			++Started;
		}
	}
	TestEqual(TEXT("Exactly two of the five attack at once"), Started, 2);
	TestEqual(TEXT("Gate holds two attackers"), Gate->AttackingCount(), 2);
	int32 InAttack = 0;
	for (int32 I = 0; I < 5; ++I)
	{
		if (Enemies[I]->GetAshCombatComponent()->GetState() == EAshCombatState::Attack)
		{
			++InAttack;
			TestTrue(TEXT("Attacker holds a gate slot"),
				Enemies[I]->GetBrainComponent()->IsHoldingAttackSlot());
		}
		else
		{
			TestEqual(TEXT("Refused enemy has no pick history"),
				Enemies[I]->GetBrainComponent()->GetLastMoveId(), FName());
			TestFalse(TEXT("Refused enemy holds no slot"),
				Enemies[I]->GetBrainComponent()->IsHoldingAttackSlot());
		}
	}
	TestEqual(TEXT("Two enemies in Attack state"), InAttack, 2);

	// A refused enemy cannot attack while the gate is full,
	// even with a fresh situation.
	for (int32 I = 0; I < 5; ++I)
	{
		if (Enemies[I]->GetAshCombatComponent()->GetState() == EAshCombatState::Idle)
		{
			TestFalse(TEXT("Idle enemy still refused while gate is full"),
				Enemies[I]->GetBrainComponent()->TryAttack(InRange, Gate));
		}
	}

	// Run the attackers' combat to Idle and let their brains
	// release the slots; then a waiting enemy may attack.
	for (int32 I = 0; I < 5; ++I)
	{
		if (Enemies[I]->GetAshCombatComponent()->GetState() == EAshCombatState::Attack)
		{
			Enemies[I]->GetAshCombatComponent()->Advance(10.f);
			Enemies[I]->GetBrainComponent()->Advance(0.1f);
		}
	}
	TestEqual(TEXT("Gate empty once attackers finish"), Gate->AttackingCount(), 0);
	TestTrue(TEXT("A waiting enemy attacks once a slot frees"),
		Enemies[2]->GetBrainComponent()->TryAttack(InRange, Gate));
	TestEqual(TEXT("Gate holds the new attacker"), Gate->AttackingCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshEnemyBrainRefusalTest,
	"System.Ashes.Enemy.BrainRefusals",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshEnemyBrainRefusalTest::RunTest(const FString& Parameters)
{
	AAshEnemyCharacter* Enemy =
		MakeConfiguredEnemy(TEXT("E_ShoreHusk"), TEXT("M_Husk"), TEXT("Husk_1"));
	TestNotNull(TEXT("Enemy built"), Enemy);
	UAshEnemyAttackGate* Gate = NewObject<UAshEnemyAttackGate>();

	// Out of range: no move reaches 1000 cm, so nothing starts.
	TestFalse(TEXT("Out-of-range target refused"),
		Enemy->GetBrainComponent()->TryAttack(SituationAt(FVector(1000.f, 0.f, 0.f)), Gate));
	TestEqual(TEXT("Refusal leaves the enemy Idle"),
		Enemy->GetAshCombatComponent()->GetState(), EAshCombatState::Idle);
	TestEqual(TEXT("Refusal takes no gate slot"), Gate->AttackingCount(), 0);

	// No moves at all: nothing to pick.
	AAshEnemyCharacter* Bare = NewObject<AAshEnemyCharacter>();
	TestFalse(TEXT("No moves refused"),
		Bare->GetBrainComponent()->TryAttack(SituationAt(FVector(150.f, 0.f, 0.f)), Gate));

	// With no gate the attack is uncapped, and the picked move
	// goes on cooldown until the brain advances past it.
	TestTrue(TEXT("Uncapped attack starts without a gate"),
		Enemy->GetBrainComponent()->TryAttack(SituationAt(FVector(150.f, 0.f, 0.f)), nullptr));
	TestEqual(TEXT("Uncapped attacker is in Attack"),
		Enemy->GetAshCombatComponent()->GetState(), EAshCombatState::Attack);
	const FName Picked = Enemy->GetBrainComponent()->GetLastMoveId();
	TestFalse(TEXT("A pick was recorded"), Picked.IsNone());
	TestTrue(TEXT("Picked move is on cooldown"),
		Enemy->GetBrainComponent()->GetCooldownRemaining(Picked) > 0.f);
	Enemy->GetBrainComponent()->Advance(10.f);
	TestEqual(TEXT("Cooldown clears after advancing past it"),
		Enemy->GetBrainComponent()->GetCooldownRemaining(Picked), 0.f, 1e-4f);

	// A second attack while already attacking is refused.
	TestFalse(TEXT("Already attacking is refused"),
		Enemy->GetBrainComponent()->TryAttack(SituationAt(FVector(150.f, 0.f, 0.f)), Gate));
	return true;
}
