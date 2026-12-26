#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshGameMode.h"
#include "AshPlayerCharacter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshGameModeTest,
	"System.Ashes.GameMode.DefaultPawn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshGameModeTest::RunTest(const FString& Parameters)
{
	// NewObject runs the constructor, so DefaultPawnClass is set even
	// without a world; GetDefaultPawnClassForController is null-safe.
	AAshGameMode* GameMode = NewObject<AAshGameMode>();
	TestEqual(TEXT("Default pawn is the player character"),
		GameMode->GetDefaultPawnClassForController(nullptr),
		AAshPlayerCharacter::StaticClass());
	return true;
}
