#include "HH_World.h"
#include "HH_WorldLogs.h"

#define LOCTEXT_NAMESPACE "FHH_WorldModule"

void FHH_WorldModule::StartupModule()
{

}

void FHH_WorldModule::ShutdownModule()
{

}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FHH_WorldModule, HH_World)

DEFINE_LOG_CATEGORY(LogHHWorld);
