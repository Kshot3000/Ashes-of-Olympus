#include "AshGameMode.h"

#include "AshPlayerCharacter.h"

AAshGameMode::AAshGameMode()
{
	DefaultPawnClass = AAshPlayerCharacter::StaticClass();
}
