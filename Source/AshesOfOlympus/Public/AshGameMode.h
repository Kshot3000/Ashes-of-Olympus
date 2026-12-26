#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AshGameMode.generated.h"

// Spawns the player character. Levels that should be playable set this as
// their World Settings GameMode Override; without it Play spawns the
// engine default pawn and the input bindings never see a controller.
UCLASS()
class ASHESOFOLYMPUS_API AAshGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AAshGameMode();
};
