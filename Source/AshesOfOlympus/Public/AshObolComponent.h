#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AshObolComponent.generated.h"

// The player's obol wallet and the one drop a death leaves
// behind (document 02, M1-21). Dying drops every carried
// obol at the death spot; picking the drop up returns them;
// dying again before the pickup loses the old drop -- only
// what is carried on the second death drops. The drop is
// data only, no world actor or mesh: a pickup actor, radius
// and prompt belong to the arena / interface tasks (M1-24,
// M1-23), and spending obols on levels belongs to M2-05, so
// this component only carries, drops and picks up. It runs
// with graphics off: tests drive DropAllAt and
// PickupDropped directly, with no world tick.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAshObolsDropped, int32, Amount, const FVector&, Location);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAshObolsPickedUp, int32, Amount);

UCLASS(ClassGroup=(Ashes), meta=(BlueprintSpawnableComponent))
class ASHESOFOLYMPUS_API UAshObolComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAshObolComponent();

	int32 GetObols() const { return Obols; }

	// Add a positive amount to the wallet. Zero or negative
	// amounts are refused and change nothing.
	bool AddObols(int32 Amount);

	// Drop every carried obol at Location and return how many
	// dropped. Any drop already waiting is lost first -- a
	// second death before the pickup (document 02). With
	// nothing carried, no drop is created, the waiting drop
	// is lost, and 0 is returned with no event.
	int32 DropAllAt(const FVector& Location);

	// Pick up the waiting drop: return its amount and add it
	// to the wallet. Returns 0 and changes nothing when no
	// drop waits.
	int32 PickupDropped();

	bool HasDroppedObols() const { return bHasDroppedObols; }
	int32 GetDroppedObols() const { return bHasDroppedObols ? DroppedObols : 0; }
	FVector GetDropLocation() const { return DropLocation; }

	// Fired once per non-empty drop, with the amount and the
	// death spot.
	UPROPERTY(BlueprintAssignable, Category = "Obols")
	FOnAshObolsDropped OnObolsDropped;

	// Fired once per pickup, with the amount returned.
	UPROPERTY(BlueprintAssignable, Category = "Obols")
	FOnAshObolsPickedUp OnObolsPickedUp;

private:
	int32 Obols = 0;
	int32 DroppedObols = 0;
	FVector DropLocation = FVector::ZeroVector;
	bool bHasDroppedObols = false;
};
