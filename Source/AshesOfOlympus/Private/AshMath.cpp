#include "AshMath.h"
#include "Math/NumericLimits.h"

float UAshMath::ScalingCurve(float Stat)
{
	if (Stat <= 10.f)
	{
		return 0.f;
	}
	if (Stat >= 99.f)
	{
		return 1.f;
	}
	// Straight lines between (10, 0), (40, 0.60), (60, 0.85), (99, 1.00).
	if (Stat <= 40.f)
	{
		return 0.60f * (Stat - 10.f) / 30.f;
	}
	if (Stat <= 60.f)
	{
		return 0.60f + 0.25f * (Stat - 40.f) / 20.f;
	}
	return 0.85f + 0.15f * (Stat - 60.f) / 39.f;
}

int32 UAshMath::HealthMax(int32 Vitality)
{
	if (Vitality <= 40)
	{
		return 400 + 20 * (Vitality - 10);
	}
	if (Vitality <= 60)
	{
		return 1000 + 10 * (Vitality - 40);
	}
	return 1200 + 4 * (Vitality - 60);
}

int32 UAshMath::StaminaMax(int32 Endurance)
{
	if (Endurance <= 40)
	{
		return 100 + 2 * (Endurance - 10);
	}
	return FMath::Min(190, 160 + (Endurance - 40));
}

float UAshMath::EquipLoadMax(int32 Endurance)
{
	return 45.f + 1.5f * (float)(Endurance - 10);
}

int32 UAshMath::FocusMax(int32 Devotion, int32 Cunning)
{
	const int32 Best = FMath::Max(Devotion, Cunning);
	return FMath::Min(220, 60 + 3 * (Best - 10));
}

int32 UAshMath::ObolsForNextLevel(int32 Level)
{
	const double L = (double)Level;
	const double Value = 0.02 * L * L * L + 3.0 * L * L + 100.0 * L - 500.0;
	return int32(FMath::RoundToInt(Value));
}

float UAshMath::AfflictionBuildUp(float WeaponValue, float Cunning)
{
	return WeaponValue * (1.f + 0.5f * ScalingCurve(Cunning));
}

float UAshMath::AttackValue(float Base, int32 UpgradeLevel,
	float StrScale, float SkillScale, float DevScale, float CunScale,
	float Strength, float Skill, float Devotion, float Cunning)
{
	const float Scaled = StrScale * ScalingCurve(Strength)
		+ SkillScale * ScalingCurve(Skill)
		+ DevScale * ScalingCurve(Devotion)
		+ CunScale * ScalingCurve(Cunning);
	return Base * (1.f + 0.08f * (float)UpgradeLevel) + Base * Scaled;
}

float UAshMath::Damage(float Attack, float MoveMultiplier, float Defence,
	float ElementalResistance)
{
	const float Result = Attack * MoveMultiplier * Attack / (Attack + Defence)
		* (1.f - FMath::Clamp(ElementalResistance, 0.f, 1.f));
	return FMath::Max(1.f, Result);
}

float UAshMath::GuardStaminaCost(float IncomingPoiseDamage, float GuardStrength)
{
	if (GuardStrength <= KINDA_SMALL_NUMBER)
	{
		return TNumericLimits<float>::Max();
	}
	return IncomingPoiseDamage * 0.9f / GuardStrength;
}

float UAshMath::GuardedPhysicalDamage(float Damage, float GuardProtection)
{
	return Damage * (1.f - FMath::Clamp(GuardProtection, 0.f, 1.f));
}

UAshMath::EAshLoadClass UAshMath::GetDodgeLoadClass(float EquipLoad, float MaxEquipLoad)
{
	if (MaxEquipLoad <= 0.f)
	{
		return EAshLoadClass::Heavy;
	}
	const float Ratio = EquipLoad / MaxEquipLoad;
	if (Ratio < 0.30f)
	{
		return EAshLoadClass::Light;
	}
	if (Ratio <= 0.70f)
	{
		return EAshLoadClass::Medium;
	}
	return EAshLoadClass::Heavy;
}

UAshMath::FDodgeParams UAshMath::GetDodgeParams(EAshLoadClass LoadClass)
{
	switch (LoadClass)
	{
	case EAshLoadClass::Medium:
		return { 0.70f, 0.03f, 0.40f, 4.0f, 18.f };
	case EAshLoadClass::Heavy:
		return { 0.95f, 0.05f, 0.30f, 2.8f, 24.f };
	default:
		return { 0.65f, 0.03f, 0.45f, 4.5f, 15.f };
	}
}

float UAshMath::KylixHealthRestore(float MaxHealth)
{
	return 0.45f * MaxHealth + 60.f;
}

float UAshMath::KylixFocusRestore(float MaxFocus)
{
	return 0.40f * MaxFocus + 20.f;
}

float UAshMath::HitStopDuration(EAshHitTier Tier)
{
	switch (Tier)
	{
	case EAshHitTier::Heavy:
		return 0.09f;
	case EAshHitTier::Critical:
		return 0.14f;
	default:
		return 0.05f;
	}
}

float UAshMath::CriticalMultiplier()
{
	return 3.0f;
}

float UAshMath::BackstabMultiplier()
{
	return 2.5f;
}

bool UAshMath::IsBackstab(float DistanceM, float AngleBehindDegrees, bool bTargetAware)
{
	return !bTargetAware && DistanceM <= 1.5f && FMath::Abs(AngleBehindDegrees) <= 45.f;
}

float UAshMath::TwoHandedStrength(float Strength)
{
	return FMath::Min(99.f, Strength * 1.5f);
}

float UAshMath::FallDamageFraction(float FallDistanceM)
{
	if (FallDistanceM > 20.f)
	{
		return 1.0f;
	}
	if (FallDistanceM < 6.f)
	{
		return 0.f;
	}
	if (FallDistanceM <= 16.f)
	{
		return 0.60f * (FallDistanceM - 6.f) / 10.f;
	}
	// 16 to 20 m: the document states no further rise, so the
	// fraction stays at the 60% cap of the rising band.
	return 0.60f;
}

float UAshMath::FallDamage(float FallDistanceM, float MaxHealth)
{
	return FallDamageFraction(FallDistanceM) * MaxHealth;
}

UAshMath::FAnsweringBlowParams UAshMath::GetAnsweringBlowParams()
{
	FAnsweringBlowParams Params;
	Params.Window = 0.4f;
	Params.WindUp = 0.30f;
	Params.DamageMult = 1.6f;
	Params.PoiseDamage = 55.f;
	Params.StaminaCost = 20.f;
	return Params;
}

float UAshMath::NoiseDistanceM(bool bCrouched, bool bSprinting)
{
	if (bCrouched)
	{
		return 1.5f;
	}
	if (bSprinting)
	{
		return 12.0f;
	}
	return 5.0f;
}

float UAshMath::SightDistanceM(bool bCrouched, bool bInTallWheat)
{
	if (bCrouched && bInTallWheat)
	{
		return 18.0f * 0.40f;
	}
	return 18.0f;
}
