#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshCombatComponent.h"
#include "AshStatsComponent.h"
#include "AshTestHelpers.h"

namespace
{
UAshCombatComponent* MakeCombat()
{
	return NewObject<UAshCombatComponent>();
}
} // namespace

namespace
{
// Move rows with the exact values of Data/moves.csv.
FAshMoveRow MakeMove(const TCHAR* Id, const TCHAR* AnimTag, float WindUp, float Active,
	float Recovery, float CancelAt, float StaminaCost)
{
	FAshMoveRow Move;
	Move.Id = Id;
	Move.Owner = TEXT("Player");
	Move.AnimTag = AnimTag;
	Move.WindUp = WindUp;
	Move.Active = Active;
	Move.Recovery = Recovery;
	Move.CancelAt = CancelAt;
	Move.DamageMult = 1.0f;
	Move.PoiseDamage = 20.f;
	Move.StaminaCost = StaminaCost;
	return Move;
}

FAshMoveRow SwordLight1() { return MakeMove(TEXT("M_SwordLight1"), TEXT("SwordLight1"), 0.35f, 0.12f, 0.45f, 0.60f, 14.f); }
FAshMoveRow SwordLight2() { return MakeMove(TEXT("M_SwordLight2"), TEXT("SwordLight2"), 0.28f, 0.12f, 0.45f, 0.53f, 14.f); }
FAshMoveRow SwordLight3() { return MakeMove(TEXT("M_SwordLight3"), TEXT("SwordLight3"), 0.40f, 0.14f, 0.60f, 0.80f, 16.f); }
FAshMoveRow SwordHeavy() { return MakeMove(TEXT("M_SwordHeavy"), TEXT("SwordHeavy"), 0.55f, 0.14f, 0.65f, 0.95f, 22.f); }
FAshMoveRow JumpAttack() { return MakeMove(TEXT("M_JumpAttack"), TEXT("JumpAttack"), 0.00f, 0.18f, 0.55f, 0.35f, 20.f); }
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshAttackPhaseTimingTest,
	"System.Ashes.Combat.AttackPhaseTiming",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshAttackPhaseTimingTest::RunTest(const FString& Parameters)
{
	// Sword light 1: wind-up 0.35, active 0.12 (ends 0.47),
	// recovery 0.45 (ends 0.92), cancel at 0.60.
	UAshCombatComponent* Combat = MakeCombat();
	TestNotNull(TEXT("Combat component created"), Combat);
	if (Combat == nullptr)
	{
		return false;
	}
	TestFalse(TEXT("No move before any attack"), Combat->HasCurrentMove());
	TestEqual(TEXT("Phase is None before any attack"), static_cast<int32>(Combat->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::None));
	TestFalse(TEXT("Not cancelable before any attack"), Combat->IsCancelable());
	TestEqual(TEXT("Total duration is 0 with no move"), Combat->GetAttackTotalDuration(), 0.f, 1e-4f);

	UAttackPhaseRecorder* Phases = NewObject<UAttackPhaseRecorder>();
	Combat->OnAttackPhaseChanged.AddDynamic(Phases, &UAttackPhaseRecorder::HandlePhaseChanged);

	TestTrue(TEXT("Light 1 starts from Idle"), Combat->TryStartAttack(SwordLight1()));
	TestEqual(TEXT("State is Attack after starting"), static_cast<int32>(Combat->GetState()),
		static_cast<int32>(EAshCombatState::Attack));
	TestEqual(TEXT("Phase is WindUp at elapsed 0"), static_cast<int32>(Combat->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::WindUp));
	TestFalse(TEXT("Not in active time at elapsed 0"), Combat->IsInActiveTime());
	TestEqual(TEXT("Elapsed starts at 0"), Combat->GetAttackElapsed(), 0.f, 1e-4f);
	TestEqual(TEXT("Light 1 total duration"), Combat->GetAttackTotalDuration(), 0.92f, 1e-4f);
	TestEqual(TEXT("Light 1 cancel point"), Combat->GetCancelAt(), 0.60f, 1e-4f);
	TestEqual(TEXT("One phase event on start"), Phases->EventCount, 1);
	TestEqual(TEXT("Start phase previous is None"), static_cast<int32>(Phases->LastPrevious),
		static_cast<int32>(EAshAttackPhase::None));
	TestEqual(TEXT("Start phase is WindUp"), static_cast<int32>(Phases->LastNew),
		static_cast<int32>(EAshAttackPhase::WindUp));
	TestEqual(TEXT("Start phase carries the move"), Phases->LastMoveId, FName(TEXT("M_SwordLight1")));

	// Non-positive simulated time is a no-op.
	Combat->Advance(0.f);
	Combat->Advance(-1.f);
	TestEqual(TEXT("Zero and negative ticks leave elapsed alone"), Combat->GetAttackElapsed(), 0.f, 1e-4f);
	TestEqual(TEXT("Zero and negative ticks leave the phase alone"), static_cast<int32>(Combat->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::WindUp));

	Combat->Advance(0.34f);
	TestEqual(TEXT("Still WindUp at 0.34"), static_cast<int32>(Combat->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::WindUp));
	TestFalse(TEXT("Not active at 0.34"), Combat->IsInActiveTime());
	Combat->Advance(0.01f);
	TestEqual(TEXT("Active at exactly 0.35"), static_cast<int32>(Combat->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::Active));
	TestTrue(TEXT("In active time at 0.35"), Combat->IsInActiveTime());
	Combat->Advance(0.11f);
	TestEqual(TEXT("Still Active at 0.46"), static_cast<int32>(Combat->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::Active));
	Combat->Advance(0.01f);
	TestEqual(TEXT("Recovery at exactly 0.47"), static_cast<int32>(Combat->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::Recovery));
	TestFalse(TEXT("Not active at 0.47"), Combat->IsInActiveTime());
	Combat->Advance(0.12f);
	TestFalse(TEXT("Not cancelable at 0.59"), Combat->IsCancelable());
	Combat->Advance(0.01f);
	TestTrue(TEXT("Cancelable at exactly 0.60"), Combat->IsCancelable());
	Combat->Advance(0.31f);
	TestEqual(TEXT("Still Attack at 0.91"), static_cast<int32>(Combat->GetState()),
		static_cast<int32>(EAshCombatState::Attack));
	Combat->Advance(0.01f);
	TestEqual(TEXT("Back to Idle at exactly 0.92"), static_cast<int32>(Combat->GetState()),
		static_cast<int32>(EAshCombatState::Idle));
	TestEqual(TEXT("Phase is None after finishing"), static_cast<int32>(Combat->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::None));
	TestFalse(TEXT("No move after finishing"), Combat->HasCurrentMove());
	TestEqual(TEXT("Elapsed cleared after finishing"), Combat->GetAttackElapsed(), 0.f, 1e-4f);
	TestEqual(TEXT("Four phase events for a full attack"), Phases->EventCount, 4);
	TestEqual(TEXT("Last phase event is to None"), static_cast<int32>(Phases->LastNew),
		static_cast<int32>(EAshAttackPhase::None));

	// Jump attack has wind-up 0, so it starts in active time:
	// active ends at 0.18, total 0.73, cancel at 0.35.
	UAshCombatComponent* Jump = MakeCombat();
	TestTrue(TEXT("Jump attack starts"), Jump->TryStartAttack(JumpAttack()));
	TestEqual(TEXT("Jump attack starts in Active"), static_cast<int32>(Jump->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::Active));
	Jump->Advance(0.17f);
	TestEqual(TEXT("Jump attack still Active at 0.17"), static_cast<int32>(Jump->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::Active));
	Jump->Advance(0.01f);
	TestEqual(TEXT("Jump attack Recovery at 0.18"), static_cast<int32>(Jump->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::Recovery));
	Jump->Advance(0.17f);
	TestTrue(TEXT("Jump attack cancelable at 0.35"), Jump->IsCancelable());
	Jump->Advance(0.38f);
	TestEqual(TEXT("Jump attack finishes at 0.73"), static_cast<int32>(Jump->GetState()),
		static_cast<int32>(EAshCombatState::Idle));

	// Malformed moves are refused without changing anything.
	UAshCombatComponent* Guard = MakeCombat();
	FAshMoveRow BadWindUp = SwordLight1();
	BadWindUp.WindUp = -0.1f;
	TestFalse(TEXT("Negative wind-up refused"), Guard->TryStartAttack(BadWindUp));
	FAshMoveRow BadActive = SwordLight1();
	BadActive.Active = 0.f;
	TestFalse(TEXT("Zero active refused"), Guard->TryStartAttack(BadActive));
	FAshMoveRow BadCancel = MakeMove(TEXT("M_Bad"), TEXT("Bad"), 0.1f, 0.1f, 0.1f, 0.5f, 14.f);
	TestFalse(TEXT("Cancel past the end refused"), Guard->TryStartAttack(BadCancel));
	TestEqual(TEXT("Refused moves leave Idle"), static_cast<int32>(Guard->GetState()),
		static_cast<int32>(EAshCombatState::Idle));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshAttackCancelAndChainTest,
	"System.Ashes.Combat.AttackCancelAndChain",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshAttackCancelAndChainTest::RunTest(const FString& Parameters)
{
	// Pure chain rule: lights must go 1 -> 2 -> 3 -> 1. Anything
	// else starting fresh (a heavy, or a light after a heavy) is fine.
	TestTrue(TEXT("Light 1 chains to Light 2"), UAshCombatComponent::IsValidChainNext(SwordLight1(), SwordLight2()));
	TestTrue(TEXT("Light 2 chains to Light 3"), UAshCombatComponent::IsValidChainNext(SwordLight2(), SwordLight3()));
	TestTrue(TEXT("Light 3 chains back to Light 1"), UAshCombatComponent::IsValidChainNext(SwordLight3(), SwordLight1()));
	TestFalse(TEXT("Light 1 does not skip to Light 3"), UAshCombatComponent::IsValidChainNext(SwordLight1(), SwordLight3()));
	TestFalse(TEXT("Light 1 does not repeat"), UAshCombatComponent::IsValidChainNext(SwordLight1(), SwordLight1()));
	TestTrue(TEXT("Heavy starts a light chain"), UAshCombatComponent::IsValidChainNext(SwordHeavy(), SwordLight1()));
	TestTrue(TEXT("Light breaks into a heavy"), UAshCombatComponent::IsValidChainNext(SwordLight1(), SwordHeavy()));

	// Buffered chain: press Light 2 during Light 1 recovery, before
	// the cancel point; it fires when the cancel point arrives.
	UAshCombatComponent* Combat = MakeCombat();
	TestTrue(TEXT("Light 1 starts"), Combat->TryStartAttack(SwordLight1()));
	Combat->Advance(0.50f);
	TestFalse(TEXT("Press before the cancel point does not start yet"), Combat->TryStartAttack(SwordLight2()));
	TestEqual(TEXT("State still Attack after buffering"), static_cast<int32>(Combat->GetState()),
		static_cast<int32>(EAshCombatState::Attack));
	TestTrue(TEXT("An attack is buffered"), Combat->HasBufferedInput());
	TestEqual(TEXT("Buffered input is Attack"), static_cast<int32>(Combat->GetBufferedInput()),
		static_cast<int32>(EAshBufferedInput::Attack));
	TestEqual(TEXT("Buffered time remaining at 0.50"), Combat->GetBufferedTimeRemaining(), 0.35f, 1e-4f);
	FAshMoveRow Current;
	TestTrue(TEXT("Current move readable while buffered"), Combat->GetCurrentMove(Current));
	TestEqual(TEXT("Current move still Light 1 before the cancel point"), Current.Id, FName(TEXT("M_SwordLight1")));
	Combat->Advance(0.10f);
	TestTrue(TEXT("Chain fires at the cancel point"), Combat->HasCurrentMove() && Combat->GetCurrentMove(Current)
		&& Current.Id == FName(TEXT("M_SwordLight2")));
	TestEqual(TEXT("Elapsed resets on the chain"), Combat->GetAttackElapsed(), 0.f, 1e-4f);
	TestFalse(TEXT("Buffer consumed by the chain"), Combat->HasBufferedInput());

	// Light 2 (cancel 0.53) buffers Light 3, which wraps to Light 1.
	Combat->Advance(0.40f);
	TestFalse(TEXT("Light 3 buffered before Light 2 cancel"), Combat->TryStartAttack(SwordLight3()));
	Combat->Advance(0.13f);
	TestTrue(TEXT("Light 3 fires at 0.53"), Combat->GetCurrentMove(Current) && Current.Id == FName(TEXT("M_SwordLight3")));
	Combat->Advance(0.70f);
	TestFalse(TEXT("Light 1 buffered before Light 3 cancel"), Combat->TryStartAttack(SwordLight1()));
	Combat->Advance(0.10f);
	TestTrue(TEXT("Light 3 wraps to Light 1 at 0.80"), Combat->GetCurrentMove(Current) && Current.Id == FName(TEXT("M_SwordLight1")));

	// At the cancel point itself the next attack starts at once.
	UAshCombatComponent* Immediate = MakeCombat();
	TestTrue(TEXT("Light 1 starts for immediate cancel"), Immediate->TryStartAttack(SwordLight1()));
	Immediate->Advance(0.60f);
	TestTrue(TEXT("Attack at the cancel point starts at once"), Immediate->TryStartAttack(SwordLight2()));
	TestTrue(TEXT("Immediate chain is Light 2"), Immediate->GetCurrentMove(Current) && Current.Id == FName(TEXT("M_SwordLight2")));
	TestEqual(TEXT("Immediate chain elapsed resets"), Immediate->GetAttackElapsed(), 0.f, 1e-4f);

	// An invalid chain press is refused outright, not buffered.
	UAshCombatComponent* Invalid = MakeCombat();
	TestTrue(TEXT("Light 1 starts for invalid chain"), Invalid->TryStartAttack(SwordLight1()));
	Invalid->Advance(0.50f);
	TestFalse(TEXT("Light 1 to Light 3 refused"), Invalid->TryStartAttack(SwordLight3()));
	TestFalse(TEXT("Invalid chain press buffers nothing"), Invalid->HasBufferedInput());
	Invalid->Advance(0.42f);
	TestEqual(TEXT("Original Light 1 finishes undisturbed"), static_cast<int32>(Invalid->GetState()),
		static_cast<int32>(EAshCombatState::Idle));

	// A buffer pressed 0.24 s before the cancel point expires
	// (0.35 s buffer) before the cancel point arrives.
	UAshCombatComponent* Expired = MakeCombat();
	TestTrue(TEXT("Light 1 starts for expiry test"), Expired->TryStartAttack(SwordLight1()));
	Expired->Advance(0.24f);
	TestFalse(TEXT("Light 2 buffered at 0.24"), Expired->TryStartAttack(SwordLight2()));
	Expired->Advance(0.36f);
	TestTrue(TEXT("Expired buffer does not chain at 0.60"), Expired->GetCurrentMove(Current) && Current.Id == FName(TEXT("M_SwordLight1")));
	TestFalse(TEXT("Expired buffer is cleared"), Expired->HasBufferedInput());
	TestEqual(TEXT("Still in the original attack after expiry"), static_cast<int32>(Expired->GetState()),
		static_cast<int32>(EAshCombatState::Attack));

	// Pressed exactly 0.35 s before the cancel point, the buffer
	// is still live when the cancel point arrives.
	UAshCombatComponent* Edge = MakeCombat();
	TestTrue(TEXT("Light 1 starts for buffer edge"), Edge->TryStartAttack(SwordLight1()));
	Edge->Advance(0.25f);
	TestFalse(TEXT("Light 2 buffered at 0.25"), Edge->TryStartAttack(SwordLight2()));
	Edge->Advance(0.35f);
	TestTrue(TEXT("Buffer live at exactly 0.35 s chains"), Edge->GetCurrentMove(Current) && Current.Id == FName(TEXT("M_SwordLight2")));

	// The latest buffered input wins: a dodge overwrites a buffered attack.
	UAshCombatComponent* Overwrite = MakeCombat();
	TestTrue(TEXT("Light 1 starts for overwrite test"), Overwrite->TryStartAttack(SwordLight1()));
	Overwrite->Advance(0.50f);
	TestFalse(TEXT("Attack buffered"), Overwrite->TryStartAttack(SwordLight2()));
	TestFalse(TEXT("Dodge buffered over the attack"), Overwrite->TryDodge());
	TestEqual(TEXT("Buffered input is now Dodge"), static_cast<int32>(Overwrite->GetBufferedInput()),
		static_cast<int32>(EAshBufferedInput::Dodge));
	Overwrite->Advance(0.10f);
	TestEqual(TEXT("Buffered dodge fires at the cancel point"), static_cast<int32>(Overwrite->GetState()),
		static_cast<int32>(EAshCombatState::Dodge));
	TestFalse(TEXT("Dodge clears the current move"), Overwrite->HasCurrentMove());

	// Dodge at the cancel point starts at once; from Idle and Guard too.
	UAshCombatComponent* DodgeNow = MakeCombat();
	TestTrue(TEXT("Light 1 starts for dodge cancel"), DodgeNow->TryStartAttack(SwordLight1()));
	DodgeNow->Advance(0.60f);
	TestTrue(TEXT("Dodge at the cancel point starts at once"), DodgeNow->TryDodge());
	TestEqual(TEXT("State is Dodge after cancel"), static_cast<int32>(DodgeNow->GetState()),
		static_cast<int32>(EAshCombatState::Dodge));
	UAshCombatComponent* DodgeIdle = MakeCombat();
	TestTrue(TEXT("Dodge from Idle"), DodgeIdle->TryDodge());
	UAshCombatComponent* DodgeGuard = MakeCombat();
	TestTrue(TEXT("Guard entered"), DodgeGuard->TryTransitionTo(EAshCombatState::Guard));
	TestTrue(TEXT("Dodge from Guard"), DodgeGuard->TryDodge());

	// Interrupting an attack clears the move, phase and buffer.
	UAshCombatComponent* Interrupted = MakeCombat();
	TestTrue(TEXT("Light 1 starts for interrupt test"), Interrupted->TryStartAttack(SwordLight1()));
	Interrupted->Advance(0.50f);
	TestFalse(TEXT("Attack buffered before interrupt"), Interrupted->TryStartAttack(SwordLight2()));
	TestTrue(TEXT("Stagger interrupts the attack"), Interrupted->TryTransitionTo(EAshCombatState::Stagger));
	TestFalse(TEXT("Interrupt clears the move"), Interrupted->HasCurrentMove());
	TestEqual(TEXT("Interrupt clears the phase"), static_cast<int32>(Interrupted->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::None));
	TestFalse(TEXT("Interrupt clears the buffer"), Interrupted->HasBufferedInput());
	Interrupted->Advance(0.50f);
	TestEqual(TEXT("Advance in Stagger changes nothing"), static_cast<int32>(Interrupted->GetState()),
		static_cast<int32>(EAshCombatState::Stagger));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshAttackStaminaGateTest,
	"System.Ashes.Combat.AttackStaminaGate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshAttackStaminaGateTest::RunTest(const FString& Parameters)
{
	// With a stats component linked, a move's StaminaCost is spent
	// when the attack starts, and a spend the pool cannot cover
	// refuses the start without changing anything.
	UAshStatsComponent* Stats = NewObject<UAshStatsComponent>();
	Stats->InitializeWithMaxima(400, 100, 60);
	UAshCombatComponent* Combat = MakeCombat();
	Combat->SetStatsComponent(Stats);
	TestTrue(TEXT("Light 1 starts with a full pool"), Combat->TryStartAttack(SwordLight1()));
	TestEqual(TEXT("Stamina spent on start"), Stats->GetStamina(), 86.f, 1e-4f);

	Stats->InitializeWithMaxima(400, 100, 60);
	TestTrue(TEXT("Spend down to 5 stamina"), Stats->TrySpendStamina(95.f));
	UAshCombatComponent* Refused = MakeCombat();
	Refused->SetStatsComponent(Stats);
	TestFalse(TEXT("Attack refused when the pool cannot cover it"), Refused->TryStartAttack(SwordLight1()));
	TestEqual(TEXT("Refused attack leaves Idle"), static_cast<int32>(Refused->GetState()),
		static_cast<int32>(EAshCombatState::Idle));
	TestEqual(TEXT("Refused attack spends nothing"), Stats->GetStamina(), 5.f, 1e-4f);

	Stats->InitializeWithMaxima(400, 14, 60);
	UAshCombatComponent* ExactZero = MakeCombat();
	ExactZero->SetStatsComponent(Stats);
	TestTrue(TEXT("Attack may spend the pool to exactly zero"), ExactZero->TryStartAttack(SwordLight1()));
	TestEqual(TEXT("Stamina at zero after exact spend"), Stats->GetStamina(), 0.f, 1e-4f);

	// Stamina is re-checked when a buffered attack fires: start
	// Light 1 with 20, buffer Light 2, and the fire fails on 6 left.
	Stats->InitializeWithMaxima(400, 20, 60);
	UAshCombatComponent* Buffered = MakeCombat();
	Buffered->SetStatsComponent(Stats);
	TestTrue(TEXT("Light 1 starts with 20 stamina"), Buffered->TryStartAttack(SwordLight1()));
	Buffered->Advance(0.50f);
	TestFalse(TEXT("Light 2 buffered"), Buffered->TryStartAttack(SwordLight2()));
	Buffered->Advance(0.10f);
	FAshMoveRow Current;
	TestTrue(TEXT("Unfunded buffer does not chain"), Buffered->GetCurrentMove(Current) && Current.Id == FName(TEXT("M_SwordLight1")));
	TestFalse(TEXT("Unfunded buffer is consumed"), Buffered->HasBufferedInput());
	TestEqual(TEXT("Stamina untouched by the failed chain"), Stats->GetStamina(), 6.f, 1e-4f);
	Buffered->Advance(0.32f);
	TestEqual(TEXT("Original attack finishes after a failed chain"), static_cast<int32>(Buffered->GetState()),
		static_cast<int32>(EAshCombatState::Idle));

	// Without a stats component the timing still runs (M1-06 style).
	UAshCombatComponent* Bare = MakeCombat();
	TestTrue(TEXT("Attack starts with no stats component"), Bare->TryStartAttack(SwordLight1()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshAttackTimeMultiplierTest,
	"System.Ashes.Combat.AttackTimeMultiplier",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshAttackTimeMultiplierTest::RunTest(const FString& Parameters)
{
	// Weapon TimeMult (Data/weapons.csv) scales every phase and
	// the cancel point together. A 2.0 multiplier turns Light 1
	// into wind-up 0.70, active ending 0.94, cancel 1.20, total 1.84.
	UAshCombatComponent* Combat = MakeCombat();
	TestEqual(TEXT("Default time multiplier is 1.0"), Combat->GetTimeMultiplier(), 1.f, 1e-4f);
	Combat->SetTimeMultiplier(0.f);
	Combat->SetTimeMultiplier(-1.f);
	TestEqual(TEXT("Non-positive multipliers are ignored"), Combat->GetTimeMultiplier(), 1.f, 1e-4f);
	Combat->SetTimeMultiplier(2.0f);
	TestEqual(TEXT("Multiplier set"), Combat->GetTimeMultiplier(), 2.f, 1e-4f);

	TestTrue(TEXT("Light 1 starts scaled"), Combat->TryStartAttack(SwordLight1()));
	TestEqual(TEXT("Scaled total duration"), Combat->GetAttackTotalDuration(), 1.84f, 1e-4f);
	TestEqual(TEXT("Scaled cancel point"), Combat->GetCancelAt(), 1.20f, 1e-4f);
	Combat->Advance(0.69f);
	TestEqual(TEXT("Still WindUp at 0.69 scaled"), static_cast<int32>(Combat->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::WindUp));
	Combat->Advance(0.01f);
	TestEqual(TEXT("Active at 0.70 scaled"), static_cast<int32>(Combat->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::Active));
	Combat->Advance(0.23f);
	TestEqual(TEXT("Still Active at 0.93 scaled"), static_cast<int32>(Combat->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::Active));
	Combat->Advance(0.01f);
	TestEqual(TEXT("Recovery at 0.94 scaled"), static_cast<int32>(Combat->GetCurrentPhase()),
		static_cast<int32>(EAshAttackPhase::Recovery));
	Combat->Advance(0.26f);
	TestTrue(TEXT("Cancelable at 1.20 scaled"), Combat->IsCancelable());
	Combat->Advance(0.63f);
	TestEqual(TEXT("Still Attack at 1.83 scaled"), static_cast<int32>(Combat->GetState()),
		static_cast<int32>(EAshCombatState::Attack));
	Combat->Advance(0.01f);
	TestEqual(TEXT("Scaled attack finishes at 1.84"), static_cast<int32>(Combat->GetState()),
		static_cast<int32>(EAshCombatState::Idle));
	return true;
}
