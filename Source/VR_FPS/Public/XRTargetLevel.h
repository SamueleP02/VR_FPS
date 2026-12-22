#pragma once

#include "CoreMinimal.h"
#include "XRTargetLevel.generated.h"

UENUM(BlueprintType)
enum class E_TargetLevels : uint8
{
	None UMETA(DisplayName = "None"),
	Menu UMETA(DisplayName = "LVL_Menu"),
	Transition UMETA(DisplayName = "LVL_Transition"),
	Tutorial UMETA(DisplayName = "LVL_Tutorial"),
	Gameplay UMETA(DisplayName = "LVL_Gameplay")
};

namespace XRTargetLevel
{
	VR_FPS_API FName ToLevelName(E_TargetLevels Level);
	VR_FPS_API E_TargetLevels FromLevelName(FName LevelName);
}
