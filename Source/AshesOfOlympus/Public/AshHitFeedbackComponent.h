#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AshMath.h"
#include "AshHitFeedbackComponent.generated.h"

class UAshStatsComponent;
struct FAshHit;

// Hit tier for feedback. Mirrors UAshMath::EAshHitTier (the
// plain utility class cannot be reflected, so a delegate
// cannot carry its enum); HandleHitResolved maps between the
// two when it looks up the hit-stop duration.
UENUM(BlueprintType)
enum class EAshHitTier : uint8
{
	Light,
	Heavy,
	Critical
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAshHitFeedback, EAshHitTier, Tier, const FAshHit&, Hit, float, DamageDealt);

// Hit feedback (document 02 "Feel", M1-16): hit-stop, camera
// shake, rumble, sparks, sound and flinch, all from
// UAshStatsComponent::OnHitResolved. The component only listens
// and decides; it never feeds back into the outcome, so turning
// any category off changes no damage, poise or stamina result.
// AttachToStats binds HandleHitResolved to one stats component;
// AAshCharacterBase does this for every character.
//
// Hit-stop is document 02's, through UAshMath::HitStopDuration
// (0.05 light, 0.09 heavy, 0.14 critical), classified by
// FAshHit::bIsHeavy / bIsCritical. Overlapping hits take the
// longest remaining freeze. Shake is small on heavy hits and
// large on critical hits (document 02's boss-slam end; a hit
// carries no boss flag, so critical is the large tier), fades
// linearly over ShakeDuration, and is scaled by ShakeScale --
// the options slider, 0 turns it off. Rumble follows the
// hit-stop: it lasts exactly as long as the freeze and takes
// its strength from the tier. Sound, sparks and flinch have no
// assets yet, so they are the OnHitFeedback broadcast: a
// presentation listener (a thin Blueprint holding the art and
// sound references, document 05) fires them for every landed
// hit, even one that does not stagger. Advance(DeltaSeconds)
// is the whole time-driven update and Tick just forwards to it,
// so feedback runs with graphics off and tests drive simulated
// time.
UCLASS(ClassGroup=(Ashes), meta=(BlueprintSpawnableComponent))
class ASHESOFOLYMPUS_API UAshHitFeedbackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAshHitFeedbackComponent();

	// Bind HandleHitResolved to InStats' OnHitResolved,
	// replacing any previous binding. Null unbinds.
	void AttachToStats(UAshStatsComponent* InStats);

	// Pure tier rule: critical wins over heavy, heavy over light.
	static EAshHitTier ClassifyHit(const FAshHit& Hit);

	// OnHitResolved handler. Ignores non-positive damage and
	// does nothing at all while bFeedbackEnabled is false.
	UFUNCTION()
	void HandleHitResolved(const FAshHit& Hit, float DamageDealt);

	// Count hit-stop, shake and rumble down by simulated
	// DeltaSeconds. Non-positive time is a no-op.
	void Advance(float DeltaSeconds);

	bool IsHitStopped() const { return HitStopRemaining > 0.f; }
	float GetHitStopRemaining() const { return HitStopRemaining; }

	float GetShakeRemaining() const { return ShakeRemaining; }
	// Current shake amplitude, fading linearly to zero over
	// ShakeDuration; zero while shake is disabled or expired.
	float GetShakeAmplitude() const;

	float GetRumbleRemaining() const { return RumbleRemaining; }
	// Current rumble strength; zero while rumble is disabled
	// or its hit-stop has ended.
	float GetRumbleStrength() const { return bRumbleEnabled ? RumbleStrength : 0.f; }

	// Hits handled while enabled, and the last hit's tier.
	int32 GetFeedbackCount() const { return FeedbackCount; }
	EAshHitTier GetLastTier() const { return LastTier; }

	// The options shake slider: clamped to 0..1, 0 turns shake
	// off without touching any other category.
	void SetShakeScale(float InScale);
	float GetShakeScale() const { return ShakeScale; }

	// Fired once per landed hit while bSoundAndSparksEnabled,
	// for sound, sparks and the flinch.
	UPROPERTY(BlueprintAssignable, Category = "Hit Feedback")
	FOnAshHitFeedback OnHitFeedback;

	UPROPERTY(EditAnywhere, Category = "Hit Feedback")
	bool bFeedbackEnabled = true;

	UPROPERTY(EditAnywhere, Category = "Hit Feedback")
	bool bHitStopEnabled = true;

	UPROPERTY(EditAnywhere, Category = "Hit Feedback")
	bool bShakeEnabled = true;

	UPROPERTY(EditAnywhere, Category = "Hit Feedback")
	bool bRumbleEnabled = true;

	UPROPERTY(EditAnywhere, Category = "Hit Feedback")
	bool bSoundAndSparksEnabled = true;

	// Shake shape, starting values: document 02 gives small on
	// heavy and large on boss slams, but no durations or
	// amplitudes, so these are EditAnywhere defaults.
	UPROPERTY(EditAnywhere, Category = "Hit Feedback")
	float ShakeDuration = 0.25f; // seconds

	UPROPERTY(EditAnywhere, Category = "Hit Feedback")
	float ShakeHeavyAmplitude = 0.35f;

	UPROPERTY(EditAnywhere, Category = "Hit Feedback")
	float ShakeCriticalAmplitude = 1.0f;

	// Rumble strength per tier, starting values (document 02:
	// "Rumble follows hit-stop", no strengths given).
	UPROPERTY(EditAnywhere, Category = "Hit Feedback")
	float RumbleLightStrength = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Hit Feedback")
	float RumbleHeavyStrength = 0.6f;

	UPROPERTY(EditAnywhere, Category = "Hit Feedback")
	float RumbleCriticalStrength = 1.0f;

protected:
	void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UAshStatsComponent* AttachedStats = nullptr;
	float HitStopRemaining = 0.f;
	float ShakeRemaining = 0.f;
	float ShakePeakAmplitude = 0.f;
	float ShakeScale = 1.f;
	float RumbleRemaining = 0.f;
	float RumbleStrength = 0.f;
	int32 FeedbackCount = 0;
	EAshHitTier LastTier = EAshHitTier::Light;
};
