#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshPlayerCharacter.h"
#include "AshCombatComponent.h"
#include "AshStatsComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/SpringArmComponent.h"

namespace
{
// NewObject runs the constructors, so the subobjects exist even
// without a world; only things that need a world (AddMovementInput,
// a controller) are not exercised here.
AAshPlayerCharacter* MakePlayer()
{
	return NewObject<AAshPlayerCharacter>();
}

bool VecNear(const FVector& A, const FVector& B)
{
	return A.Equals(B, 1e-4f);
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshPlayerCharacterWiringTest,
	"System.Ashes.Player.Wiring",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshPlayerCharacterWiringTest::RunTest(const FString& Parameters)
{
	AAshPlayerCharacter* Player = MakePlayer();

	TestNotNull(TEXT("Stats component created"), Player->GetAshStatsComponent());
	TestNotNull(TEXT("Combat component created"), Player->GetAshCombatComponent());
	TestEqual(TEXT("Combat linked to stats"), Player->GetAshCombatComponent()->GetStatsComponent(),
		Player->GetAshStatsComponent());
	TestNotNull(TEXT("Camera boom created"), Player->CameraBoom.Get());
	TestNotNull(TEXT("Follow camera created"), Player->FollowCamera.Get());
	TestEqual(TEXT("Camera arm length is the default"), Player->CameraBoom->TargetArmLength, 400.f, 1e-4f);
	TestNotNull(TEXT("Movement component present"), Player->GetCharacterMovement());
	TestEqual(TEXT("Capsule radius is 42 cm"), Player->GetCapsuleComponent()->GetUnscaledCapsuleRadius(), 42.f, 1e-4f);
	TestEqual(TEXT("Capsule half height is 90 cm (1.8 m tall)"), Player->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), 90.f, 1e-4f);
	TestFalse(TEXT("Not sprinting at start"), Player->IsSprinting());
	TestEqual(TEXT("Default walk speed applied"), Player->GetCharacterMovement()->MaxWalkSpeed, 320.f, 1e-4f);
	TestEqual(TEXT("Default jump velocity applied"),	Player->GetCharacterMovement()->JumpZVelocity, 700.f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshPlayerCharacterMovementMathTest,
	"System.Ashes.Player.MovementMath",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshPlayerCharacterMovementMathTest::RunTest(const FString& Parameters)
{
	// Yaw 0: forward is +X, right is +Y.
	TestTrue(TEXT("Yaw 0 forward"), VecNear(AAshPlayerCharacter::ComputeMoveDirection(FVector2D(0.f, 1.f), 0.f), FVector(1.f, 0.f, 0.f)));
	TestTrue(TEXT("Yaw 0 right"), VecNear(AAshPlayerCharacter::ComputeMoveDirection(FVector2D(1.f, 0.f), 0.f), FVector(0.f, 1.f, 0.f)));
	TestTrue(TEXT("Yaw 0 back"), VecNear(AAshPlayerCharacter::ComputeMoveDirection(FVector2D(0.f, -1.f), 0.f), FVector(-1.f, 0.f, 0.f)));
	// Yaw 90 faces +Y; the right vector rotates with it.
	TestTrue(TEXT("Yaw 90 forward"), VecNear(AAshPlayerCharacter::ComputeMoveDirection(FVector2D(0.f, 1.f), 90.f), FVector(0.f, 1.f, 0.f)));
	TestTrue(TEXT("Yaw 90 right"), VecNear(AAshPlayerCharacter::ComputeMoveDirection(FVector2D(1.f, 0.f), 90.f), FVector(-1.f, 0.f, 0.f)));
	// Diagonal input normalises to unit length.
	TestEqual(TEXT("Diagonal is unit length"), (float)AAshPlayerCharacter::ComputeMoveDirection(FVector2D(1.f, 1.f), 0.f).Size(), 1.f, 1e-4f);
	TestTrue(TEXT("Zero input stays zero"), VecNear(AAshPlayerCharacter::ComputeMoveDirection(FVector2D(0.f, 0.f), 45.f), FVector::ZeroVector));

	TestEqual(TEXT("Walking speed"), AAshPlayerCharacter::GetMoveSpeed(false, false, 320.f, 600.f, 160.f), 320.f, 1e-4f);
	TestEqual(TEXT("Sprinting speed"), AAshPlayerCharacter::GetMoveSpeed(true, false, 320.f, 600.f, 160.f), 600.f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshPlayerCharacterSprintJumpTest,
	"System.Ashes.Player.SprintAndJump",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshPlayerCharacterSprintJumpTest::RunTest(const FString& Parameters)
{
	AAshPlayerCharacter* Player = MakePlayer();
	UCharacterMovementComponent* Movement = Player->GetCharacterMovement();

	Player->SetSprinting(true);
	TestTrue(TEXT("Sprint held"), Player->IsSprinting());
	TestEqual(TEXT("Sprint speed applied"), Movement->MaxWalkSpeed, 600.f, 1e-4f);
	Player->SetSprinting(false);
	TestFalse(TEXT("Sprint released"), Player->IsSprinting());
	TestEqual(TEXT("Walk speed restored"), Movement->MaxWalkSpeed, 320.f, 1e-4f);

	// A custom sprint speed flows through ApplyMovementSettings.
	Player->SprintSpeed = 500.f;
	Player->SetSprinting(true);
	TestEqual(TEXT("Custom sprint speed applied"), Movement->MaxWalkSpeed, 500.f, 1e-4f);

	// TryJump sets the jump flag; the movement component decides
	// on ground contact at tick time.
	TestFalse(TEXT("Jump not pressed before TryJump"), Player->bPressedJump != 0);
	Player->TryJump();
	TestTrue(TEXT("TryJump sets the jump flag"), Player->bPressedJump != 0);
	return true;
}
