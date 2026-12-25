#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshMath.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshScalingCurveTest,
	"System.Ashes.Math.ScalingCurve",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshScalingCurveTest::RunTest(const FString& Parameters)
{
	// S(stat): 0 at 10 or below, 0.60 at 40, 0.85 at 60, 1.00 at 99,
	// straight lines between. Start, middle and end of every segment.
	TestEqual(TEXT("ScalingCurve below 10 is 0"), UAshMath::ScalingCurve(0.f), 0.f, 1e-4f);
	TestEqual(TEXT("ScalingCurve 8 is 0"), UAshMath::ScalingCurve(8.f), 0.f, 1e-4f);
	TestEqual(TEXT("ScalingCurve 10 is 0"), UAshMath::ScalingCurve(10.f), 0.f, 1e-4f);
	TestEqual(TEXT("ScalingCurve 11"), UAshMath::ScalingCurve(11.f), 0.02f, 1e-4f);
	TestEqual(TEXT("ScalingCurve 25 (middle of 10-40)"), UAshMath::ScalingCurve(25.f), 0.30f, 1e-4f);
	TestEqual(TEXT("ScalingCurve 40"), UAshMath::ScalingCurve(40.f), 0.60f, 1e-4f);
	TestEqual(TEXT("ScalingCurve 50 (middle of 40-60)"), UAshMath::ScalingCurve(50.f), 0.725f, 1e-4f);
	TestEqual(TEXT("ScalingCurve 60"), UAshMath::ScalingCurve(60.f), 0.85f, 1e-4f);
	TestEqual(TEXT("ScalingCurve 80 (middle of 60-99)"), UAshMath::ScalingCurve(80.f), 0.926923f, 1e-4f);
	TestEqual(TEXT("ScalingCurve 99"), UAshMath::ScalingCurve(99.f), 1.0f, 1e-4f);
	TestEqual(TEXT("ScalingCurve above 99 clamps"), UAshMath::ScalingCurve(120.f), 1.0f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshDerivedStatsTest,
	"System.Ashes.Math.DerivedStats",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshDerivedStatsTest::RunTest(const FString& Parameters)
{
	// Health: +20 to 40, +10 to 60, +4 after. Base 400 at Vitality 10.
	TestEqual(TEXT("Health 8"), UAshMath::HealthMax(8), 360);
	TestEqual(TEXT("Health 10"), UAshMath::HealthMax(10), 400);
	TestEqual(TEXT("Health 11"), UAshMath::HealthMax(11), 420);
	TestEqual(TEXT("Health 25"), UAshMath::HealthMax(25), 700);
	TestEqual(TEXT("Health 40"), UAshMath::HealthMax(40), 1000);
	TestEqual(TEXT("Health 41"), UAshMath::HealthMax(41), 1010);
	TestEqual(TEXT("Health 50"), UAshMath::HealthMax(50), 1100);
	TestEqual(TEXT("Health 60"), UAshMath::HealthMax(60), 1200);
	TestEqual(TEXT("Health 61"), UAshMath::HealthMax(61), 1204);
	TestEqual(TEXT("Health 80"), UAshMath::HealthMax(80), 1280);
	TestEqual(TEXT("Health 99"), UAshMath::HealthMax(99), 1356);

	// Stamina: +2 to 40, +1 after, capped at 190. Base 100 at Endurance 10.
	TestEqual(TEXT("Stamina 8"), UAshMath::StaminaMax(8), 96);
	TestEqual(TEXT("Stamina 10"), UAshMath::StaminaMax(10), 100);
	TestEqual(TEXT("Stamina 40"), UAshMath::StaminaMax(40), 160);
	TestEqual(TEXT("Stamina 41"), UAshMath::StaminaMax(41), 161);
	TestEqual(TEXT("Stamina 50"), UAshMath::StaminaMax(50), 170);
	TestEqual(TEXT("Stamina 60"), UAshMath::StaminaMax(60), 180);
	TestEqual(TEXT("Stamina 69"), UAshMath::StaminaMax(69), 189);
	TestEqual(TEXT("Stamina 70 hits cap"), UAshMath::StaminaMax(70), 190);
	TestEqual(TEXT("Stamina 99 stays capped"), UAshMath::StaminaMax(99), 190);

	// Equip load: 45 + 1.5 x (Endurance - 10), no cap stated.
	TestEqual(TEXT("Equip load 8"), UAshMath::EquipLoadMax(8), 42.f, 1e-4f);
	TestEqual(TEXT("Equip load 10"), UAshMath::EquipLoadMax(10), 45.f, 1e-4f);
	TestEqual(TEXT("Equip load 40"), UAshMath::EquipLoadMax(40), 90.f, 1e-4f);
	TestEqual(TEXT("Equip load 60"), UAshMath::EquipLoadMax(60), 120.f, 1e-4f);
	TestEqual(TEXT("Equip load 99"), UAshMath::EquipLoadMax(99), 178.5f, 1e-4f);

	// Focus: 60 + 3 x (higher of Devotion/Cunning - 10), capped at 220.
	TestEqual(TEXT("Focus both 10"), UAshMath::FocusMax(10, 10), 60);
	TestEqual(TEXT("Focus Devotion 11"), UAshMath::FocusMax(11, 10), 63);
	TestEqual(TEXT("Focus Cunning 25 wins"), UAshMath::FocusMax(10, 25), 105);
	TestEqual(TEXT("Focus Devotion 40"), UAshMath::FocusMax(40, 10), 150);
	TestEqual(TEXT("Focus Cunning 40"), UAshMath::FocusMax(10, 40), 150);
	TestEqual(TEXT("Focus 63"), UAshMath::FocusMax(63, 10), 219);
	TestEqual(TEXT("Focus 64 hits cap"), UAshMath::FocusMax(64, 10), 220);
	TestEqual(TEXT("Focus 99 stays capped"), UAshMath::FocusMax(99, 10), 220);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshObolsTest,
	"System.Ashes.Math.ObolsForNextLevel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshObolsTest::RunTest(const FString& Parameters)
{
	// round(0.02 L^3 + 3 L^2 + 100 L - 500). Doc pins 820 at 10, 14500 at 50.
	TestEqual(TEXT("Obols level 10"), UAshMath::ObolsForNextLevel(10), 820);
	TestEqual(TEXT("Obols level 11"), UAshMath::ObolsForNextLevel(11), 990);
	TestEqual(TEXT("Obols level 25"), UAshMath::ObolsForNextLevel(25), 4188);
	TestEqual(TEXT("Obols level 50"), UAshMath::ObolsForNextLevel(50), 14500);
	TestEqual(TEXT("Obols level 99"), UAshMath::ObolsForNextLevel(99), 58209);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshAttackDamageTest,
	"System.Ashes.Math.AttackAndDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshAttackDamageTest::RunTest(const FString& Parameters)
{
	// No scaling at 10 in every stat: only Base x (1 + 0.08 x Upgrade).
	TestEqual(TEXT("Attack no scaling, +0"), UAshMath::AttackValue(100.f, 0, 1.f, 1.f, 1.f, 1.f, 10, 10, 10, 10), 100.f, 1e-3f);
	TestEqual(TEXT("Attack no scaling, +5"), UAshMath::AttackValue(100.f, 5, 1.f, 1.f, 1.f, 1.f, 10, 10, 10, 10), 140.f, 1e-3f);
	// One stat at 40 (S=0.60), rest at 10.
	TestEqual(TEXT("Attack Str 40"), UAshMath::AttackValue(100.f, 0, 1.f, 0.f, 0.f, 0.f, 40, 10, 10, 10), 160.f, 1e-3f);
	TestEqual(TEXT("Attack Skill 60"), UAshMath::AttackValue(100.f, 0, 0.f, 0.5f, 0.f, 0.f, 10, 60, 10, 10), 142.5f, 1e-3f);

	// Damage = A x MoveMult x A / (A + Defence), reduced by elemental
	// resistance (a fraction), minimum 1.
	TestEqual(TEXT("Damage unopposed"), UAshMath::Damage(100.f, 1.f, 0.f), 100.f, 1e-4f);
	TestEqual(TEXT("Damage halved by defence"), UAshMath::Damage(100.f, 1.f, 100.f), 50.f, 1e-4f);
	TestEqual(TEXT("Damage with move multiplier"), UAshMath::Damage(100.f, 1.5f, 100.f), 75.f, 1e-4f);
	TestEqual(TEXT("Damage elemental resistance 25%"), UAshMath::Damage(100.f, 1.f, 0.f, 0.25f), 75.f, 1e-4f);
	TestEqual(TEXT("Damage full resistance still minimum 1"), UAshMath::Damage(100.f, 1.f, 0.f, 1.f), 1.f, 1e-4f);
	TestEqual(TEXT("Damage minimum 1"), UAshMath::Damage(1.f, 1.f, 10000.f), 1.f, 1e-4f);

	// Damage matching scripts/balance_check.py for three enemies, using
	// W_ShoreSword (Base 95, StrScale/SkillScale 0.30) and the script's
	// assumption that 40% of gained levels go into the better stat.
	struct FCase { const TCHAR* Id; int32 Level; int32 Upgrade; float Defence; float HP; float ExpectAttack; float ExpectDamage; int32 ExpectHits; };
	const FCase Cases[] = {
		{TEXT("E_ShoreHusk"), 10, 0, 20.f, 120.f, 95.f, 78.478261f, 2},
		{TEXT("E_CoinEater"), 10, 0, 25.f, 190.f, 95.f, 75.208333f, 3},
		{TEXT("E_PlantedOne"), 14, 1, 30.f, 180.f, 103.512f, 80.252967f, 3},
	};
	for (const FCase& C : Cases)
	{
		// balance_check.py assumes the gained levels go into the weapon's
		// better stat only (coef = max(StrScale, SkillScale)), so set only
		// Strength to the gained stat and leave the others at 10.
		const float Stat = 10.f + 0.4f * (float)(C.Level - 10);
		const float A = UAshMath::AttackValue(95.f, C.Upgrade, 0.30f, 0.30f, 0.f, 0.f, Stat, 10.f, 10.f, 10.f);
		TestEqual(*FString::Printf(TEXT("Attack %s"), C.Id), A, C.ExpectAttack, 1e-3f);
		const float D = UAshMath::Damage(A, 1.f, C.Defence);
		TestEqual(*FString::Printf(TEXT("Damage %s"), C.Id), D, C.ExpectDamage, 1e-3f);
		TestEqual(*FString::Printf(TEXT("Hits %s"), C.Id), FMath::CeilToInt(C.HP / D), C.ExpectHits);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshCombatHelpersTest,
	"System.Ashes.Math.CombatHelpers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshCombatHelpersTest::RunTest(const FString& Parameters)
{
	// Affliction build-up = weapon value x (1 + 0.5 x S(Cunning)).
	TestEqual(TEXT("Affliction Cunning 10"), UAshMath::AfflictionBuildUp(30.f, 10.f), 30.f, 1e-4f);
	TestEqual(TEXT("Affliction Cunning 25"), UAshMath::AfflictionBuildUp(30.f, 25.f), 34.5f, 1e-4f);
	TestEqual(TEXT("Affliction Cunning 99"), UAshMath::AfflictionBuildUp(30.f, 99.f), 45.f, 1e-4f);

	// Guard stamina loss = incoming poise damage x 0.9 / guard strength.
	TestEqual(TEXT("Guard stamina strength 1.0"), UAshMath::GuardStaminaCost(20.f, 1.0f), 18.f, 1e-4f);
	TestEqual(TEXT("Guard stamina strength 0.8"), UAshMath::GuardStaminaCost(20.f, 0.8f), 22.5f, 1e-4f);
	TestEqual(TEXT("Guard stamina strength 1.45"), UAshMath::GuardStaminaCost(20.f, 1.45f), 12.413793f, 1e-4f);

	// Guarded physical damage is reduced by the shield's guard protection.
	TestEqual(TEXT("Guarded damage protection 0.65"), UAshMath::GuardedPhysicalDamage(100.f, 0.65f), 35.f, 1e-4f);
	TestEqual(TEXT("Guarded damage protection 1.0"), UAshMath::GuardedPhysicalDamage(100.f, 1.f), 0.f, 1e-4f);
	TestEqual(TEXT("Guarded damage protection 0"), UAshMath::GuardedPhysicalDamage(100.f, 0.f), 100.f, 1e-4f);

	// Dodge load class: under 30% light, 30% to 70% medium, over 70% heavy.
	TestEqual(TEXT("Dodge class just under 30%"), (int32)UAshMath::GetDodgeLoadClass(13.49f, 45.f), (int32)UAshMath::EAshLoadClass::Light);
	TestEqual(TEXT("Dodge class at 30%"), (int32)UAshMath::GetDodgeLoadClass(13.5f, 45.f), (int32)UAshMath::EAshLoadClass::Medium);
	TestEqual(TEXT("Dodge class at 70%"), (int32)UAshMath::GetDodgeLoadClass(31.5f, 45.f), (int32)UAshMath::EAshLoadClass::Medium);
	TestEqual(TEXT("Dodge class just over 70%"), (int32)UAshMath::GetDodgeLoadClass(31.6f, 45.f), (int32)UAshMath::EAshLoadClass::Heavy);
	TestEqual(TEXT("Dodge class no capacity"), (int32)UAshMath::GetDodgeLoadClass(1.f, 0.f), (int32)UAshMath::EAshLoadClass::Heavy);

	// Kylix: wine 45% of max health + 60; honey 40% of max focus + 20.
	TestEqual(TEXT("Kylix health max 400"), UAshMath::KylixHealthRestore(400.f), 240.f, 1e-4f);
	TestEqual(TEXT("Kylix health max 1000"), UAshMath::KylixHealthRestore(1000.f), 510.f, 1e-4f);
	TestEqual(TEXT("Kylix focus max 60"), UAshMath::KylixFocusRestore(60.f), 44.f, 1e-4f);
	TestEqual(TEXT("Kylix focus max 220"), UAshMath::KylixFocusRestore(220.f), 108.f, 1e-4f);

	// Hit-stop: 0.05 light, 0.09 heavy, 0.14 critical.
	TestEqual(TEXT("Hit-stop light"), UAshMath::HitStopDuration(UAshMath::EAshHitTier::Light), 0.05f, 1e-5f);
	TestEqual(TEXT("Hit-stop heavy"), UAshMath::HitStopDuration(UAshMath::EAshHitTier::Heavy), 0.09f, 1e-5f);
	TestEqual(TEXT("Hit-stop critical"), UAshMath::HitStopDuration(UAshMath::EAshHitTier::Critical), 0.14f, 1e-5f);

	// Multipliers stated in document 02.
	TestEqual(TEXT("Critical multiplier"), UAshMath::CriticalMultiplier(), 3.0f, 1e-5f);
	TestEqual(TEXT("Backstab multiplier"), UAshMath::BackstabMultiplier(), 2.5f, 1e-5f);

	// Backstab: within 1.5 m and 45 degrees behind an unaware enemy.
	TestTrue(TEXT("Backstab at edges"), UAshMath::IsBackstab(1.5f, 45.f, false));
	TestFalse(TEXT("Backstab too far"), UAshMath::IsBackstab(1.51f, 45.f, false));
	TestFalse(TEXT("Backstab too wide"), UAshMath::IsBackstab(1.0f, 46.f, false));
	TestFalse(TEXT("Backstab aware enemy"), UAshMath::IsBackstab(1.0f, 0.f, true));
	TestTrue(TEXT("Backstab directly behind"), UAshMath::IsBackstab(1.0f, 0.f, false));
	return true;
}
