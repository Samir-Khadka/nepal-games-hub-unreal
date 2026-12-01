// StreetFootball module implementation.
#include "StreetFootball.h"

IMPLEMENT_MODULE(FStreetFootballModule, StreetFootball)

void FStreetFootballModule::StartupModule()
{
	UE_LOG(LogTemp, Log, TEXT("StreetFootball module started."));
}

void FStreetFootballModule::ShutdownModule()
{
	UE_LOG(LogTemp, Log, TEXT("StreetFootball module shut down."));
}
