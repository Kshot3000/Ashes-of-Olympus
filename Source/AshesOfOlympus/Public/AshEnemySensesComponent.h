#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AshEnemySensesComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAshAlertChanged, bool, bAlerted);

// One target as reported to the senses. The world query that
// fills these in (line-of-sight trace) is a character concern;
// the component itself works on plain data, so sight, hearing,
// home and giving up run with graphics off, like the rest of
// combat (document 05: AAshEnemyCharacter / AAshAIController
// own senses and home position).
USTRUCT(BlueprintType)
struct FAshSenseTarget
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere)
	bool bCrouched = false;

	UPROPERTY(EditAnywhere)
	bool bSprinting = false;

	UPROPERTY(EditAnywhere)
	bool bInTallWheat = false;

	UPROPERTY(EditAnywhere)
	bool bHasLineOfSight = true;
};

// Enemy senses, home and giving up (document 02, "Enemies:
// shared rules"): sight is a 100-degree cone (50 degrees either
// side of the facing) reaching UAshMath::SightDistanceM (18 m,
// 7.2 m crouched in tall wheat) and needs line of sight; sound
// is heard at UAshMath::NoiseDistanceM (sprinting 12 m, walking
// 5 m, crouching 1.5 m) in every direction and needs no line of
// sight. Sense() alerts on either sense and remembers the last
// known location; Advance() gives up after GiveUpTimeSeconds
// (8 s) without contact, or once the enemy is past
// HomeRadiusCm (40 m) from home. Range and cone edges are
// inclusive; the home edge is not (still alerted at 40 m, given
// up at 40 m and beyond). OnAlertChanged fires once per
// change, on alerting and on giving up. TickComponent forwards
// to Advance.
UCLASS()
class ASHESOFOLYMPUS_API UAshEnemySensesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAshEnemySensesComponent();

	// The enemy's own state the checks measure from. A
	// near-zero facing keeps the previous facing.
	void SetEnemyState(const FVector& InLocation, const FVector& InFacing);

	// The home the give-up radius is measured from. Until this
	// is called, only the time rule can give the enemy up.
	void SetHomeLocation(const FVector& InLocation);
	FVector GetHomeLocation() const { return HomeLocation; }
	bool HasHome() const { return bHasHome; }

	// Pure checks against the state set by SetEnemyState.
	// Sight needs line of sight and the cone; hearing needs
	// neither.
	bool IsVisible(const FAshSenseTarget& Target) const;
	bool IsAudible(const FAshSenseTarget& Target) const;

	// Returns true when the target is seen or heard. A sensed
	// target alerts the enemy (once), updates the last known
	// location and resets the no-contact clock. A missed sense
	// changes nothing, so it does not reset the clock either.
	bool Sense(const FAshSenseTarget& Target);

	// Advance the no-contact clock and the home check by a
	// simulated DeltaSeconds. Non-positive time is a no-op.
	void Advance(float DeltaSeconds);

	bool IsAlerted() const { return bAlerted; }
	bool HasLastKnownLocation() const { return bHasLastKnownLocation; }
	FVector GetLastKnownLocation() const
	{
		return bHasLastKnownLocation ? LastKnownLocation : FVector::ZeroVector;
	}

	FOnAshAlertChanged OnAlertChanged;

	UPROPERTY(EditAnywhere, Category = "Enemy Senses")
	float SightHalfAngleDegrees = 50.f; // half of the 100-degree cone

	UPROPERTY(EditAnywhere, Category = "Enemy Senses")
	float GiveUpTimeSeconds = 8.f; // seconds without contact

	UPROPERTY(EditAnywhere, Category = "Enemy Senses")
	float HomeRadiusCm = 4000.f; // 40 m from home

protected:
	void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void GiveUp();

	static constexpr float Epsilon = 1e-4f;

	FVector SelfLocation = FVector::ZeroVector;
	FVector SelfFacing = FVector(1.f, 0.f, 0.f);
	FVector HomeLocation = FVector::ZeroVector;
	FVector LastKnownLocation = FVector::ZeroVector;
	bool bHasHome = false;
	bool bHasLastKnownLocation = false;
	bool bAlerted = false;
	float NoContactTime = 0.f;
};
