#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SaveGameSubsystem.generated.h"

class UExhibitSaveGame;

UCLASS()
class EXHIBIT_API USaveGameSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "SaveGame")
	bool SaveGame(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "SaveGame")
	UExhibitSaveGame* LoadGame(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "SaveGame")
	void DeleteSlot(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "SaveGame")
	TArray<int32> GetAllSlots() const;
};
