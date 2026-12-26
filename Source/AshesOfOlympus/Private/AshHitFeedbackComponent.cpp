#include "AshHitFeedbackComponent.h"
#include "AshStatsComponent.h"

UAshHitFeedbackComponent::UAshHitFeedbackComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UAshHitFeedbackComponent::AttachToStats(UAshStatsComponent* InStats)
{
	if (AttachedStats == InStats)
	{
		return;
	}
	if (AttachedStats != nullptr)
	{
		AttachedStats->OnHitResolved.RemoveDynamic(this, &UAshHitFeedbackComponent::HandleHitResolved);
	}
	AttachedStats = InStats;
	if (AttachedStats != nullptr)
	{
		AttachedStats->OnHitResolved.AddDynamic(this, &UAshHitFeedbackComponent::HandleHitResolved);
	}
}

EAshHitTier UAshHitFeedbackComponent::ClassifyHit(const FAshHit& Hit)
{
	if (Hit.bIsCritical)
	{
		return EAshHitTier::Critical;
	}
	if (Hit.bIsHeavy)
	{
		return EAshHitTier::Heavy;
	}
	return EAshHitTier::Light;
}

void UAshHitFeedbackComponent::HandleHitResolved(const FAshHit& Hit, float DamageDealt)
{
	if (!bFeedbackEnabled || DamageDealt <= 0.f)
	{
		return;
	}
	const EAshHitTier Tier = ClassifyHit(Hit);
	LastTier = Tier;
	++FeedbackCount;

	const UAshMath::EAshHitTier MathTier = Tier == EAshHitTier::Critical ? UAshMath::EAshHitTier::Critical
		: Tier == EAshHitTier::Heavy ? UAshMath::EAshHitTier::Heavy
		: UAshMath::EAshHitTier::Light;
	const float Freeze = UAshMath::HitStopDuration(MathTier);
	if (bHitStopEnabled)
	{
		// Overlapping hits take the longest freeze; a lighter
		// hit landing during a heavy one must not shorten it.
		HitStopRemaining = FMath::Max(HitStopRemaining, Freeze);
	}
	if (bRumbleEnabled)
	{
		// Rumble follows the hit-stop: same length, tier strength.
		RumbleRemaining = FMath::Max(RumbleRemaining, Freeze);
		const float Strength = Tier == EAshHitTier::Critical ? RumbleCriticalStrength
			: Tier == EAshHitTier::Heavy ? RumbleHeavyStrength
			: RumbleLightStrength;
		if (RumbleRemaining <= Freeze || Strength > RumbleStrength)
		{
			RumbleStrength = Strength;
		}
	}
	if (bShakeEnabled && Tier != EAshHitTier::Light)
	{
		// The latest shake hit defines the shake: a new heavy
		// hit restarts it at heavy amplitude, and a scale
		// change takes effect on the next hit.
		const float Peak = (Tier == EAshHitTier::Critical ? ShakeCriticalAmplitude : ShakeHeavyAmplitude) * ShakeScale;
		ShakeRemaining = ShakeDuration;
		ShakePeakAmplitude = Peak;
	}
	if (bSoundAndSparksEnabled)
	{
		// Sound, sparks and the flinch: presentation listens to
		// this, for every landed hit, staggered or not.
		OnHitFeedback.Broadcast(Tier, Hit, DamageDealt);
	}
}

void UAshHitFeedbackComponent::Advance(float DeltaSeconds)
{
	if (DeltaSeconds <= 0.f)
	{
		return;
	}
	// Clamp sub-0.1 ms residue to zero: float subtraction at an
	// exact boundary (0.05 - 0.049 - 0.001) otherwise leaves a
	// positive sliver that would report a hit as still stopped.
	auto Drain = [](float Remaining, float Delta) {
		Remaining = FMath::Max(0.f, Remaining - Delta);
		return Remaining < 1e-4f ? 0.f : Remaining;
	};
	HitStopRemaining = Drain(HitStopRemaining, DeltaSeconds);
	RumbleRemaining = Drain(RumbleRemaining, DeltaSeconds);
	if (RumbleRemaining <= 0.f)
	{
		RumbleStrength = 0.f;
	}
	ShakeRemaining = Drain(ShakeRemaining, DeltaSeconds);
	if (ShakeRemaining <= 0.f)
	{
		ShakePeakAmplitude = 0.f;
	}
}

float UAshHitFeedbackComponent::GetShakeAmplitude() const
{
	if (!bShakeEnabled || ShakeRemaining <= 0.f || ShakeDuration <= 0.f)
	{
		return 0.f;
	}
	return ShakePeakAmplitude * FMath::Clamp(ShakeRemaining / ShakeDuration, 0.f, 1.f);
}

void UAshHitFeedbackComponent::SetShakeScale(float InScale)
{
	ShakeScale = FMath::Clamp(InScale, 0.f, 1.f);
}

void UAshHitFeedbackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Advance(DeltaTime);
}
