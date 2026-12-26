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

	// Two-handing (document 09): the Strength used for scaling
	// counts as 1.5 times higher, capped at 99. Pass the result
	// as the Strength argument to AttackValue.
	static float TwoHandedStrength(float Strength);

	// Fall damage (document 09) as a fraction of maximum health:
	// under 6 m no harm, 6 to 16 m a straight line from 0% to 60%,
	// 16 to 20 m stays at that 60% cap, over 20 m lethal (1.0).
	static float FallDamageFraction(float FallDistanceM);

	// Fall damage in health points: the fraction of MaxHealth.
	static float FallDamage(float FallDistanceM, float MaxHealth);

	// Answering Blow (document 09): a heavy started within Window
	// seconds of a blocked hit runs with WindUp, DamageMult,
	// PoiseDamage and StaminaCost, keeping the heavy's active and
	// recovery.
	struct FAnsweringBlowParams
	{
		float Window = 0.4f;
		float WindUp = 0.30f;
		float DamageMult = 1.6f;
		float PoiseDamage = 55.f;
		float StaminaCost = 20.f;
	};

	static FAnsweringBlowParams GetAnsweringBlowParams();

	// Hearing (document 02, "Enemies: shared rules"): enemies hear
	// sprinting at 12 m, walking at 5 m and crouching at 1.5 m.
	// Crouching wins over sprinting.
	static float NoiseDistanceM(bool bCrouched, bool bSprinting);

	// Sight (document 02 and 09): the base sight distance is 18 m.
	// Tall wheat cuts the distance at which a crouched player is
	// seen by 60% (40% remains); crouching alone, and wheat alone,
	// cut nothing.
	static float SightDistanceM(bool bCrouched, bool bInTallWheat);
};
