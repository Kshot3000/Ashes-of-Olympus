#pragma once

#include "CoreMinimal.h"
#include "AshCharacterBase.h"
#include "AshPlayerCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UAshLockOnComponent;
class UAshObolComponent;
class USpringArmComponent;

// The player: camera on a spring arm and Enhanced Input, on top of
// AAshCharacterBase's stats and combat components (document 05).
// Controls are document 02: Move / camera on WASD + mouse and the
// left / right sticks, sprint held on Space / B, jump on F / A,
// crouch held on C / L3. The mapping context and actions load from
// /Game/Ashes/Input by path when no asset is assigned, so a level
// only needs the character. Walk, sprint, crouch and jump speeds
// are EditAnywhere defaults: document 02 gives no movement speeds,
// so these are starting values, tunable without recompiling.
// Crouching is slower, shrinks the capsule (harder to see) and
// drops the noise distance to 1.5 m (document 02).
UCLASS()
class ASHESOFOLYMPUS_API AAshPlayerCharacter : public AAshCharacterBase
{
	GENERATED_BODY()

public:
	AAshPlayerCharacter();

	UAshLockOnComponent* GetAshLockOnComponent() const { return LockOnComponent; }
	UAshObolComponent* GetAshObolComponent() const { return ObolComponent; }

	// Drop every carried obol at the current actor location
	// and return how many dropped (document 02, M1-21). The
	// OnDied handler calls this when health reaches zero;
	// calling it directly is what tests use with no world.
	int32 DropObolsOnDeath();

	// Camera-relative movement: the input is (right, forward) and
	// the yaw is the controller's. Returns a unit direction in the
	// ground plane (zero for a near-zero input); Move() passes the
	// input's length through as the magnitude, so an analogue stick
	// can walk slowly.
	static FVector ComputeMoveDirection(const FVector2D& Input, float YawDegrees);
	// Crouching wins over sprinting, sprinting over walking.
	static float GetMoveSpeed(bool bSprinting, bool bCrouched,
		float WalkSpeed, float SprintSpeed, float CrouchSpeed);

	// Input handlers (bound in SetupPlayerInputComponent). Move
	// feeds the movement component; Look turns the controller;
	// SetSprinting holds the run state and re-applies the speed;
	// TryJump sets the jump flag and the movement component
	// decides whether the ground allows it. SetCrouching holds
	// the crouch state: it cancels a sprint, applies the crouch
	// speed and shrinks the capsule. Sprinting stands the player
	// up again.
	void Move(const FVector2D& Input);
	void Look(const FVector2D& Input);
	void SetSprinting(bool bSprinting);
	bool IsSprinting() const { return bSprinting; }
	void SetCrouching(bool bCrouching);
	bool IsCrouching() const { return bCrouching; }
	void TryJump();

	// How far enemies hear this player, from UAshMath: 1.5 m
	// crouching, 12 m sprinting, 5 m walking.
	float GetNoiseDistanceM() const;

	// Push Walk/Sprint speed and JumpVelocity onto the movement
	// component from the current settings. Safe with no world.
	void ApplyMovementSettings();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ashes")
	TObjectPtr<UAshLockOnComponent> LockOnComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ashes")
	TObjectPtr<UAshObolComponent> ObolComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float WalkSpeed = 320.f; // cm/s

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float SprintSpeed = 600.f; // cm/s

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float CrouchSpeed = 160.f; // cm/s

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float StandingCapsuleHalfHeight = 90.f; // cm

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float CrouchCapsuleHalfHeight = 60.f; // cm

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float JumpVelocity = 700.f; // cm/s

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float CameraArmLength = 400.f; // cm

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> CrouchAction;

protected:
	void BeginPlay() override;
	void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

private:
	void LoadDefaultInputAssets();
	// OnDied handler: drop the carried obols where the
	// player fell. Bound once in BeginPlay.
	UFUNCTION()
	void OnStatsDied();
	// Resize the capsule for the current crouch state, directly,
	// so it holds with no world and no movement tick. Safe with
	// no capsule.
	void ApplyCapsuleHeight();

	bool bSprinting = false;
	bool bCrouching = false;
};
