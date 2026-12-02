#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FHH_WorldModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;
};
