#include "AshCharacterBase.h"
#include "AshCombatComponent.h"
#include "AshHitFeedbackComponent.h"
#include "AshStatsComponent.h"
#include "Components/CapsuleComponent.h"

AAshCharacterBase::AAshCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;

	// 1.8 m tall: 42 cm radius, 90 cm half height (document 03).
	GetCapsuleComponent()->InitCapsuleSize(42.f, 90.f);

	StatsComponent = CreateDefaultSubobject<UAshStatsComponent>(TEXT("AshStats"));
	CombatComponent = CreateDefaultSubobject<UAshCombatComponent>(TEXT("AshCombat"));
	// One wiring place: combat spends stats stamina, and ApplyHit
	// checks this component's invulnerability through the reverse
	// link SetStatsComponent makes.
	CombatComponent->SetStatsComponent(StatsComponent);
	// Hit feedback listens to this character's own incoming
	// hits; it never feeds back into the outcome.
	HitFeedbackComponent = CreateDefaultSubobject<UAshHitFeedbackComponent>(TEXT("AshHitFeedback"));
	HitFeedbackComponent->AttachToStats(StatsComponent);
}
