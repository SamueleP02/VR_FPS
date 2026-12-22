#include "XRGameInstance.h"

void UXRGameInstance::SetTargetLevel(FName NewTargetLevel)
{
	TargetLevel = NewTargetLevel;
}

FName UXRGameInstance::GetTargetLevel() const
{
	return TargetLevel;
}

void UXRGameInstance::SetTargetLevelByEnum(E_TargetLevels NewTargetLevel)
{
	SetTargetLevel(XRTargetLevel::ToLevelName(NewTargetLevel));
}

E_TargetLevels UXRGameInstance::GetTargetLevelAsEnum() const
{
	return XRTargetLevel::FromLevelName(TargetLevel);
}
