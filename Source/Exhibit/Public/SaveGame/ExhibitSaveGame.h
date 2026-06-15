#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ExhibitSaveGame.generated.h"

UCLASS()
class EXHIBIT_API UExhibitSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 SaveVersion = 1;

	UPROPERTY()
	FString SaveSlotName;
};
