#include "AshObolComponent.h"

UAshObolComponent::UAshObolComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UAshObolComponent::AddObols(int32 Amount)
{
	if (Amount <= 0)
	{
		return false;
	}
	Obols += Amount;
	return true;
}

int32 UAshObolComponent::DropAllAt(const FVector& Location)
{
	// A death before the pickup loses the waiting drop
	// (document 02), whether or not anything new drops.
	bHasDroppedObols = false;
	DroppedObols = 0;
	if (Obols <= 0)
	{
		return 0;
	}
	DroppedObols = Obols;
	Obols = 0;
	DropLocation = Location;
	bHasDroppedObols = true;
	OnObolsDropped.Broadcast(DroppedObols, DropLocation);
	return DroppedObols;
}

int32 UAshObolComponent::PickupDropped()
{
	if (!bHasDroppedObols)
	{
		return 0;
	}
	const int32 Amount = DroppedObols;
	Obols += Amount;
	DroppedObols = 0;
	bHasDroppedObols = false;
	OnObolsPickedUp.Broadcast(Amount);
	return Amount;
}
