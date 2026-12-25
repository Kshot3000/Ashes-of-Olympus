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
