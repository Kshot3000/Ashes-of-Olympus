#pragma once

#include "CoreMinimal.h"

// Every formula in docs/02_GAME_DESIGN.md, as plain static functions with
// no engine state, so combat can be tested with graphics off. Numbers are
// the document's starting values; CSV files win where they exist (M1-02).
class ASHESOFOLYMPUS_API UAshMath
{
public:
	enum class EAshLoadClass : uint8 { Light, Medium, Heavy };
	enum class EAshHitTier : uint8 { Light, Heavy, Critical };

	// Scaling curve S(stat): 0 at 10 or below, 0.60 at 40, 0.85 at 60,
	// 1.00 at 99, straight lines between; clamped to 1.00 above 99.
	static float ScalingCurve(float Stat);

	// Health = 400 + 20 x (Vitality - 10) up to 40, then +10 a point to 60,
	// then +4 a point.
	static int32 HealthMax(int32 Vitality);

	// Stamina = 100 + 2 x (Endurance - 10) up to 40, then +1 a point,
	// to a maximum of 190.
	static int32 StaminaMax(int32 Endurance);

	// Equip load = 45 + 1.5 x (Endurance - 10).
	static float EquipLoadMax(int32 Endurance);

	// Focus = 60 + 3 x (higher of Devotion and Cunning - 10), max 220.
	static int32 FocusMax(int32 Devotion, int32 Cunning);

	// Obols for the next level at level L:
	// round(0.02 L^3 + 3 L^2 + 100 L - 500). 820 at level 10, 14500 at 50.
	static int32 ObolsForNextLevel(int32 Level);

	// Affliction build-up = weapon value x (1 + 0.5 x S(Cunning)).
	static float AfflictionBuildUp(float WeaponValue, float Cunning);

	// Attack A = Base x (1 + 0.08 x UpgradeLevel)
	//   + Base x (StrScale x S(Strength) + SkillScale x S(Skill)
	//             + DevScale x S(Devotion) + CunScale x S(Cunning)).
	// Tempers change the inputs; that is document 08, not this function.
	static float AttackValue(float Base, int32 UpgradeLevel,
		float StrScale, float SkillScale, float DevScale, float CunScale,
		float Strength, float Skill, float Devotion, float Cunning);

	// Damage = A x MoveMultiplier x A / (A + Defence), then reduced by
	// elemental resistance (a fraction: 0 = none, 1 = total). Minimum 1.
	static float Damage(float Attack, float MoveMultiplier, float Defence,
		float ElementalResistance = 0.f);

	// Stamina lost guarding = incoming poise damage x 0.9 / guard strength.
	// A guard strength of zero costs MaxFloat (the guard always breaks).
	static float GuardStaminaCost(float IncomingPoiseDamage, float GuardStrength);

	// Physical damage taken guarding, reduced by the shield's guard
	// protection (a fraction blocked, clamped to 0..1).
	static float GuardedPhysicalDamage(float Damage, float GuardProtection);

	// Dodge load class: under 30% of max load light, 30% to 70% medium,
	// over 70% heavy. No capacity at all is heavy.
	static EAshLoadClass GetDodgeLoadClass(float EquipLoad, float MaxEquipLoad);

	// Dodge timing for a load class (document 02): total length,
	// invulnerable window, distance travelled and stamina cost.
	// The invulnerable window is inclusive at both ends.
	struct FDodgeParams
	{
		float TotalDuration;
		float InvulnerableFrom;
		float InvulnerableTo;
		float Distance;
		float StaminaCost;
	};
	static FDodgeParams GetDodgeParams(EAshLoadClass LoadClass);

	// The Kylix: wine restores 45% of max health + 60; honey 40% of max
	// focus + 20.
	static float KylixHealthRestore(float MaxHealth);
	static float KylixFocusRestore(float MaxFocus);

	// Hit-stop: 0.05 light, 0.09 heavy, 0.14 critical (seconds).
	static float HitStopDuration(EAshHitTier Tier);

	static float CriticalMultiplier();  // 300%
	static float BackstabMultiplier(); // 250%

	// Backstab: within 1.5 m and 45 degrees behind an unaware enemy.
	// AngleBehindDegrees is the deviation from directly behind (0 = behind).
	static bool IsBackstab(float DistanceM, float AngleBehindDegrees, bool bTargetAware);
};
