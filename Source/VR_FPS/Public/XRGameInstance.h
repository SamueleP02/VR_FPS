#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "XRTargetLevel.h"
#include "XRGameInstance.generated.h"

UCLASS(Blueprintable, BlueprintType)
class VR_FPS_API UXRGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Level Transition")
	void SetTargetLevel(FName NewTargetLevel);

	UFUNCTION(BlueprintPure, Category = "Level Transition")
	FName GetTargetLevel() const;

	UFUNCTION(BlueprintCallable, Category = "Level Transition")
	void SetTargetLevelByEnum(E_TargetLevels NewTargetLevel);

	UFUNCTION(BlueprintPure, Category = "Level Transition")
	E_TargetLevels GetTargetLevelAsEnum() const;

	// La destinazione rimane disponibile durante il passaggio attraverso il livello di transizione.
	UPROPERTY(BlueprintReadWrite, Category = "Level Transition")
	FName TargetLevel = NAME_None;
};
