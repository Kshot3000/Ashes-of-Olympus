#pragma once

#include "CoreMinimal.h"

class FAshesTestsModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
