#include "AshEnemyBrainComponent.h"
#include "AshCombatComponent.h"

bool UAshEnemyAttackGate::TryAcquire(FName OwnerId)
{
	if (OwnerId.IsNone() || Attackers.Contains(OwnerId) || Attackers.Num() >= MaxAttackers)
	{
		return false;
	}
	Attackers.Add(OwnerId);
	return true;
}

void UAshEnemyAttackGate::Release(FName OwnerId)
{
	Attackers.Remove(OwnerId);
}

bool UAshEnemyAttackGate::IsAttacking(FName OwnerId) const
{
	return !OwnerId.IsNone() && Attackers.Contains(OwnerId);
}

void UAshEnemyAttackGate::Reset()
{
	Attackers.Reset();
}

UAshEnemyBrainComponent::UAshEnemyBrainComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	RandomStream.Initialize(20261226);
}

void UAshEnemyBrainComponent::SetCombatComponent(UAshCombatComponent* InCombatComponent)
{
	CombatComponent = InCombatComponent;
}

void UAshEnemyBrainComponent::SetEnemyRow(const FAshEnemyRow& Row)
{
	EnemyId = Row.Id;
	HitDamage = Row.HitDamage;
	Obols = Row.Obols;
}

void UAshEnemyBrainComponent::SetMoves(const TArray<FAshMoveRow>& InMoves)
{
	Moves = InMoves;
	CooldownRemaining.Reset();
}

float UAshEnemyBrainComponent::GetCooldownRemaining(FName MoveId) const
{
	const float* Remaining = CooldownRemaining.Find(MoveId);
	return Remaining != nullptr ? *Remaining : 0.f;
}

FName UAshEnemyBrainComponent::GateKey() const
{
	// InstanceId is unique per enemy; fall back to the row
	// Id for a lone, unlabelled enemy.
	return InstanceId.IsNone() ? EnemyId : InstanceId;
}

bool UAshEnemyBrainComponent::TryAttack(const FAshAttackSituation& Situation,
	UAshEnemyAttackGate* Gate)
{
	if (CombatComponent == nullptr || CombatComponent->GetState() != EAshCombatState::Idle)
	{
		return false;
	}

	TArray<FAshAttackCandidate> Candidates;
	Candidates.Reserve(Moves.Num());
	for (const FAshMoveRow& Move : Moves)
	{
		FAshAttackCandidate Candidate;
		Candidate.Move = Move;
		Candidate.CooldownRemaining = GetCooldownRemaining(Move.Id);
		Candidates.Add(Candidate);
	}

	FAshMoveRow Picked;
	FAshAttackSituation PickSituation = Situation;
	PickSituation.LastMoveId = LastMoveId;
	PickSituation.PreviousMoveId = PreviousMoveId;
	if (!UAshAttackPicker::PickMove(PickSituation, Candidates, RandomStream, Picked))
	{
		return false;
	}

	if (Gate != nullptr && !Gate->TryAcquire(GateKey()))
	{
		return false;
	}

	if (!CombatComponent->TryStartAttack(Picked))
	{
		if (Gate != nullptr)
		{
			Gate->Release(GateKey());
		}
		return false;
	}

	PreviousMoveId = LastMoveId;
	LastMoveId = Picked.Id;
	if (Picked.Cooldown > 0.f)
	{
		CooldownRemaining.Add(Picked.Id, Picked.Cooldown);
	}
	if (Gate != nullptr)
	{
		HeldGate = Gate;
		bHoldingSlot = true;
	}
	return true;
}

void UAshEnemyBrainComponent::Advance(float DeltaSeconds)
{
	if (DeltaSeconds <= 0.f)
	{
		return;
	}

	for (auto It = CooldownRemaining.CreateIterator(); It; ++It)
	{
		It.Value() -= DeltaSeconds;
		if (It.Value() <= 0.f)
		{
			It.RemoveCurrent();
		}
	}

	// The attack is over: hand the gate slot back so the
	// next waiting enemy can attack.
	if (bHoldingSlot && CombatComponent != nullptr
		&& CombatComponent->GetState() != EAshCombatState::Attack)
	{
		if (HeldGate != nullptr)
		{
			HeldGate->Release(GateKey());
		}
		HeldGate = nullptr;
		bHoldingSlot = false;
	}
}

void UAshEnemyBrainComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Advance(DeltaTime);
}
