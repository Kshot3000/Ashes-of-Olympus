#include "AshCombatComponent.h"
#include "AshMath.h"
#include "AshStatsComponent.h"

UAshCombatComponent::UAshCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

bool UAshCombatComponent::IsTransitionAllowed(EAshCombatState From, EAshCombatState To)
{
	switch (From)
	{
	case EAshCombatState::Idle:
		// Idle enters every other state, but not itself.
		return To != EAshCombatState::Idle;
	case EAshCombatState::Attack:
		// Finish to Idle, cancel into Dodge or a next attack,
		// or be interrupted by Stagger or Dead.
		return To == EAshCombatState::Idle
			|| To == EAshCombatState::Attack
			|| To == EAshCombatState::Dodge
			|| To == EAshCombatState::Stagger
			|| To == EAshCombatState::Dead;
	case EAshCombatState::Dodge:
	case EAshCombatState::Parry:
	case EAshCombatState::Drink:
		// Finish to Idle, or be interrupted by Stagger or Dead.
		return To == EAshCombatState::Idle
			|| To == EAshCombatState::Stagger
			|| To == EAshCombatState::Dead;
	case EAshCombatState::Guard:
		// Release to Idle, dodge out, or be interrupted.
		return To == EAshCombatState::Idle
			|| To == EAshCombatState::Dodge
			|| To == EAshCombatState::Stagger
			|| To == EAshCombatState::Dead;
	case EAshCombatState::Stagger:
		// The stagger ends to Idle, or death.
		return To == EAshCombatState::Idle
			|| To == EAshCombatState::Dead;
	case EAshCombatState::Dead:
		// Terminal: nothing leaves Dead.
		return false;
	}
	return false;
}

bool UAshCombatComponent::TryTransitionTo(EAshCombatState NewState)
{
	if (!IsTransitionAllowed(State, NewState))
	{
		return false;
	}
	const EAshCombatState PreviousState = State;
	State = NewState;
	// Leaving Stagger disarms its guard-break timer.
	if (PreviousState == EAshCombatState::Stagger)
	{
		GuardBreakStaggerRemaining = 0.f;
	}
	// Entering or leaving Attack drops any current attack.
	if (PreviousState == EAshCombatState::Attack || NewState == EAshCombatState::Attack)
	{
		ClearAttackState();
	}
	// Entering Dodge starts its timing; leaving it drops the dodge.
	if (NewState == EAshCombatState::Dodge)
	{
		CurrentDodgeParams = UAshMath::GetDodgeParams(DodgeLoadClass);
		bHasCurrentDodge = true;
		DodgeElapsed = 0.f;
	}
	else if (PreviousState == EAshCombatState::Dodge)
	{
		ClearDodgeState();
	}
	OnStateChanged.Broadcast(PreviousState, NewState);
	return true;
}

void UAshCombatComponent::ClearAttackState()
{
	ClearBufferedInput();
	bHasCurrentMove = false;
	AttackElapsed = 0.f;
	CurrentPhase = EAshAttackPhase::None;
}

void UAshCombatComponent::ClearDodgeState()
{
	bHasCurrentDodge = false;
	DodgeElapsed = 0.f;
	CurrentDodgeParams = UAshMath::FDodgeParams{};
}

void UAshCombatComponent::ClearBufferedInput()
{
	BufferedInput = EAshBufferedInput::None;
	BufferedExpiresAt = 0.f;
}

void UAshCombatComponent::SetStatsComponent(UAshStatsComponent* InStats)
{
	StatsComponent = InStats;
	if (InStats != nullptr)
	{
		InStats->SetCombatComponent(this);
	}
}

void UAshCombatComponent::SetEquipLoad(float EquipLoad, float MaxEquipLoad)
{
	DodgeLoadClass = UAshMath::GetDodgeLoadClass(EquipLoad, MaxEquipLoad);
}

bool UAshCombatComponent::IsInvulnerable() const
{
	return CriticalAttackRemaining > 0.f || State == EAshCombatState::Dodge && bHasCurrentDodge &&
		DodgeElapsed + AttackEpsilon >= CurrentDodgeParams.InvulnerableFrom &&
		DodgeElapsed <= CurrentDodgeParams.InvulnerableTo + AttackEpsilon;
}

bool UAshCombatComponent::StartDodgeInternal()
{
	// The stamina gate runs before anything changes; TryTransitionTo then starts the timing.
	const UAshMath::FDodgeParams Params = UAshMath::GetDodgeParams(DodgeLoadClass);
	if (StatsComponent != nullptr && Params.StaminaCost > 0.f
		&& !StatsComponent->TrySpendStamina(Params.StaminaCost))
	{
		return false;
	}
	return TryTransitionTo(EAshCombatState::Dodge);
}

void UAshCombatComponent::SetTimeMultiplier(float InMultiplier)
{
	if (InMultiplier > 0.f)
	{
		TimeMultiplier = InMultiplier;
	}
}

bool UAshCombatComponent::GetCurrentMove(FAshMoveRow& OutMove) const
{
	if (!bHasCurrentMove)
	{
		return false;
	}
	OutMove = CurrentMove;
	return true;
}

float UAshCombatComponent::GetAttackTotalDuration() const
{
	if (!bHasCurrentMove)
	{
		return 0.f;
	}
	return Scaled(CurrentMove.WindUp + CurrentMove.Active + CurrentMove.Recovery);
}

float UAshCombatComponent::GetCancelAt() const
{
	if (!bHasCurrentMove)
	{
		return 0.f;
	}
	return Scaled(CurrentMove.CancelAt);
}

bool UAshCombatComponent::IsCancelable() const
{
	return State == EAshCombatState::Attack && bHasCurrentMove
		&& AttackElapsed + AttackEpsilon >= GetCancelAt();
}

float UAshCombatComponent::GetBufferedTimeRemaining() const
{
	if (BufferedInput == EAshBufferedInput::None)
	{
		return 0.f;
	}
	return FMath::Max(0.f, BufferedExpiresAt - AttackElapsed);
}

bool UAshCombatComponent::IsMoveWellFormed(const FAshMoveRow& Move) const
{
	const float Total = Move.WindUp + Move.Active + Move.Recovery;
	return Move.WindUp >= 0.f && Move.Active > 0.f && Move.Recovery >= 0.f
		&& Move.CancelAt >= 0.f && Move.CancelAt <= Total + AttackEpsilon;
}

namespace
{
// SwordLight1/2/3 carry their chain index in the AnimTag suffix; false for other tags.
bool LightChainIndex(const FAshMoveRow& Move, int32& OutIndex)
{
	const FString Tag = Move.AnimTag.ToString();
	const FString Prefix = TEXT("SwordLight");
	if (!Tag.StartsWith(Prefix))
	{
		return false;
	}
	const FString Suffix = Tag.RightChop(Prefix.Len());
	if (Suffix.IsEmpty())
	{
		return false;
	}
	int32 Value = 0;
	for (const TCHAR Ch : Suffix)
	{
		if (Ch < TEXT('0') || Ch > TEXT('9'))
		{
			return false;
		}
		Value = Value * 10 + (Ch - TEXT('0'));
	}
	OutIndex = Value;
	return true;
}
} // namespace

bool UAshCombatComponent::IsValidChainNext(const FAshMoveRow& Current, const FAshMoveRow& Next)
{
	int32 CurrentIndex = 0;
	int32 NextIndex = 0;
	if (LightChainIndex(Current, CurrentIndex) && LightChainIndex(Next, NextIndex))
	{
		// Only the lights chain by order: 1 -> 2, 2 -> 3, 3 -> 1.
		return NextIndex == CurrentIndex % 3 + 1;
	}
	return true;
}

bool UAshCombatComponent::StartAttackInternal(const FAshMoveRow& Move)
{
	// The caller has checked the transition is allowed and the
	// move is well formed; the spend is the last gate, before
	// anything changes.
	if (StatsComponent != nullptr && Move.StaminaCost > 0.f
		&& !StatsComponent->TrySpendStamina(Move.StaminaCost))
	{
		return false;
	}
	if (!TryTransitionTo(EAshCombatState::Attack))
	{
		return false;
	}
	CurrentMove = Move;
	bHasCurrentMove = true;
	AttackElapsed = 0.f;
	ClearBufferedInput();
	const EAshAttackPhase NewPhase = ComputePhase(0.f, Move);
	CurrentPhase = NewPhase;
	OnAttackPhaseChanged.Broadcast(EAshAttackPhase::None, NewPhase, Move.Id);
	return true;
}

bool UAshCombatComponent::TryStartAttack(const FAshMoveRow& Move)
{
	if (!IsMoveWellFormed(Move))
	{
		return false;
	}
	if (State == EAshCombatState::Attack && bHasCurrentMove)
	{
		if (!IsValidChainNext(CurrentMove, Move))
		{
			return false;
		}
		if (IsCancelable())
		{
			return StartAttackInternal(Move);
		}
		// Before the cancel point: buffer it. Stamina is not
		// spent now; it is re-checked when the buffer fires.
		BufferedInput = EAshBufferedInput::Attack;
		BufferedMove = Move;
		BufferedExpiresAt = AttackElapsed + InputBufferDuration;
		return false;
	}
	if (State == EAshCombatState::Idle)
	{
		return StartAttackInternal(Move);
	}
	return false;
}

bool UAshCombatComponent::TryDodge()
{
	if (State == EAshCombatState::Attack && bHasCurrentMove && !IsCancelable())
	{
		BufferedInput = EAshBufferedInput::Dodge;
		BufferedExpiresAt = AttackElapsed + InputBufferDuration;
		return false;
	}
	return StartDodgeInternal();
}

EAshAttackPhase UAshCombatComponent::ComputePhase(float Elapsed, const FAshMoveRow& Move) const
{
	if (Elapsed + AttackEpsilon >= Scaled(Move.WindUp + Move.Active))
	{
		return EAshAttackPhase::Recovery;
	}
	if (Elapsed + AttackEpsilon >= Scaled(Move.WindUp))
	{
		return EAshAttackPhase::Active;
	}
	return EAshAttackPhase::WindUp;
}

void UAshCombatComponent::Advance(float DeltaSeconds)
{
	if (DeltaSeconds <= 0.f)
	{
		return;
	}
	if (AdvanceGuardBreakStagger(DeltaSeconds) || AdvanceParryStagger(DeltaSeconds) || AdvanceParry(DeltaSeconds) || AdvanceCounterAttackTimers(DeltaSeconds))
	{
		return;
	}
	if (State == EAshCombatState::Dodge && bHasCurrentDodge)
	{
		DodgeElapsed += DeltaSeconds;
		if (DodgeElapsed + AttackEpsilon >= CurrentDodgeParams.TotalDuration)
		{
			ClearDodgeState();
			TryTransitionTo(EAshCombatState::Idle);
		}
		return;
	}
	if (State != EAshCombatState::Attack || !bHasCurrentMove)
	{
		return;
	}
	AttackElapsed += DeltaSeconds;

	// Finishing clears the attack, reports phase None, returns to Idle.
	if (AttackElapsed + AttackEpsilon >= GetAttackTotalDuration())
	{
		const EAshAttackPhase PreviousPhase = CurrentPhase;
		const FName MoveId = CurrentMove.Id;
		ClearAttackState();
		if (PreviousPhase != EAshAttackPhase::None)
		{
			OnAttackPhaseChanged.Broadcast(PreviousPhase, EAshAttackPhase::None, MoveId);
		}
		TryTransitionTo(EAshCombatState::Idle);
		return;
	}

	const EAshAttackPhase NewPhase = ComputePhase(AttackElapsed, CurrentMove);
	if (NewPhase != CurrentPhase)
	{
		const EAshAttackPhase PreviousPhase = CurrentPhase;
		CurrentPhase = NewPhase;
		OnAttackPhaseChanged.Broadcast(PreviousPhase, NewPhase, CurrentMove.Id);
	}

	if (BufferedInput == EAshBufferedInput::None)
	{
		return;
	}
	// The buffer window is inclusive at its end: it expires
	// only once elapsed has moved past the expiry by more
	// than the epsilon.
	if (AttackElapsed > BufferedExpiresAt + AttackEpsilon)
	{
		ClearBufferedInput();
		return;
	}
	if (!IsCancelable())
	{
		return;
	}
	const EAshBufferedInput Fired = BufferedInput;
	const FAshMoveRow FiredMove = BufferedMove;
	ClearBufferedInput();
	if (Fired == EAshBufferedInput::Attack)
	{
		// A failed start (stamina, chain) leaves the current
		// attack running; the buffer is already consumed.
		StartAttackInternal(FiredMove);
	}
	else
	{
		// A failed start (stamina) leaves the current attack
		// running; the buffer is already consumed.
		StartDodgeInternal();
	}
}

void UAshCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Advance(DeltaTime);
}
