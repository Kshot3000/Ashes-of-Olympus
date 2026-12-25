#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshesSanityTest,
	"System.Ashes.Sanity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshesSanityTest::RunTest(const FString& Parameters)
{
	// Sanity check that the test harness itself runs: arithmetic and string basics.
	TestTrue(TEXT("1 + 1 == 2"), 1 + 1 == 2);
	TestTrue(TEXT("FString equality works"), FString(TEXT("Ashes")) == FString(TEXT("Ashes")));
	return true;
}
