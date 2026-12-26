#include "AshPlayerCharacter.h"
#include "AshMath.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "AshLockOnComponent.h"
#include "AshKylixComponent.h"
#include "AshObolComponent.h"
#include "AshStatsComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"

namespace
{
const TCHAR* MappingContextPath = TEXT("/Game/Ashes/Input/IMC_Default.IMC_Default");
const TCHAR* MoveActionPath = TEXT("/Game/Ashes/Input/IA_Move.IA_Move");
const TCHAR* LookActionPath = TEXT("/Game/Ashes/Input/IA_Look.IA_Look");
const TCHAR* SprintActionPath = TEXT("/Game/Ashes/Input/IA_Sprint.IA_Sprint");
const TCHAR* JumpActionPath = TEXT("/Game/Ashes/Input/IA_Jump.IA_Jump");
const TCHAR* CrouchActionPath = TEXT("/Game/Ashes/Input/IA_Crouch.IA_Crouch");
} // namespace

AAshPlayerCharacter::AAshPlayerCharacter()
{
	LockOnComponent = CreateDefaultSubobject<UAshLockOnComponent>(TEXT("AshLockOn"));
	ObolComponent = CreateDefaultSubobject<UAshObolComponent>(TEXT("AshObols"));
	KylixComponent = CreateDefaultSubobject<UAshKylixComponent>(TEXT("AshKylix"));
	// The base constructor made the stats and combat components
	// before this one runs, so the Kylix can link to both here
	// and hold with no world.
	KylixComponent->SetStatsComponent(GetAshStatsComponent());
	KylixComponent->SetCombatComponent(GetAshCombatComponent());

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = CameraArmLength;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom);
	FollowCamera->bUsePawnControlRotation = true;

	// On APawn in 5.9: face the camera yaw, not pitch/roll.
	bUseControllerRotationYaw = true;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = WalkSpeed;
		Movement->JumpZVelocity = JumpVelocity;
	}
}

FVector AAshPlayerCharacter::ComputeMoveDirection(const FVector2D& Input, float YawDegrees)
{
	if (Input.IsNearlyZero(1e-4f))
	{
		return FVector::ZeroVector;
	}
	const FQuat Rotation(FRotator(0.f, YawDegrees, 0.f));
	const FVector Direction = Rotation.GetForwardVector() * Input.Y + Rotation.GetRightVector() * Input.X;
	return Direction.GetSafeNormal();
}

float AAshPlayerCharacter::GetMoveSpeed(bool bSprinting, bool bCrouched,
	float WalkSpeed, float SprintSpeed, float CrouchSpeed)
{
	return GetMoveSpeed(bSprinting, bCrouched, false, WalkSpeed, SprintSpeed, CrouchSpeed, 0.f);
}

float AAshPlayerCharacter::GetMoveSpeed(bool bSprinting, bool bCrouched, bool bDrinking,
	float WalkSpeed, float SprintSpeed, float CrouchSpeed, float DrinkSpeed)
{
	if (bCrouched)
	{
		return CrouchSpeed;
	}
	if (bDrinking)
	{
		return DrinkSpeed;
	}
	return bSprinting ? SprintSpeed : WalkSpeed;
}

bool AAshPlayerCharacter::TryDrink()
{
	if (KylixComponent == nullptr || !KylixComponent->TryDrink())
	{
		return false;
	}
	ApplyMovementSettings();
	return true;
}

bool AAshPlayerCharacter::IsDrinking() const
{
	return KylixComponent != nullptr && KylixComponent->IsDrinking();
}

void AAshPlayerCharacter::Move(const FVector2D& Input)
{
	if (Input.IsNearlyZero(1e-4f) || GetWorld() == nullptr)
	{
		return;
	}
	const float Yaw = Cast<APlayerController>(Controller) != nullptr ? Controller->GetControlRotation().Yaw : 0.f;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		// Unit direction, input length as magnitude: a half-tilted
		// stick moves at half speed. AddMovementInput is on APawn.
		AddMovementInput(ComputeMoveDirection(Input, Yaw), Input.Size());
	}
}

void AAshPlayerCharacter::Look(const FVector2D& Input)
{
	APlayerController* PlayerController = Cast<APlayerController>(Controller);
	if (PlayerController == nullptr || Input.IsNearlyZero(1e-4f))
	{
		return;
	}
	PlayerController->AddYawInput(Input.X);
	PlayerController->AddPitchInput(-Input.Y);
}

void AAshPlayerCharacter::SetSprinting(bool bInSprinting)
{
	if (bInSprinting && bCrouching)
	{
		// Sprinting stands the player up.
		bCrouching = false;
		ApplyCapsuleHeight();
	}
	bSprinting = bInSprinting;
	ApplyMovementSettings();
}

void AAshPlayerCharacter::SetCrouching(bool bInCrouching)
{
	if (bInCrouching == bCrouching)
	{
		return;
	}
	bCrouching = bInCrouching;
	if (bCrouching)
	{
		bSprinting = false;
	}
	ApplyCapsuleHeight();
	ApplyMovementSettings();
}

float AAshPlayerCharacter::GetNoiseDistanceM() const
{
	return UAshMath::NoiseDistanceM(bCrouching, bSprinting);
}

void AAshPlayerCharacter::TryJump()
{
	// Jump() only sets the pressed flag; the movement component
	// checks ground contact and jump counts at tick time.
	Jump();
}

void AAshPlayerCharacter::ApplyMovementSettings()
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = GetMoveSpeed(bSprinting, bCrouching, IsDrinking(),
			WalkSpeed, SprintSpeed, CrouchSpeed, DrinkSpeed);
		Movement->JumpZVelocity = JumpVelocity;
	}
}

void AAshPlayerCharacter::ApplyCapsuleHeight()
{
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCapsuleHalfHeight(
			bCrouching ? CrouchCapsuleHalfHeight : StandingCapsuleHalfHeight);
	}
}

int32 AAshPlayerCharacter::DropObolsOnDeath()
{
	return ObolComponent != nullptr ? ObolComponent->DropAllAt(GetActorLocation()) : 0;
}

void AAshPlayerCharacter::OnStatsDied()
{
	DropObolsOnDeath();
}

void AAshPlayerCharacter::BindKylixDrinkEnded()
{
	if (KylixComponent == nullptr)
	{
		return;
	}
	// Remove first: a second BindKylixDrinkEnded call must not
	// end a sip twice.
	KylixComponent->OnDrinkEnded.RemoveDynamic(this, &AAshPlayerCharacter::OnKylixDrinkEnded);
	KylixComponent->OnDrinkEnded.AddDynamic(this, &AAshPlayerCharacter::OnKylixDrinkEnded);
}

void AAshPlayerCharacter::OnKylixDrinkEnded(bool bHealed)
{
	(void)bHealed;
	ApplyMovementSettings();
}

void AAshPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	BindKylixDrinkEnded();
	ApplyMovementSettings();
	if (UAshStatsComponent* Stats = GetAshStatsComponent())
	{
		Stats->OnDied.AddDynamic(this, &AAshPlayerCharacter::OnStatsDied);
	}
}

void AAshPlayerCharacter::LoadDefaultInputAssets()
{
	if (DefaultMappingContext == nullptr)
	{
		DefaultMappingContext = LoadObject<UInputMappingContext>(nullptr, MappingContextPath);
	}
	if (MoveAction == nullptr)
	{
		MoveAction = LoadObject<UInputAction>(nullptr, MoveActionPath);
	}
	if (LookAction == nullptr)
	{
		LookAction = LoadObject<UInputAction>(nullptr, LookActionPath);
	}
	if (SprintAction == nullptr)
	{
		SprintAction = LoadObject<UInputAction>(nullptr, SprintActionPath);
	}
	if (JumpAction == nullptr)
	{
		JumpAction = LoadObject<UInputAction>(nullptr, JumpActionPath);
	}
	if (CrouchAction == nullptr)
	{
		CrouchAction = LoadObject<UInputAction>(nullptr, CrouchActionPath);
	}
}

void AAshPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	LoadDefaultInputAssets();

	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (DefaultMappingContext != nullptr)
		{
			if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
					ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
				}
				}
				}
				}

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (EnhancedInput == nullptr)
	{
		return;
	}
	if (MoveAction != nullptr)
	{
		EnhancedInput->BindActionValueLambda(MoveAction, ETriggerEvent::Triggered,
			[this](const FInputActionValue& Value) { Move(Value.Get<FVector2D>()); });
	}
	if (LookAction != nullptr)
	{
		EnhancedInput->BindActionValueLambda(LookAction, ETriggerEvent::Triggered,
			[this](const FInputActionValue& Value) { Look(Value.Get<FVector2D>()); });
	}
	if (SprintAction != nullptr)
	{
		EnhancedInput->BindActionValueLambda(SprintAction, ETriggerEvent::Triggered,
			[this](const FInputActionValue& Value) { SetSprinting(Value.Get<bool>()); });
		EnhancedInput->BindActionValueLambda(SprintAction, ETriggerEvent::Completed,
			[this](const FInputActionValue&) { SetSprinting(false); });
	}
	if (JumpAction != nullptr)
	{
		EnhancedInput->BindActionValueLambda(JumpAction, ETriggerEvent::Triggered,
			[this](const FInputActionValue&) { TryJump(); });
	}
	if (CrouchAction != nullptr)
	{
		EnhancedInput->BindActionValueLambda(CrouchAction, ETriggerEvent::Triggered,
			[this](const FInputActionValue& Value) { SetCrouching(Value.Get<bool>()); });
		EnhancedInput->BindActionValueLambda(CrouchAction, ETriggerEvent::Completed,
			[this](const FInputActionValue&) { SetCrouching(false); });
	}
}
