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

// One row of Data/moves.csv. Fields follow the "Key data row" in
// document 05, plus Id and Owner so the loader can tell player moves
// (which may wind up in under 0.4 seconds) from enemy moves (which
// may not). Ranges are in cm; times in seconds. DamageMult is a
// fraction of weapon damage (1.00 = 100% in document 02). The jump
// attack's wind-up is "in air" and its cancel point "landing + 0.35"
// in document 02, encoded as 0.00 and 0.35 respectively.
USTRUCT(BlueprintType)
struct FAshMoveRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere) FName Id;
	UPROPERTY(EditAnywhere) FString Owner;
	UPROPERTY(EditAnywhere) FString Name;
	UPROPERTY(EditAnywhere) FName AnimTag;
	UPROPERTY(EditAnywhere) float WindUp = 0.4f;
	UPROPERTY(EditAnywhere) float Active = 0.12f;
	UPROPERTY(EditAnywhere) float Recovery = 0.5f;
	UPROPERTY(EditAnywhere) float CancelAt = 0.7f;
	UPROPERTY(EditAnywhere) float DamageMult = 1.f;
	UPROPERTY(EditAnywhere) float PoiseDamage = 20.f;
	UPROPERTY(EditAnywhere) float StaminaCost = 14.f;
	UPROPERTY(EditAnywhere) float MinRange = 0.f;
	UPROPERTY(EditAnywhere) float MaxRange = 200.f;   // cm
	UPROPERTY(EditAnywhere) float Cooldown = 0.f;
	UPROPERTY(EditAnywhere) bool bCanBeGuarded = true;
	UPROPERTY(EditAnywhere) bool bCanBeParried = true;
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

	// Load Data/weapons.csv, Data/enemies.csv and Data/moves.csv from
	// the project folder. On failure, GetLastError() holds the clear
	// error and no partial replacement of a previously loaded table
	// happens.
	bool LoadAll();

	// Parse CSV text. On failure OutRows is left empty and OutError names
	// the file, line, column and value concerned.
	static bool ParseWeapons(const FString& CsvText, TArray<FAshWeaponRow>& OutRows, FString& OutError);
	static bool ParseEnemies(const FString& CsvText, TArray<FAshEnemyRow>& OutRows, FString& OutError);
	static bool ParseMoves(const FString& CsvText, TArray<FAshMoveRow>& OutRows, FString& OutError);

	// Load a CSV file from disk. Same error contract as the Parse functions.
	static bool LoadWeaponsFromFile(const FString& Path, TArray<FAshWeaponRow>& OutRows, FString& OutError);
	static bool LoadEnemiesFromFile(const FString& Path, TArray<FAshEnemyRow>& OutRows, FString& OutError);
	static bool LoadMovesFromFile(const FString& Path, TArray<FAshMoveRow>& OutRows, FString& OutError);

	// Parse CSV text and, on success only, replace the stored table.
	bool LoadWeaponsFromText(const FString& CsvText);
	bool LoadEnemiesFromText(const FString& CsvText);
	bool LoadMovesFromText(const FString& CsvText);

	bool FindWeapon(FName Id, FAshWeaponRow& OutRow) const;
	bool FindEnemy(FName Id, FAshEnemyRow& OutRow) const;
	bool FindMove(FName Id, FAshMoveRow& OutRow) const;

	const TMap<FName, FAshWeaponRow>& GetWeapons() const { return Weapons; }
	const TMap<FName, FAshEnemyRow>& GetEnemies() const { return Enemies; }
	const TMap<FName, FAshMoveRow>& GetMoves() const { return Moves; }
	const FString& GetLastError() const { return LastError; }

private:
	TMap<FName, FAshWeaponRow> Weapons;
	TMap<FName, FAshEnemyRow> Enemies;
	TMap<FName, FAshMoveRow> Moves;
	FString LastError;
};
