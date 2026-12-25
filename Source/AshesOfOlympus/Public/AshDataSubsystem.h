#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AshDataSubsystem.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogAshData, Log, All);

// One row of Data/weapons.csv. Numbers come from the CSV, never from C++.
USTRUCT(BlueprintType)
struct FAshWeaponRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere) FName Id;
	UPROPERTY(EditAnywhere) FString Name;
	UPROPERTY(EditAnywhere) FString Class;
	UPROPERTY(EditAnywhere) float Base = 0.f;
	UPROPERTY(EditAnywhere) float StrScale = 0.f;
	UPROPERTY(EditAnywhere) float SkillScale = 0.f;
	UPROPERTY(EditAnywhere) float DevScale = 0.f;
	UPROPERTY(EditAnywhere) float CunScale = 0.f;
	UPROPERTY(EditAnywhere) float TimeMult = 0.f;
	UPROPERTY(EditAnywhere) float PoiseMult = 0.f;
	UPROPERTY(EditAnywhere) float StaminaMult = 0.f;
	UPROPERTY(EditAnywhere) float ReachM = 0.f;
	UPROPERTY(EditAnywhere) float Weight = 0.f;
	UPROPERTY(EditAnywhere) FString Where;
};

// One row of Data/enemies.csv. Numbers come from the CSV, never from C++.
USTRUCT(BlueprintType)
struct FAshEnemyRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere) FName Id;
	UPROPERTY(EditAnywhere) FString Name;
	UPROPERTY(EditAnywhere) FString Region;
	UPROPERTY(EditAnywhere) FString Type;
	UPROPERTY(EditAnywhere) int32 HP = 0;
	UPROPERTY(EditAnywhere) int32 Defence = 0;
	UPROPERTY(EditAnywhere) int32 Poise = 0;
	UPROPERTY(EditAnywhere) int32 HitDamage = 0;
	UPROPERTY(EditAnywhere) int32 Obols = 0;
	UPROPERTY(EditAnywhere) int32 ExpectedLevel = 0;
	UPROPERTY(EditAnywhere) int32 ExpectedUpgrade = 0;
	UPROPERTY(EditAnywhere) int32 MinHits = 0;
	UPROPERTY(EditAnywhere) int32 MaxHits = 0;
};

// Loads and checks the CSV files in Data/ at startup. Bad data is a loud
// error: every failure reports the file, line, column and value concerned.
// The static Parse/Load functions take no engine state, so data errors are
// testable with graphics off; the instance stores the loaded rows by Id.
UCLASS()
class ASHESOFOLYMPUS_API UAshDataSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	void Initialize(FSubsystemCollectionBase& Collection) override;
	void Deinitialize() override;

	// Load Data/weapons.csv and Data/enemies.csv from the project folder.
	// On failure, GetLastError() holds the clear error and no partial
	// replacement of a previously loaded table happens.
	bool LoadAll();

	// Parse CSV text. On failure OutRows is left empty and OutError names
	// the file, line, column and value concerned.
	static bool ParseWeapons(const FString& CsvText, TArray<FAshWeaponRow>& OutRows, FString& OutError);
	static bool ParseEnemies(const FString& CsvText, TArray<FAshEnemyRow>& OutRows, FString& OutError);

	// Load a CSV file from disk. Same error contract as the Parse functions.
	static bool LoadWeaponsFromFile(const FString& Path, TArray<FAshWeaponRow>& OutRows, FString& OutError);
	static bool LoadEnemiesFromFile(const FString& Path, TArray<FAshEnemyRow>& OutRows, FString& OutError);

	// Parse CSV text and, on success only, replace the stored table.
	bool LoadWeaponsFromText(const FString& CsvText);
	bool LoadEnemiesFromText(const FString& CsvText);

	bool FindWeapon(FName Id, FAshWeaponRow& OutRow) const;
	bool FindEnemy(FName Id, FAshEnemyRow& OutRow) const;

	const TMap<FName, FAshWeaponRow>& GetWeapons() const { return Weapons; }
	const TMap<FName, FAshEnemyRow>& GetEnemies() const { return Enemies; }
	const FString& GetLastError() const { return LastError; }

private:
	TMap<FName, FAshWeaponRow> Weapons;
	TMap<FName, FAshEnemyRow> Enemies;
	FString LastError;
};
