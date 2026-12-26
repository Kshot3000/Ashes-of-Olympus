#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "AshDataSubsystem.h"

namespace
{
// Minimal valid headers, taken from Data/weapons.csv and Data/enemies.csv.
const TCHAR* WeaponHeader =
	TEXT("Id,Name,Class,Base,StrScale,SkillScale,DevScale,CunScale,TimeMult,PoiseMult,StaminaMult,ReachM,Weight,Where");
const TCHAR* EnemyHeader =
	TEXT("Id,Name,Region,Type,HP,Defence,Poise,HitDamage,Obols,ExpectedLevel,ExpectedUpgrade,MinHits,MaxHits");
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshWeaponParseTest,
	"System.Ashes.Data.Weapons.Parse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshWeaponParseTest::RunTest(const FString& Parameters)
{
	// A good file parses, with every numeric field landing where it belongs.
	TArray<FAshWeaponRow> Rows;
	FString Error;
	const FString Csv = FString(WeaponHeader) +
		TEXT("\nW_ShoreSword,Shore-Found Sword,Sword,95,0.30,0.30,0.00,0.00,1.00,1.00,1.00,1.6,4.0,Start\r\n") +
		TEXT("W_PillarMaul,Pillar Maul,Hammer,150,0.65,0.00,0.00,0.00,1.45,1.90,1.50,1.9,14.0,Eleusis quarry\n");
	TestTrue(TEXT("Good weapons CSV parses"), UAshDataSubsystem::ParseWeapons(Csv, Rows, Error));
	TestEqual(TEXT("No error on good weapons CSV"), Error, FString());
	TestEqual(TEXT("Two weapons parsed"), Rows.Num(), 2);
	if (Rows.Num() == 2)
	{
		TestEqual(TEXT("First weapon Id"), Rows[0].Id, FName(TEXT("W_ShoreSword")));
		TestEqual(TEXT("First weapon Base"), Rows[0].Base, 95.f, 1e-4f);
		TestEqual(TEXT("First weapon StrScale"), Rows[0].StrScale, 0.30f, 1e-4f);
		TestEqual(TEXT("First weapon ReachM"), Rows[0].ReachM, 1.6f, 1e-4f);
		TestEqual(TEXT("First weapon Weight"), Rows[0].Weight, 4.0f, 1e-4f);
		TestEqual(TEXT("Second weapon PoiseMult"), Rows[1].PoiseMult, 1.90f, 1e-4f);
		TestEqual(TEXT("Second weapon StaminaMult"), Rows[1].StaminaMult, 1.50f, 1e-4f);
	}

	// A missing column is a clear error naming the column.
	TArray<FAshWeaponRow> MissingRows;
	FString MissingError;
	const FString NoWeight =
		FString(TEXT("Id,Name,Class,Base,StrScale,SkillScale,DevScale,CunScale,TimeMult,PoiseMult,StaminaMult,ReachM,Where\n")) +
		TEXT("W_ShoreSword,Shore-Found Sword,Sword,95,0.30,0.30,0.00,0.00,1.00,1.00,1.00,1.6,Start\n");
	TestFalse(TEXT("Missing Weight column refused"),
		UAshDataSubsystem::ParseWeapons(NoWeight, MissingRows, MissingError));
	TestTrue(TEXT("Missing column error names the column"),
		MissingError.Contains(TEXT("missing column")) && MissingError.Contains(TEXT("Weight")));
	TestTrue(TEXT("Missing column error names the file"),
		MissingError.Contains(TEXT("weapons.csv")));
	TestEqual(TEXT("No rows kept on missing column"), MissingRows.Num(), 0);

	// A duplicate Id is a clear error naming the Id and the line.
	TArray<FAshWeaponRow> DupRows;
	FString DupError;
	const FString Duplicate = FString(WeaponHeader) +
		TEXT("\nW_ShoreSword,Shore-Found Sword,Sword,95,0.30,0.30,0.00,0.00,1.00,1.00,1.00,1.6,4.0,Start\n") +
		TEXT("W_ShoreSword,Copy,Sword,95,0.30,0.30,0.00,0.00,1.00,1.00,1.00,1.6,4.0,Start\n");
	TestFalse(TEXT("Duplicate Id refused"),
		UAshDataSubsystem::ParseWeapons(Duplicate, DupRows, DupError));
	TestTrue(TEXT("Duplicate error names the Id"),
		DupError.Contains(TEXT("duplicate Id")) && DupError.Contains(TEXT("W_ShoreSword")));
	TestTrue(TEXT("Duplicate error names the line"), DupError.Contains(TEXT(":3:")));
	TestEqual(TEXT("No rows kept on duplicate Id"), DupRows.Num(), 0);

	// A bad number is a clear error naming the column, the value and the line.
	TArray<FAshWeaponRow> BadRows;
	FString BadError;
	const FString BadNumber = FString(WeaponHeader) +
		TEXT("\nW_ShoreSword,Shore-Found Sword,Sword,ninety-five,0.30,0.30,0.00,0.00,1.00,1.00,1.00,1.6,4.0,Start\n");
	TestFalse(TEXT("Bad Base number refused"),
		UAshDataSubsystem::ParseWeapons(BadNumber, BadRows, BadError));
	TestTrue(TEXT("Bad number error names column and value"),
		BadError.Contains(TEXT("bad number")) && BadError.Contains(TEXT("'Base'"))
			&& BadError.Contains(TEXT("ninety-five")));
	TestTrue(TEXT("Bad number error names the line"), BadError.Contains(TEXT(":2:")));

	// A row with the wrong number of fields is refused, not silently shifted.
	TArray<FAshWeaponRow> ShortRows;
	FString ShortError;
	const FString ShortRow = FString(WeaponHeader) +
		TEXT("\nW_ShoreSword,Shore-Found Sword,Sword,95,0.30\n");
	TestFalse(TEXT("Short row refused"),
		UAshDataSubsystem::ParseWeapons(ShortRow, ShortRows, ShortError));
	TestTrue(TEXT("Short row error names the line"), ShortError.Contains(TEXT(":2:")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshEnemyParseTest,
	"System.Ashes.Data.Enemies.Parse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshEnemyParseTest::RunTest(const FString& Parameters)
{
	// A good file parses, including a quoted name containing a comma.
	TArray<FAshEnemyRow> Rows;
	FString Error;
	const FString Csv = FString(EnemyHeader) +
		TEXT("\nE_ShoreHusk,Shore Husk,Shore,Normal,120,20,20,75,30,10,0,1,3\n") +
		TEXT("B_Triptolemos,\"Triptolemos, First Ploughman\",Eleusis,MiniBoss,1700,50,150,135,3000,18,2,16,26\n");
	TestTrue(TEXT("Good enemies CSV parses"), UAshDataSubsystem::ParseEnemies(Csv, Rows, Error));
	TestEqual(TEXT("Two enemies parsed"), Rows.Num(), 2);
	if (Rows.Num() == 2)
	{
		TestEqual(TEXT("First enemy HP"), Rows[0].HP, 120);
		TestEqual(TEXT("First enemy Defence"), Rows[0].Defence, 20);
		TestEqual(TEXT("Quoted name keeps its comma"), Rows[1].Name,
			FString(TEXT("Triptolemos, First Ploughman")));
		TestEqual(TEXT("Second enemy HP"), Rows[1].HP, 1700);
		TestEqual(TEXT("Second enemy Obols"), Rows[1].Obols, 3000);
	}

	// A bad integer is a clear error naming the column and the value.
	TArray<FAshEnemyRow> BadRows;
	FString BadError;
	const FString BadNumber = FString(EnemyHeader) +
		TEXT("\nE_ShoreHusk,Shore Husk,Shore,Normal,many,20,20,75,30,10,0,1,3\n");
	TestFalse(TEXT("Bad HP number refused"),
		UAshDataSubsystem::ParseEnemies(BadNumber, BadRows, BadError));
	TestTrue(TEXT("Bad HP error names column and value"),
		BadError.Contains(TEXT("bad number")) && BadError.Contains(TEXT("'HP'"))
			&& BadError.Contains(TEXT("many")));

	// A missing column is refused too.
	TArray<FAshEnemyRow> MissingRows;
	FString MissingError;
	const FString NoHP =
		FString(TEXT("Id,Name,Region,Type,Defence,Poise,HitDamage,Obols,ExpectedLevel,ExpectedUpgrade,MinHits,MaxHits\n")) +
		TEXT("E_ShoreHusk,Shore Husk,Shore,Normal,20,20,75,30,10,0,1,3\n");
	TestFalse(TEXT("Missing HP column refused"),
		UAshDataSubsystem::ParseEnemies(NoHP, MissingRows, MissingError));
	TestTrue(TEXT("Missing HP error names the column"),
		MissingError.Contains(TEXT("missing column")) && MissingError.Contains(TEXT("HP")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshDataFilesTest,
	"System.Ashes.Data.Files",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshDataFilesTest::RunTest(const FString& Parameters)
{
	// The real files in Data/ load, with the counts and values balance_check.py uses.
	const FString WeaponsPath = FPaths::ProjectDir() / TEXT("Data/weapons.csv");
	const FString EnemiesPath = FPaths::ProjectDir() / TEXT("Data/enemies.csv");

	TArray<FAshWeaponRow> Weapons;
	FString Error;
	TestTrue(TEXT("Data/weapons.csv loads"), UAshDataSubsystem::LoadWeaponsFromFile(WeaponsPath, Weapons, Error));
	TestEqual(TEXT("Seven weapons in Data/weapons.csv"), Weapons.Num(), 7);
	if (Weapons.Num() > 0)
	{
		TestEqual(TEXT("Shore sword Base from file"), Weapons[0].Base, 95.f, 1e-4f);
	}

	TArray<FAshEnemyRow> Enemies;
	TestTrue(TEXT("Data/enemies.csv loads"), UAshDataSubsystem::LoadEnemiesFromFile(EnemiesPath, Enemies, Error));
	TestEqual(TEXT("Ten enemies in Data/enemies.csv"), Enemies.Num(), 10);
	bool bFoundDemeter = false;
	for (const FAshEnemyRow& Row : Enemies)
	{
		if (Row.Id == TEXT("B_Demeter"))
		{
			bFoundDemeter = true;
			TestEqual(TEXT("Demeter HP from file"), Row.HP, 3600);
			TestEqual(TEXT("Demeter quoted name from file"), Row.Name,
				FString(TEXT("Demeter, Who Will Not Let Go")));
		}
	}
	TestTrue(TEXT("Demeter present in Data/enemies.csv"), bFoundDemeter);

	// A missing file is a clear error, not a crash or an empty load.
	TArray<FAshWeaponRow> Missing;
	FString MissingError;
	TestFalse(TEXT("Missing file refused"),
		UAshDataSubsystem::LoadWeaponsFromFile(
			FPaths::ProjectDir() / TEXT("Data/no_such_file.csv"), Missing, MissingError));
	TestTrue(TEXT("Missing file error names the path"),
		MissingError.Contains(TEXT("no_such_file.csv")));

	// LoadAll through a subsystem instance stores rows for lookup by Id.
	// UGameInstanceSubsystem is Within = GameInstance, so it needs a
	// UGameInstance as its Outer.
	UGameInstance* GameInstance = NewObject<UGameInstance>();
	UAshDataSubsystem* Data = NewObject<UAshDataSubsystem>(GameInstance);
	TestTrue(TEXT("Subsystem instance created"), Data != nullptr);
	if (Data != nullptr)
	{
		TestTrue(TEXT("LoadAll succeeds"), Data->LoadAll());
		FAshWeaponRow Weapon;
		TestTrue(TEXT("FindWeapon finds W_ShoreSword"), Data->FindWeapon(TEXT("W_ShoreSword"), Weapon));
		TestEqual(TEXT("Found weapon Base"), Weapon.Base, 95.f, 1e-4f);
		FAshEnemyRow Enemy;
		TestTrue(TEXT("FindEnemy finds E_ShoreHusk"), Data->FindEnemy(TEXT("E_ShoreHusk"), Enemy));
		TestEqual(TEXT("Found enemy HP"), Enemy.HP, 120);
		FAshWeaponRow Unknown;
		TestFalse(TEXT("FindWeapon refuses unknown Id"), Data->FindWeapon(TEXT("W_Nope"), Unknown));
		TestEqual(TEXT("Weapon count stored"), Data->GetWeapons().Num(), 7);
		TestEqual(TEXT("Enemy count stored"), Data->GetEnemies().Num(), 10);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshMovesParseTest,
	"System.Ashes.Data.Moves.Parse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshMovesParseTest::RunTest(const FString& Parameters)
{
	const TCHAR* MoveHeader =
		TEXT("Id,Owner,Name,AnimTag,WindUp,Active,Recovery,CancelAt,DamageMult,PoiseDamage,StaminaCost,MinRange,MaxRange,Cooldown,CanBeGuarded,CanBeParried");

	// A good file parses: a fast player light and a slower enemy move,
	// with every numeric field landing where it belongs.
	TArray<FAshMoveRow> Rows;
	FString Error;
	const FString Csv = FString(MoveHeader) +
		TEXT("\nM_SwordLight2,Player,Sword light 2,SwordLight2,0.28,0.12,0.45,0.53,1.05,20,14,0,200,0,true,true\n") +
		TEXT("M_HuskSwipe,Enemy,Shore Husk swipe,HuskSwipe,0.50,0.15,0.60,0.80,0.90,15,0,0,160,0,true,false\n");
	TestTrue(TEXT("Good moves CSV parses"), UAshDataSubsystem::ParseMoves(Csv, Rows, Error));
	TestEqual(TEXT("No error on good moves CSV"), Error, FString());
	TestEqual(TEXT("Two moves parsed"), Rows.Num(), 2);
	if (Rows.Num() == 2)
	{
		TestEqual(TEXT("First move Id"), Rows[0].Id, FName(TEXT("M_SwordLight2")));
		TestEqual(TEXT("First move Owner"), Rows[0].Owner, FString(TEXT("Player")));
		TestEqual(TEXT("First move WindUp"), Rows[0].WindUp, 0.28f, 1e-4f);
		TestEqual(TEXT("First move CancelAt"), Rows[0].CancelAt, 0.53f, 1e-4f);
		TestEqual(TEXT("First move DamageMult"), Rows[0].DamageMult, 1.05f, 1e-4f);
		TestEqual(TEXT("First move PoiseDamage"), Rows[0].PoiseDamage, 20.f, 1e-4f);
		TestEqual(TEXT("First move StaminaCost"), Rows[0].StaminaCost, 14.f, 1e-4f);
		TestEqual(TEXT("Second move Owner"), Rows[1].Owner, FString(TEXT("Enemy")));
		TestEqual(TEXT("Second move WindUp"), Rows[1].WindUp, 0.50f, 1e-4f);
		TestFalse(TEXT("Second move not parriable"), Rows[1].bCanBeParried);
	}

	// An enemy wind-up under 0.4 is refused, naming file, line, column
	// and value. The same wind-up on a player move is fine (see above).
	TArray<FAshMoveRow> FastEnemyRows;
	FString FastEnemyError;
	const FString FastEnemy = FString(MoveHeader) +
		TEXT("\nM_HuskSwipe,Enemy,Shore Husk swipe,HuskSwipe,0.39,0.15,0.60,0.80,0.90,15,0,0,160,0,true,false\n");
	TestFalse(TEXT("Enemy wind-up 0.39 refused"), UAshDataSubsystem::ParseMoves(FastEnemy, FastEnemyRows, FastEnemyError));
	TestTrue(TEXT("Enemy wind-up error names WindUp and value"),
		FastEnemyError.Contains(TEXT("WindUp")) && FastEnemyError.Contains(TEXT("0.39")));
	TestTrue(TEXT("Enemy wind-up error names the file and line"),
		FastEnemyError.Contains(TEXT("moves.csv")) && FastEnemyError.Contains(TEXT(":2:")));
	TestEqual(TEXT("No rows kept on fast enemy wind-up"), FastEnemyRows.Num(), 0);

	// Exactly 0.4 is the floor, so it passes for an enemy.
	TArray<FAshMoveRow> EdgeRows;
	FString EdgeError;
	const FString Edge = FString(MoveHeader) +
		TEXT("\nM_HuskSwipe,Enemy,Shore Husk swipe,HuskSwipe,0.40,0.15,0.60,0.80,0.90,15,0,0,160,0,true,false\n");
	TestTrue(TEXT("Enemy wind-up 0.40 accepted"), UAshDataSubsystem::ParseMoves(Edge, EdgeRows, EdgeError));

	// Missing column, duplicate Id, bad number, bad bool and unknown
	// Owner are each clear errors, as with weapons and enemies.
	TArray<FAshMoveRow> MissingRows;
	FString MissingError;
	const FString NoCancel =
		FString(TEXT("Id,Owner,Name,AnimTag,WindUp,Active,Recovery,DamageMult,PoiseDamage,StaminaCost,MinRange,MaxRange,Cooldown,CanBeGuarded,CanBeParried\n")) +
		TEXT("M_SwordLight1,Player,Sword light 1,SwordLight1,0.35,0.12,0.45,1.00,20,14,0,200,0,true,true\n");
	TestFalse(TEXT("Missing CancelAt column refused"), UAshDataSubsystem::ParseMoves(NoCancel, MissingRows, MissingError));
	TestTrue(TEXT("Missing column error names CancelAt"), MissingError.Contains(TEXT("CancelAt")));

	TArray<FAshMoveRow> DupRows;
	FString DupError;
	const FString Duplicate = FString(MoveHeader) +
		TEXT("\nM_SwordLight1,Player,Sword light 1,SwordLight1,0.35,0.12,0.45,0.60,1.00,20,14,0,200,0,true,true\n") +
		TEXT("M_SwordLight1,Player,Sword light 1,SwordLight1,0.35,0.12,0.45,0.60,1.00,20,14,0,200,0,true,true\n");
	TestFalse(TEXT("Duplicate move Id refused"), UAshDataSubsystem::ParseMoves(Duplicate, DupRows, DupError));
	TestTrue(TEXT("Duplicate error names the Id"), DupError.Contains(TEXT("duplicate Id")) && DupError.Contains(TEXT("M_SwordLight1")));

	TArray<FAshMoveRow> BadRows;
	FString BadError;
	const FString BadNumber = FString(MoveHeader) +
		TEXT("\nM_SwordLight1,Player,Sword light 1,SwordLight1,soon,0.12,0.45,0.60,1.00,20,14,0,200,0,true,true\n");
	TestFalse(TEXT("Bad WindUp number refused"), UAshDataSubsystem::ParseMoves(BadNumber, BadRows, BadError));
	TestTrue(TEXT("Bad number error names column and value"),
		BadError.Contains(TEXT("bad number")) && BadError.Contains(TEXT("'WindUp'")) && BadError.Contains(TEXT("soon")));

	TArray<FAshMoveRow> BadBoolRows;
	FString BadBoolError;
	const FString BadBool = FString(MoveHeader) +
		TEXT("\nM_SwordLight1,Player,Sword light 1,SwordLight1,0.35,0.12,0.45,0.60,1.00,20,14,0,200,0,yes,true\n");
	TestFalse(TEXT("Bad bool refused"), UAshDataSubsystem::ParseMoves(BadBool, BadBoolRows, BadBoolError));
	TestTrue(TEXT("Bad bool error names the column"), BadBoolError.Contains(TEXT("'CanBeGuarded'")));

	TArray<FAshMoveRow> BadOwnerRows;
	FString BadOwnerError;
	const FString BadOwner = FString(MoveHeader) +
		TEXT("\nM_SwordLight1,Nobody,Sword light 1,SwordLight1,0.35,0.12,0.45,0.60,1.00,20,14,0,200,0,true,true\n");
	TestFalse(TEXT("Unknown Owner refused"), UAshDataSubsystem::ParseMoves(BadOwner, BadOwnerRows, BadOwnerError));
	TestTrue(TEXT("Unknown Owner error names the value"), BadOwnerError.Contains(TEXT("Nobody")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshMovesFilesTest,
	"System.Ashes.Data.Moves.Files",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshMovesFilesTest::RunTest(const FString& Parameters)
{
	// The real file loads: the seven player attacks from
	// document 02, plus the Husk and Coin-Eater moves (M1-19).
	const FString MovesPath = FPaths::ProjectDir() / TEXT("Data/moves.csv");
	TArray<FAshMoveRow> Moves;
	FString Error;
	TestTrue(TEXT("Data/moves.csv loads"), UAshDataSubsystem::LoadMovesFromFile(MovesPath, Moves, Error));
	TestEqual(TEXT("Eleven moves in Data/moves.csv"), Moves.Num(), 11);
	if (Moves.Num() == 11)
	{
		TestEqual(TEXT("Sword light 1 WindUp from file"), Moves[0].WindUp, 0.35f, 1e-4f);
		TestEqual(TEXT("Sword light 1 Active from file"), Moves[0].Active, 0.12f, 1e-4f);
		TestEqual(TEXT("Sword light 1 Recovery from file"), Moves[0].Recovery, 0.45f, 1e-4f);
		TestEqual(TEXT("Sword light 1 CancelAt from file"), Moves[0].CancelAt, 0.60f, 1e-4f);
		TestEqual(TEXT("Sword light 1 DamageMult from file"), Moves[0].DamageMult, 1.00f, 1e-4f);
		TestEqual(TEXT("Sword light 1 PoiseDamage from file"), Moves[0].PoiseDamage, 20.f, 1e-4f);
		TestEqual(TEXT("Sword light 1 StaminaCost from file"), Moves[0].StaminaCost, 14.f, 1e-4f);
		TestEqual(TEXT("Charged heavy DamageMult from file"), Moves[4].DamageMult, 2.30f, 1e-4f);
		TestEqual(TEXT("Charged heavy PoiseDamage from file"), Moves[4].PoiseDamage, 65.f, 1e-4f);
		TestEqual(TEXT("Jump attack WindUp is in air (0)"), Moves[6].WindUp, 0.f, 1e-4f);
		TestEqual(TEXT("Jump attack CancelAt is landing + 0.35"), Moves[6].CancelAt, 0.35f, 1e-4f);
		TestEqual(TEXT("Jump attack DamageMult from file"), Moves[6].DamageMult, 1.40f, 1e-4f);
		// The four enemy moves (M1-19): every one is an enemy
		// move with a wind-up of at least 0.4 seconds.
		for (int32 I = 7; I < 11; ++I)
		{
			TestTrue(TEXT("Enemy move is owned by Enemy"), Moves[I].Owner == TEXT("Enemy"));
			TestTrue(TEXT("Enemy move wind-up is at least 0.4 s"), Moves[I].WindUp >= 0.4f);
		}
		TestEqual(TEXT("Husk swipe MaxRange from file"), Moves[7].MaxRange, 200.f, 1e-4f);
		TestEqual(TEXT("Husk lunge MinRange from file"), Moves[8].MinRange, 150.f, 1e-4f);
		TestEqual(TEXT("Coin-Eater grab MaxRange from file"), Moves[9].MaxRange, 180.f, 1e-4f);
		TestEqual(TEXT("Coin-Eater sweep MaxRange from file"), Moves[10].MaxRange, 300.f, 1e-4f);
	}

	// LoadAll stores moves for lookup by Id.
	UGameInstance* GameInstance = NewObject<UGameInstance>();
	UAshDataSubsystem* Data = NewObject<UAshDataSubsystem>(GameInstance);
	TestTrue(TEXT("Subsystem instance created"), Data != nullptr);
	if (Data != nullptr)
	{
		TestTrue(TEXT("LoadAll succeeds"), Data->LoadAll());
		FAshMoveRow Move;
		TestTrue(TEXT("FindMove finds M_SwordHeavyCharged"), Data->FindMove(TEXT("M_SwordHeavyCharged"), Move));
		TestEqual(TEXT("Found move WindUp"), Move.WindUp, 1.15f, 1e-4f);
		FAshMoveRow Unknown;
		TestFalse(TEXT("FindMove refuses unknown Id"), Data->FindMove(TEXT("M_Nope"), Unknown));
		TestEqual(TEXT("Move count stored"), Data->GetMoves().Num(), 11);
	}
	return true;
}
