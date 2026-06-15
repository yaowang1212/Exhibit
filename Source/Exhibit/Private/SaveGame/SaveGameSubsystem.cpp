#include "SaveGame/SaveGameSubsystem.h"
#include "SaveGame/ExhibitSaveGame.h"
#include "Kismet/GameplayStatics.h"

void USaveGameSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UE_LOG(LogTemp, Log, TEXT("存档子系统初始化"));
}

bool USaveGameSubsystem::SaveGame(int32 SlotIndex)
{
	return false;
}

UExhibitSaveGame* USaveGameSubsystem::LoadGame(int32 SlotIndex)
{
	return nullptr;
}

void USaveGameSubsystem::DeleteSlot(int32 SlotIndex)
{
}

TArray<int32> USaveGameSubsystem::GetAllSlots() const
{
	return {};
}
