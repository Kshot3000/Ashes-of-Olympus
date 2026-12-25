#include "AshDataSubsystem.h"

#include "Misc/DefaultValueHelper.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY(LogAshData);

namespace
{
// One non-empty data row, with its 1-based line number in the source text.
struct FCsvDataRow
{
	int32 LineNumber = 0;
	TArray<FString> Fields;
};

// A CSV text split into a header (column name -> field index) and data rows.
struct FCsvTable
{
	TMap<FString, int32> ColumnIndex;
	TArray<FCsvDataRow> Rows;
};

// Split one CSV line, honouring double-quoted fields: commas inside quotes
// do not split, and "" inside quotes is one literal quote.
TArray<FString> SplitCsvLine(const FString& Line)
{
	TArray<FString> Fields;
	FString Current;
	bool bInQuotes = false;
	for (int32 I = 0; I < Line.Len(); ++I)
	{
		const TCHAR C = Line[I];
		if (bInQuotes)
		{
			if (C == TEXT('"'))
			{
				if (I + 1 < Line.Len() && Line[I + 1] == TEXT('"'))
				{
					Current += TEXT('"');
					++I;
				}
				else
				{
					bInQuotes = false;
				}
			}
			else
			{
				Current += C;
			}
		}
		else if (C == TEXT('"'))
		{
			bInQuotes = true;
		}
		else if (C == TEXT(','))
		{
			Fields.Add(Current.TrimStartAndEnd());
			Current.Reset();
		}
		else
		{
			Current += C;
		}
	}
	Fields.Add(Current.TrimStartAndEnd());
	return Fields;
}

// Split CSV text into a header plus data rows, checking that every required
// column is present and every row has the header's field count. On failure
// OutError names the file, line and column concerned.
bool BuildCsvTable(const FString& CsvText, const TCHAR* SourceLabel,
	const TArray<const TCHAR*>& RequiredColumns, FCsvTable& OutTable, FString& OutError)
{
	OutTable = FCsvTable();
	OutError.Reset();

	TArray<FString> Lines;
	// Keep empty lines so reported line numbers match the source text.
	CsvText.ParseIntoArray(Lines, TEXT("\n"), false);
	int32 HeaderIndex = -1;
	for (int32 I = 0; I < Lines.Num(); ++I)
	{
		if (!Lines[I].TrimStartAndEnd().IsEmpty())
		{
			HeaderIndex = I;
			break;
		}
	}
	if (HeaderIndex < 0)
	{
		OutError = FString::Printf(TEXT("%s: empty file: no header row"), SourceLabel);
		return false;
	}

	FString HeaderLine = Lines[HeaderIndex];
	HeaderLine.TrimEndInline();
	const TArray<FString> Header = SplitCsvLine(HeaderLine);
	for (int32 I = 0; I < Header.Num(); ++I)
	{
		if (Header[I].IsEmpty())
		{
			OutError = FString::Printf(TEXT("%s:%d: empty column name in header"), SourceLabel, HeaderIndex + 1);
			return false;
		}
		if (OutTable.ColumnIndex.Contains(Header[I]))
		{
			OutError = FString::Printf(TEXT("%s:%d: duplicate column '%s' in header"), SourceLabel, HeaderIndex + 1, *Header[I]);
			return false;
		}
		OutTable.ColumnIndex.Add(Header[I], I);
	}
	for (const TCHAR* Required : RequiredColumns)
	{
		if (!OutTable.ColumnIndex.Contains(FString(Required)))
		{
			OutError = FString::Printf(TEXT("%s: missing column '%s'"), SourceLabel, Required);
			return false;
		}
	}

	for (int32 I = HeaderIndex + 1; I < Lines.Num(); ++I)
	{
		if (Lines[I].TrimStartAndEnd().IsEmpty())
		{
			continue;
		}
		FCsvDataRow Row;
		Row.LineNumber = I + 1;
		FString DataLine = Lines[I];
		DataLine.TrimEndInline();
		Row.Fields = SplitCsvLine(DataLine);
		if (Row.Fields.Num() != Header.Num())
		{
			OutError = FString::Printf(TEXT("%s:%d: expected %d fields, got %d"),
				SourceLabel, Row.LineNumber, Header.Num(), Row.Fields.Num());
			return false;
		}
		OutTable.Rows.Add(MoveTemp(Row));
	}
	return true;
}

const FString& FieldOf(const FCsvTable& Table, const FCsvDataRow& Row, const TCHAR* Column)
{
	return Row.Fields[Table.ColumnIndex.FindRef(FString(Column))];
}

bool ParseFloatField(const FCsvTable& Table, const FCsvDataRow& Row, const TCHAR* Column,
	const TCHAR* SourceLabel, float& OutValue, FString& OutError)
{
	const FString& Text = FieldOf(Table, Row, Column);
	if (Text.IsEmpty() || !FDefaultValueHelper::ParseFloat(Text, OutValue))
	{
		OutError = FString::Printf(TEXT("%s:%d: bad number for '%s': '%s'"),
			SourceLabel, Row.LineNumber, Column, *Text);
		return false;
	}
	return true;
}

bool ParseIntField(const FCsvTable& Table, const FCsvDataRow& Row, const TCHAR* Column,
	const TCHAR* SourceLabel, int32& OutValue, FString& OutError)
{
	const FString& Text = FieldOf(Table, Row, Column);
	if (Text.IsEmpty() || !FDefaultValueHelper::ParseInt(Text, OutValue))
	{
		OutError = FString::Printf(TEXT("%s:%d: bad number for '%s': '%s'"),
			SourceLabel, Row.LineNumber, Column, *Text);
		return false;
	}
	return true;
}

// Record a row's Id, refusing empty and duplicate Ids with a clear error.
bool ClaimId(TMap<FName, int32>& SeenLines, const FString& IdText, int32 LineNumber,
	const TCHAR* SourceLabel, FName& OutId, FString& OutError)
{
	if (IdText.IsEmpty())
	{
		OutError = FString::Printf(TEXT("%s:%d: empty Id"), SourceLabel, LineNumber);
		return false;
	}
	OutId = FName(*IdText);
	if (const int32* FirstLine = SeenLines.Find(OutId))
	{
		OutError = FString::Printf(TEXT("%s:%d: duplicate Id '%s' (first seen on line %d)"),
			SourceLabel, LineNumber, *IdText, *FirstLine);
		return false;
	}
	SeenLines.Add(OutId, LineNumber);
	return true;
}

bool LoadCsvFile(const FString& Path, FString& OutText, FString& OutError)
{
	if (!FFileHelper::LoadFileToString(OutText, *Path))
	{
		OutError = FString::Printf(TEXT("cannot open file '%s'"), *Path);
		return false;
	}
	return true;
}
} // namespace

void UAshDataSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	LoadAll();
}

void UAshDataSubsystem::Deinitialize()
{
	Weapons.Reset();
	Enemies.Reset();
	LastError.Reset();
}

bool UAshDataSubsystem::LoadAll()
{
	LastError.Reset();
	const FString DataDir = FPaths::Combine(FPaths::ProjectDir(), TEXT("Data"));

	TArray<FAshWeaponRow> LoadedWeapons;
	FString Error;
	if (!LoadWeaponsFromFile(FPaths::Combine(DataDir, TEXT("weapons.csv")), LoadedWeapons, Error))
	{
		LastError = Error;
		UE_LOG(LogAshData, Error, TEXT("UAshDataSubsystem: %s"), *LastError);
		return false;
	}
	TArray<FAshEnemyRow> LoadedEnemies;
	if (!LoadEnemiesFromFile(FPaths::Combine(DataDir, TEXT("enemies.csv")), LoadedEnemies, Error))
	{
		LastError = Error;
		UE_LOG(LogAshData, Error, TEXT("UAshDataSubsystem: %s"), *LastError);
		return false;
	}

	Weapons.Reset();
	for (const FAshWeaponRow& Row : LoadedWeapons)
	{
		Weapons.Add(Row.Id, Row);
	}
	Enemies.Reset();
	for (const FAshEnemyRow& Row : LoadedEnemies)
	{
		Enemies.Add(Row.Id, Row);
	}
	return true;
}

bool UAshDataSubsystem::ParseWeapons(const FString& CsvText, TArray<FAshWeaponRow>& OutRows, FString& OutError)
{
	OutRows.Reset();
	OutError.Reset();

	FCsvTable Table;
	static const TArray<const TCHAR*> Required = {
		TEXT("Id"), TEXT("Name"), TEXT("Class"), TEXT("Base"), TEXT("StrScale"),
		TEXT("SkillScale"), TEXT("DevScale"), TEXT("CunScale"), TEXT("TimeMult"),
		TEXT("PoiseMult"), TEXT("StaminaMult"), TEXT("ReachM"), TEXT("Weight"), TEXT("Where")};
	if (!BuildCsvTable(CsvText, TEXT("weapons.csv"), Required, Table, OutError))
	{
		return false;
	}

	TArray<FAshWeaponRow> Parsed;
	TMap<FName, int32> SeenLines;
	for (const FCsvDataRow& Row : Table.Rows)
	{
		FAshWeaponRow ParsedRow;
		if (!ClaimId(SeenLines, FieldOf(Table, Row, TEXT("Id")), Row.LineNumber,
				TEXT("weapons.csv"), ParsedRow.Id, OutError))
		{
			return false;
		}
		ParsedRow.Name = FieldOf(Table, Row, TEXT("Name"));
		ParsedRow.Class = FieldOf(Table, Row, TEXT("Class"));
		if (!ParseFloatField(Table, Row, TEXT("Base"), TEXT("weapons.csv"), ParsedRow.Base, OutError)
			|| !ParseFloatField(Table, Row, TEXT("StrScale"), TEXT("weapons.csv"), ParsedRow.StrScale, OutError)
			|| !ParseFloatField(Table, Row, TEXT("SkillScale"), TEXT("weapons.csv"), ParsedRow.SkillScale, OutError)
			|| !ParseFloatField(Table, Row, TEXT("DevScale"), TEXT("weapons.csv"), ParsedRow.DevScale, OutError)
			|| !ParseFloatField(Table, Row, TEXT("CunScale"), TEXT("weapons.csv"), ParsedRow.CunScale, OutError)
			|| !ParseFloatField(Table, Row, TEXT("TimeMult"), TEXT("weapons.csv"), ParsedRow.TimeMult, OutError)
			|| !ParseFloatField(Table, Row, TEXT("PoiseMult"), TEXT("weapons.csv"), ParsedRow.PoiseMult, OutError)
			|| !ParseFloatField(Table, Row, TEXT("StaminaMult"), TEXT("weapons.csv"), ParsedRow.StaminaMult, OutError)
			|| !ParseFloatField(Table, Row, TEXT("ReachM"), TEXT("weapons.csv"), ParsedRow.ReachM, OutError)
			|| !ParseFloatField(Table, Row, TEXT("Weight"), TEXT("weapons.csv"), ParsedRow.Weight, OutError))
		{
			return false;
		}
		ParsedRow.Where = FieldOf(Table, Row, TEXT("Where"));
		Parsed.Add(ParsedRow);
	}
	OutRows = MoveTemp(Parsed);
	return true;
}

bool UAshDataSubsystem::ParseEnemies(const FString& CsvText, TArray<FAshEnemyRow>& OutRows, FString& OutError)
{
	OutRows.Reset();
	OutError.Reset();

	FCsvTable Table;
	static const TArray<const TCHAR*> Required = {
		TEXT("Id"), TEXT("Name"), TEXT("Region"), TEXT("Type"), TEXT("HP"),
		TEXT("Defence"), TEXT("Poise"), TEXT("HitDamage"), TEXT("Obols"),
		TEXT("ExpectedLevel"), TEXT("ExpectedUpgrade"), TEXT("MinHits"), TEXT("MaxHits")};
	if (!BuildCsvTable(CsvText, TEXT("enemies.csv"), Required, Table, OutError))
	{
		return false;
	}

	TArray<FAshEnemyRow> Parsed;
	TMap<FName, int32> SeenLines;
	for (const FCsvDataRow& Row : Table.Rows)
	{
		FAshEnemyRow ParsedRow;
		if (!ClaimId(SeenLines, FieldOf(Table, Row, TEXT("Id")), Row.LineNumber,
				TEXT("enemies.csv"), ParsedRow.Id, OutError))
		{
			return false;
		}
		ParsedRow.Name = FieldOf(Table, Row, TEXT("Name"));
		ParsedRow.Region = FieldOf(Table, Row, TEXT("Region"));
		ParsedRow.Type = FieldOf(Table, Row, TEXT("Type"));
		if (!ParseIntField(Table, Row, TEXT("HP"), TEXT("enemies.csv"), ParsedRow.HP, OutError)
			|| !ParseIntField(Table, Row, TEXT("Defence"), TEXT("enemies.csv"), ParsedRow.Defence, OutError)
			|| !ParseIntField(Table, Row, TEXT("Poise"), TEXT("enemies.csv"), ParsedRow.Poise, OutError)
			|| !ParseIntField(Table, Row, TEXT("HitDamage"), TEXT("enemies.csv"), ParsedRow.HitDamage, OutError)
			|| !ParseIntField(Table, Row, TEXT("Obols"), TEXT("enemies.csv"), ParsedRow.Obols, OutError)
			|| !ParseIntField(Table, Row, TEXT("ExpectedLevel"), TEXT("enemies.csv"), ParsedRow.ExpectedLevel, OutError)
			|| !ParseIntField(Table, Row, TEXT("ExpectedUpgrade"), TEXT("enemies.csv"), ParsedRow.ExpectedUpgrade, OutError)
			|| !ParseIntField(Table, Row, TEXT("MinHits"), TEXT("enemies.csv"), ParsedRow.MinHits, OutError)
			|| !ParseIntField(Table, Row, TEXT("MaxHits"), TEXT("enemies.csv"), ParsedRow.MaxHits, OutError))
		{
			return false;
		}
		Parsed.Add(ParsedRow);
	}
	OutRows = MoveTemp(Parsed);
	return true;
}

bool UAshDataSubsystem::LoadWeaponsFromFile(const FString& Path, TArray<FAshWeaponRow>& OutRows, FString& OutError)
{
	OutRows.Reset();
	OutError.Reset();
	FString CsvText;
	if (!LoadCsvFile(Path, CsvText, OutError))
	{
		return false;
	}
	return ParseWeapons(CsvText, OutRows, OutError);
}

bool UAshDataSubsystem::LoadEnemiesFromFile(const FString& Path, TArray<FAshEnemyRow>& OutRows, FString& OutError)
{
	OutRows.Reset();
	OutError.Reset();
	FString CsvText;
	if (!LoadCsvFile(Path, CsvText, OutError))
	{
		return false;
	}
	return ParseEnemies(CsvText, OutRows, OutError);
}

bool UAshDataSubsystem::LoadWeaponsFromText(const FString& CsvText)
{
	TArray<FAshWeaponRow> Parsed;
	FString Error;
	if (!ParseWeapons(CsvText, Parsed, Error))
	{
		LastError = Error;
		UE_LOG(LogAshData, Error, TEXT("UAshDataSubsystem: %s"), *LastError);
		return false;
	}
	Weapons.Reset();
	for (const FAshWeaponRow& Row : Parsed)
	{
		Weapons.Add(Row.Id, Row);
	}
	LastError.Reset();
	return true;
}

bool UAshDataSubsystem::LoadEnemiesFromText(const FString& CsvText)
{
	TArray<FAshEnemyRow> Parsed;
	FString Error;
	if (!ParseEnemies(CsvText, Parsed, Error))
	{
		LastError = Error;
		UE_LOG(LogAshData, Error, TEXT("UAshDataSubsystem: %s"), *LastError);
		return false;
	}
	Enemies.Reset();
	for (const FAshEnemyRow& Row : Parsed)
	{
		Enemies.Add(Row.Id, Row);
	}
	LastError.Reset();
	return true;
}

bool UAshDataSubsystem::FindWeapon(FName Id, FAshWeaponRow& OutRow) const
{
	const FAshWeaponRow* Found = Weapons.Find(Id);
	if (Found == nullptr)
	{
		return false;
	}
	OutRow = *Found;
	return true;
}

bool UAshDataSubsystem::FindEnemy(FName Id, FAshEnemyRow& OutRow) const
{
	const FAshEnemyRow* Found = Enemies.Find(Id);
	if (Found == nullptr)
	{
		return false;
	}
	OutRow = *Found;
	return true;
}
