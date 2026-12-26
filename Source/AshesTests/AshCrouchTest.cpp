#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshMath.h"
#include "AshPlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
AAshPlayerCharacter* MakePlayer()
{
	return NewObject<AAshPlayerCharacter>();
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshCrouchNoiseTest,
	"System.Ashes.Crouch.NoiseDistances",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshCrouchNoiseTest::RunTest(const FString& Parameters)
{
	// Document 02, "Enemies: shared rules": sound is heard at
	// sprinting 12 m, walking 5 m, crouching 1.5 m.
	TestEqual(TEXT("Walking noise distance"), UAshMath::NoiseDistanceM(false, false), 5.0f, 1e-4f);
	TestEqual(TEXT("Sprinting noise distance"), UAshMath::NoiseDistanceM(false, true), 12.0f, 1e-4f);
	TestEqual(TEXT("Crouching noise distance"), UAshMath::NoiseDistanceM(true, false), 1.5f, 1e-4f);
	// Crouching wins over sprinting: a crouched player makes the
	// crouch noise even if the sprint flag is still set.
	TestEqual(TEXT("Crouching beats sprinting"), UAshMath::NoiseDistanceM(true, true), 1.5f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshCrouchSightTest,
	"System.Ashes.Crouch.SightDistance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshCrouchSightTest::RunTest(const FString& Parameters)
{
	// Document 02: sight reaches 18 m. Document 09: tall wheat cuts
	// the distance at which a crouched player is seen by 60%, so
	// 40% of 18 m remains. Crouching alone, and wheat alone, cut
	// nothing: the documents give no other sight factor.
	TestEqual(TEXT("Plain sight distance"), UAshMath::SightDistanceM(false, false), 18.0f, 1e-4f);
	TestEqual(TEXT("Crouching alone cuts no sight"), UAshMath::SightDistanceM(true, false), 18.0f, 1e-4f);
	TestEqual(TEXT("Wheat alone cuts no sight"), UAshMath::SightDistanceM(false, true), 18.0f, 1e-4f);
	TestEqual(TEXT("Crouching in tall wheat"), UAshMath::SightDistanceM(true, true), 7.2f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshPlayerCrouchTest,
	"System.Ashes.Player.Crouch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshPlayerCrouchTest::RunTest(const FString& Parameters)
{
	AAshPlayerCharacter* Player = MakePlayer();
	UCharacterMovementComponent* Movement = Player->GetCharacterMovement();

	TestFalse(TEXT("Not crouching at start"), Player->IsCrouching());
	TestEqual(TEXT("Walking noise at start"), Player->GetNoiseDistanceM(), 5.0f, 1e-4f);

	// Crouching: slower (default crouch speed), shorter capsule,
	// and quieter.
	Player->SetCrouching(true);
	TestTrue(TEXT("Crouching held"), Player->IsCrouching());
	TestEqual(TEXT("Crouch speed applied"), Movement->MaxWalkSpeed, 160.f, 1e-4f);
	TestEqual(TEXT("Capsule shrinks when crouched"),
		Player->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), 60.f, 1e-4f);
	TestEqual(TEXT("Crouching noise"), Player->GetNoiseDistanceM(), 1.5f, 1e-4f);

	// Crouching again changes nothing.
	Player->SetCrouching(true);
	TestEqual(TEXT("Crouching twice keeps the speed"), Movement->MaxWalkSpeed, 160.f, 1e-4f);
	TestEqual(TEXT("Crouching twice keeps the capsule"),
		Player->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), 60.f, 1e-4f);

	// Standing back up restores walk speed and the full capsule.
	Player->SetCrouching(false);
	TestFalse(TEXT("Standing up"), Player->IsCrouching());
	TestEqual(TEXT("Walk speed restored"), Movement->MaxWalkSpeed, 320.f, 1e-4f);
	TestEqual(TEXT("Capsule restored"),
		Player->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), 90.f, 1e-4f);
	TestEqual(TEXT("Walking noise restored"), Player->GetNoiseDistanceM(), 5.0f, 1e-4f);

	// Crouching cancels a sprint, and sprinting stands the player up.
	Player->SetSprinting(true);
	Player->SetCrouching(true);
	TestFalse(TEXT("Crouching cancels sprint"), Player->IsSprinting());
	TestEqual(TEXT("Crouch speed after sprint"), Movement->MaxWalkSpeed, 160.f, 1e-4f);
	Player->SetSprinting(true);
	TestFalse(TEXT("Sprinting stands up"), Player->IsCrouching());
	TestEqual(TEXT("Sprint speed after crouch"), Movement->MaxWalkSpeed, 600.f, 1e-4f);
	TestEqual(TEXT("Capsule restored by sprinting"),
		Player->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), 90.f, 1e-4f);
	TestEqual(TEXT("Sprinting noise"), Player->GetNoiseDistanceM(), 12.0f, 1e-4f);

	// A custom crouch speed flows through ApplyMovementSettings.
	Player->SetSprinting(false);
	Player->CrouchSpeed = 200.f;
	Player->SetCrouching(true);
	TestEqual(TEXT("Custom crouch speed applied"), Movement->MaxWalkSpeed, 200.f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshPlayerCrouchMoveSpeedTest,
	"System.Ashes.Player.CrouchMoveSpeed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshPlayerCrouchMoveSpeedTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Walking speed"),
		AAshPlayerCharacter::GetMoveSpeed(false, false, 320.f, 600.f, 160.f), 320.f, 1e-4f);
	TestEqual(TEXT("Sprinting speed"),
		AAshPlayerCharacter::GetMoveSpeed(true, false, 320.f, 600.f, 160.f), 600.f, 1e-4f);
	TestEqual(TEXT("Crouching speed"),
		AAshPlayerCharacter::GetMoveSpeed(false, true, 320.f, 600.f, 160.f), 160.f, 1e-4f);
	TestEqual(TEXT("Crouching wins over sprinting in the speed table"),
		AAshPlayerCharacter::GetMoveSpeed(true, true, 320.f, 600.f, 160.f), 160.f, 1e-4f);
	return true;
}
