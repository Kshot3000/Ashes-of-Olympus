#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "AshCombatComponent.h"
#include "AshDataSubsystem.h"
#include "AshEnemyCharacter.h"
#include "AshHearth.h"
#include "AshStatsComponent.h"
#include "AshTestHelpers.h"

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

AAshEnemyCharacter* MakeHusk()
{
	FAshEnemyRow Row;
	if (!LoadEnemyRow(TEXT("E_ShoreHusk"), Row))
	{
		return nullptr;
	}
	AAshEnemyCharacter* Enemy = NewObject<AAshEnemyCharacter>();
	Enemy->ConfigureFromRow(Row);
	return Enemy;
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshHearthRestTest,
	"System.Ashes.Hearth.RestRefillsAndSetsRespawnPoint",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshHearthRestTest::RunTest(const FString& Parameters)
{
	UAshStatsComponent* Player = NewObject<UAshStatsComponent>();
	Player->InitializeWithMaxima(400, 100, 60, 20);
	Player->TakeDamage(150.f);
	TestTrue(TEXT("Player stamina spent before rest"), Player->TrySpendStamina(40.f));
	TestTrue(TEXT("Player focus spent before rest"), Player->TrySpendFocus(20.f));
	Player->ApplyPoiseDamage(12.f);
	TestEqual(TEXT("Player poise reduced before rest"), Player->GetPoise(), 8.f, 1e-4f);

	AAshHearth* Hearth = NewObject<AAshHearth>();
	Hearth->HearthId = TEXT("H_LastHearth");
	Hearth->SetRespawnLocation(FVector(600.f, 600.f, 0.f), FRotator(0.f, 90.f, 0.f));
	TestFalse(TEXT("Not the respawn point before resting"), Hearth->IsRespawnPoint());
	TestFalse(TEXT("Not rested before resting"), Hearth->HasBeenRested());
	TestTrue(TEXT("Respawn location was set"), Hearth->HasRespawnLocation());

	URestRecorder* Recorder = NewObject<URestRecorder>();
	Hearth->OnRested.AddDynamic(Recorder, &URestRecorder::HandleRested);

	TestTrue(TEXT("Rest succeeds for a living player"), Hearth->Rest(Player));
	TestEqual(TEXT("Health refilled by rest"), Player->GetHealth(), 400.f, 1e-4f);
	TestEqual(TEXT("Stamina refilled by rest"), Player->GetStamina(), 100.f, 1e-4f);
	TestEqual(TEXT("Focus refilled by rest"), Player->GetFocus(), 60.f, 1e-4f);
	TestEqual(TEXT("Poise refilled by rest"), Player->GetPoise(), 20.f, 1e-4f);
	TestFalse(TEXT("Rest leaves the player alive"), Player->IsDead());
	TestTrue(TEXT("Hearth is the respawn point after resting"), Hearth->IsRespawnPoint());
	TestTrue(TEXT("Hearth has been rested"), Hearth->HasBeenRested());
	TestEqual(TEXT("Respawn location is the hearth's"),
		Hearth->GetRespawnLocation(), FVector(600.f, 600.f, 0.f), 1e-4f);
	TestEqual(TEXT("Respawn rotation is the hearth's"),
		Hearth->GetRespawnRotation(), FRotator(0.f, 90.f, 0.f), 1e-4f);
	TestEqual(TEXT("Rested event fired once"), Recorder->EventCount, 1);
	TestEqual(TEXT("Rested event carries the hearth id"),
		Recorder->LastHearthId, TEXT("H_LastHearth"));
	TestEqual(TEXT("Rested event reports no enemies respawned"),
		Recorder->LastEnemiesRespawned, 0);

	// A null player changes nothing and fires nothing.
	UAshStatsComponent* Damaged = NewObject<UAshStatsComponent>();
	Damaged->InitializeWithMaxima(400, 100, 60);
	Damaged->TakeDamage(100.f);
	AAshHearth* Fresh = NewObject<AAshHearth>();
	Fresh->HearthId = TEXT("H_Fresh");
	TestFalse(TEXT("Rest with no player is refused"), Fresh->Rest(nullptr));
	TestEqual(TEXT("Refused rest changed nothing"), Damaged->GetHealth(), 300.f, 1e-4f);
	TestFalse(TEXT("Fresh hearth still not the respawn point"), Fresh->IsRespawnPoint());

	// A dead player cannot rest: health stays zero and the
	// hearth does not become the respawn point.
	Damaged->TakeDamage(300.f);
	TestTrue(TEXT("Player is dead for the dead-rest test"), Damaged->IsDead());
	TestFalse(TEXT("Rest with a dead player is refused"), Fresh->Rest(Damaged));
	TestEqual(TEXT("Dead rest leaves health at zero"), Damaged->GetHealth(), 0.f, 1e-4f);
	TestFalse(TEXT("Dead rest does not set the respawn point"), Fresh->IsRespawnPoint());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshHearthCombatResetTest,
	"System.Ashes.Hearth.RestResetsCombat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshHearthCombatResetTest::RunTest(const FString& Parameters)
{
	// ResetToIdle is the forced reset resting uses: it works
	// from states TryTransitionTo cannot leave, Dead included.
	UAshCombatComponent* Combat = NewObject<UAshCombatComponent>();
	TestTrue(TEXT("Enter Guard for the reset test"), Combat->TryGuard());
	TestEqual(TEXT("In Guard before reset"), Combat->GetState(), EAshCombatState::Guard);
	Combat->ResetToIdle();
	TestEqual(TEXT("ResetToIdle leaves Guard"), Combat->GetState(), EAshCombatState::Idle);

	TestTrue(TEXT("Enter Attack (direct) for the reset test"),
		Combat->TryTransitionTo(EAshCombatState::Attack));
	Combat->ResetToIdle();
	TestEqual(TEXT("ResetToIdle leaves Attack"), Combat->GetState(), EAshCombatState::Idle);
	TestFalse(TEXT("ResetToIdle clears the current move"), Combat->HasCurrentMove());

	TestTrue(TEXT("Enter Dead for the reset test"),
		Combat->TryTransitionTo(EAshCombatState::Dead));
	TestFalse(TEXT("Dead is terminal through TryTransitionTo"),
		Combat->TryTransitionTo(EAshCombatState::Idle));
	Combat->ResetToIdle();
	TestEqual(TEXT("ResetToIdle leaves Dead"), Combat->GetState(), EAshCombatState::Idle);

	// Already Idle: stays Idle and fires no state event.
	UCombatStateRecorder* Recorder = NewObject<UCombatStateRecorder>();
	Combat->OnStateChanged.AddDynamic(Recorder, &UCombatStateRecorder::HandleStateChanged);
	Combat->ResetToIdle();
	TestEqual(TEXT("ResetToIdle on Idle stays Idle"), Combat->GetState(), EAshCombatState::Idle);
	TestEqual(TEXT("ResetToIdle on Idle fires no event"), Recorder->EventCount, 0);

	// Resting resets a linked player combat component too.
	UAshStatsComponent* Player = NewObject<UAshStatsComponent>();
	Player->InitializeWithMaxima(400, 100, 60);
	Combat->SetStatsComponent(Player);
	TestTrue(TEXT("Guard again before resting"), Combat->TryGuard());
	AAshHearth* Hearth = NewObject<AAshHearth>();
	Hearth->HearthId = TEXT("H_Combat");
	TestTrue(TEXT("Rest succeeds"), Hearth->Rest(Player));
	TestEqual(TEXT("Resting leaves the player Idle"), Combat->GetState(), EAshCombatState::Idle);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshHearthRespawnEnemiesTest,
	"System.Ashes.Hearth.RespawnEnemiesNotBosses",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshHearthRespawnEnemiesTest::RunTest(const FString& Parameters)
{
	AAshEnemyCharacter* DeadHusk = MakeHusk();
	AAshEnemyCharacter* HurtHusk = MakeHusk();
	AAshEnemyCharacter* Boss = MakeHusk();
	TestNotNull(TEXT("Dead Husk built"), DeadHusk);
	TestNotNull(TEXT("Hurt Husk built"), HurtHusk);
	TestNotNull(TEXT("Boss built"), Boss);
	if (DeadHusk == nullptr || HurtHusk == nullptr || Boss == nullptr)
	{
		return false;
	}
	Boss->GetAshStatsComponent()->SetIsBoss(true);
	Boss->GetAshCombatComponent()->SetIsBoss(true);

	// Attack first, then die: death moves combat to Dead
	// (M1-21), so a dead enemy can no longer enter Attack.
	TestTrue(TEXT("First Husk can enter Attack"),
		DeadHusk->GetAshCombatComponent()->TryTransitionTo(EAshCombatState::Attack));
	DeadHusk->GetAshStatsComponent()->TakeDamage(120.f);
	TestTrue(TEXT("First Husk is dead before rest"), DeadHusk->GetAshStatsComponent()->IsDead());
	TestEqual(TEXT("Death moved the Husk to Dead"),
		DeadHusk->GetAshCombatComponent()->GetState(), EAshCombatState::Dead);
	HurtHusk->GetAshStatsComponent()->TakeDamage(50.f);
	TestTrue(TEXT("Boss can enter Attack"),
		Boss->GetAshCombatComponent()->TryTransitionTo(EAshCombatState::Attack));
	Boss->GetAshStatsComponent()->TakeDamage(120.f);
	TestTrue(TEXT("Boss is dead before rest"), Boss->GetAshStatsComponent()->IsDead());
	TestEqual(TEXT("Death moved the Boss to Dead"),
		Boss->GetAshCombatComponent()->GetState(), EAshCombatState::Dead);

	AAshHearth* Hearth = NewObject<AAshHearth>();
	Hearth->HearthId = TEXT("H_Respawn");
	TestTrue(TEXT("Register dead Husk"), Hearth->RegisterEnemy(DeadHusk));
	TestTrue(TEXT("Register hurt Husk"), Hearth->RegisterEnemy(HurtHusk));
	TestTrue(TEXT("Register boss"), Hearth->RegisterEnemy(Boss));
	TestFalse(TEXT("Duplicate registration refused"), Hearth->RegisterEnemy(DeadHusk));
	TestEqual(TEXT("Three enemies registered"), Hearth->RegisteredEnemyCount(), 3);
	TestTrue(TEXT("Dead Husk is registered"), Hearth->IsRegistered(DeadHusk));
	TestFalse(TEXT("Unregistered enemy is not registered"), Hearth->IsRegistered(MakeHusk()));

	URestRecorder* Recorder = NewObject<URestRecorder>();
	Hearth->OnRested.AddDynamic(Recorder, &URestRecorder::HandleRested);
	UAshStatsComponent* Player = NewObject<UAshStatsComponent>();
	Player->InitializeWithMaxima(400, 100, 60);
	TestTrue(TEXT("Rest succeeds"), Hearth->Rest(Player));
	TestEqual(TEXT("Two ordinary enemies respawned, boss not"),
		Recorder->LastEnemiesRespawned, 2);
	TestEqual(TEXT("Dead Husk refilled"), DeadHusk->GetAshStatsComponent()->GetHealth(), 120.f, 1e-4f);
	TestFalse(TEXT("Dead Husk is alive again"), DeadHusk->GetAshStatsComponent()->IsDead());
	TestEqual(TEXT("Dead Husk combat reset to Idle"),
		DeadHusk->GetAshCombatComponent()->GetState(), EAshCombatState::Idle);
	TestEqual(TEXT("Hurt Husk refilled"), HurtHusk->GetAshStatsComponent()->GetHealth(), 120.f, 1e-4f);
	TestEqual(TEXT("Boss health untouched by rest"), Boss->GetAshStatsComponent()->GetHealth(), 0.f, 1e-4f);
	TestTrue(TEXT("Boss stays dead"), Boss->GetAshStatsComponent()->IsDead());
	TestEqual(TEXT("Boss combat state untouched (still Dead)"),
		Boss->GetAshCombatComponent()->GetState(), EAshCombatState::Dead);

	// Unregistering takes an enemy out of the next rest.
	TestTrue(TEXT("Unregister hurt Husk"), Hearth->UnregisterEnemy(HurtHusk));
	TestFalse(TEXT("Unregistering twice is refused"), Hearth->UnregisterEnemy(HurtHusk));
	TestEqual(TEXT("Two enemies remain registered"), Hearth->RegisteredEnemyCount(), 2);
	HurtHusk->GetAshStatsComponent()->TakeDamage(30.f);
	TestEqual(TEXT("RespawnEnemies counts only registered ordinary enemies"),
		Hearth->RespawnEnemies(), 1);
	TestEqual(TEXT("Unregistered Husk stays damaged"),
		HurtHusk->GetAshStatsComponent()->GetHealth(), 90.f, 1e-4f);
	TestFalse(TEXT("Registering a null enemy is refused"), Hearth->RegisterEnemy(nullptr));
	return true;
}
