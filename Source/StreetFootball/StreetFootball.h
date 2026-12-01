// StreetFootball module interface.
#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

class FStreetFootballModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
