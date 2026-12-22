#include "XRTargetLevel.h"

FName XRTargetLevel::ToLevelName(E_TargetLevels Level)
{
	switch (Level)
	{
	case E_TargetLevels::Menu:
		return FName(TEXT("LVL_Menu"));
	case E_TargetLevels::Transition:
		return FName(TEXT("LVL_Transition"));
	case E_TargetLevels::Tutorial:
		return FName(TEXT("LVL_Tutorial"));
	case E_TargetLevels::Gameplay:
		return FName(TEXT("LVL_Gameplay"));
	default:
		return NAME_None;
	}
}

E_TargetLevels XRTargetLevel::FromLevelName(FName LevelName)
{
	if (LevelName == FName(TEXT("LVL_Menu")))
	{
		return E_TargetLevels::Menu;
	}
	if (LevelName == FName(TEXT("LVL_Transition")))
	{
		return E_TargetLevels::Transition;
	}
	if (LevelName == FName(TEXT("LVL_Tutorial")))
	{
		return E_TargetLevels::Tutorial;
	}
	if (LevelName == FName(TEXT("LVL_Gameplay")))
	{
		return E_TargetLevels::Gameplay;
	}
	return E_TargetLevels::None;
}
