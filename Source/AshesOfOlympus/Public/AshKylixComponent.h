#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AshKylixComponent.generated.h"

class UAshStatsComponent;
class UAshCombatComponent;
struct FAshHit;

// Broadcast when a sip starts.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAshDrinkStarted);
// Broadcast when the heal lands, with the amount restored.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAshDrinkHealed, float, Amount);
// Broadcast once when a sip ends, healed or cancelled. The sip
// was spent when the drink started, in both cases.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAshDrinkEnded, bool, bHealed);

// The Kylix (document 02): a flask of sips, starting with 4 and
// reaching 14. A sip takes 1.3 seconds and heals at 0.8 seconds
// (45% of max health + 60, through UAshMath). A landed hit
// before the heal cancels it, but the sip is still used; a hit
// after the heal ends the drink with the heal kept. Sips only
// restore health for now; the wine/honey split is M2-G12.
//
// Timing runs on Advance, so the Kylix works with graphics off.
// While drinking, combat is in the Drink state, which refuses
// every other action.
UCLASS()
class ASHESOFOLYMPUS_API UAshKylixComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAshKylixComponent();

	// Sips on hand. Starts at StartingSips, clamped to MaxSips.
	UFUNCTION(BlueprintCallable, Category = "Kylix")
	int32 GetSips() const { return Sips; }

	UFUNCTION(BlueprintCallable, Category = "Kylix")
	int32 GetMaxSips() const { return MaxSips; }

	UFUNCTION(BlueprintCallable, Category = "Kylix")
	void SetSips(int32 NewSips);

	// Raises (or lowers) the cap; current sips clamp down to it.
	UFUNCTION(BlueprintCallable, Category = "Kylix")
	void SetMaxSips(int32 NewMaxSips);

	// Back to a full flask (hearth rest, document 02).
	UFUNCTION(BlueprintCallable, Category = "Kylix")
	void RefillSips() { Sips = FMath::Max(0, MaxSips); }

	// Links the stats component the heal restores and the hit
	// listener that cancels a sip. Replacing it re-binds the
	// listener; passing nullptr unbinds.
	UFUNCTION(BlueprintCallable, Category = "Kylix")
	void SetStatsComponent(UAshStatsComponent* NewStats);
	UAshStatsComponent* GetStatsComponent() const { return StatsComponent; }

	// Links the combat component the Drink state is entered in.
	UFUNCTION(BlueprintCallable, Category = "Kylix")
	void SetCombatComponent(UAshCombatComponent* NewCombat);
	UAshCombatComponent* GetCombatComponent() const { return CombatComponent; }

	// Starts a sip. Spends one sip immediately, enters Drink,
	// and the heal lands when Advance reaches HealAtTime. Refused
	// (spending nothing) while drinking, with no sips, with no
	// stats link, or from any combat state other than Idle.
	bool TryDrink();

	bool IsDrinking() const { return bDrinking; }
	float GetDrinkElapsed() const { return DrinkElapsed; }

	void Advance(float DeltaSeconds);

	UPROPERTY(BlueprintAssignable, Category = "Kylix")
	FOnAshDrinkStarted OnDrinkStarted;

	UPROPERTY(BlueprintAssignable, Category = "Kylix")
	FOnAshDrinkHealed OnDrinkHealed;

	UPROPERTY(BlueprintAssignable, Category = "Kylix")
	FOnAshDrinkEnded OnDrinkEnded;

	// Starting sips, before any cup upgrades.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kylix")
	int32 StartingSips = 4;

	// Maximum sips, reached with cup upgrades (document 02).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kylix")
	int32 MaxSips = 14;

	// Length of one sip (document 02).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kylix")
	float SipDuration = 1.3f;

	// Seconds into the sip when the heal lands (document 02).
	// Must be shorter than SipDuration.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kylix")
	float HealAtTime = 0.8f;

protected:
	void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	// Ends the current drink and reports whether the heal landed.
	// The sip was already spent at the start, so a cancel and a
	// finish cost the same.
	void EndDrink();

	// A landed hit (UAshStatsComponent::OnHitResolved): cancels
	// the drink. Hits that miss, are parried, or are invulnerable
	// never reach this, so they do not cancel.
	UFUNCTION()
	void HandleHitResolved(const FAshHit& Hit, float DamageDealt);

	UAshStatsComponent* StatsComponent = nullptr;
	UAshCombatComponent* CombatComponent = nullptr;

	int32 Sips = 4;
	bool bDrinking = false;
	bool bHealed = false;
	float DrinkElapsed = 0.f;
};
