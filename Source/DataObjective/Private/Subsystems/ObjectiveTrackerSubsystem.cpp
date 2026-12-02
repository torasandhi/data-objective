#include "Subsystems/ObjectiveTrackerSubsystem.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Objectives/ObjectiveDataAsset.h"
#include "Objectives/ObjectiveManagerComponent.h"
#include "Objectives/ObjectiveSaveGame.h"

bool UObjectiveTrackerSubsystem::CanAccessCheckpoint(
	const UObjectiveManagerComponent* Manager, const FString& SlotName, FString& OutError) const
{
	OutError.Reset();

	if (!IsValid(Manager) || !Manager->CanModifyState() || Manager->GetWorld()->GetGameInstance() != GetGameInstance())
	{
		OutError = TEXT("Use an objective manager from this game instance's server world.");
		return false;
	}

	if (SlotName.IsEmpty() || SlotName.Len() > 64)
	{
		OutError = TEXT("Use a checkpoint slot name between 1 and 64 characters.");
		return false;
	}

	for (TCHAR Character : SlotName)
	{
		if (!FChar::IsAlnum(Character) && Character != TEXT('_') && Character != TEXT('-'))
		{
			OutError = TEXT("Use only letters, numbers, underscores, and hyphens in the checkpoint slot name.");
			return false;
		}
	}

	return true;
}

bool UObjectiveTrackerSubsystem::SaveLatestCheckpoint(
	UObjectiveManagerComponent* Manager, const FString& SlotName, FName CheckpointId, FString& OutError)
{
	if (!CanAccessCheckpoint(Manager, SlotName, OutError))
	{
		return false;
	}

	FObjectiveCheckpoint Checkpoint;
	if (!Manager->CaptureCheckpoint(Checkpoint, OutError))
	{
		return false;
	}

	UObjectiveDataAsset* Definition = Manager->GetObjectiveState().Definition;
	if (!Definition->IsAsset())
	{
		OutError = TEXT("Assign a saved objective data asset before writing checkpoints.");
		return false;
	}

	UObjectiveSaveGame* Save = NewObject<UObjectiveSaveGame>();
	Save->FormatVersion = UObjectiveSaveGame::LatestFormatVersion;
	Save->Definition = Definition;
	Save->CheckpointId = CheckpointId;
	Save->Checkpoint = MoveTemp(Checkpoint);

	if (!UGameplayStatics::SaveGameToSlot(Save, SlotName, 0))
	{
		OutError = FString::Printf(TEXT("Could not write objective checkpoint slot '%s'."), *SlotName);
		return false;
	}

	return true;
}

bool UObjectiveTrackerSubsystem::LoadLatestCheckpoint(
	UObjectiveManagerComponent* Manager, const FString& SlotName, FName& OutCheckpointId, FString& OutError)
{
	OutCheckpointId = NAME_None;
	if (!CanAccessCheckpoint(Manager, SlotName, OutError))
	{
		return false;
	}

	UObjectiveSaveGame* Save = Cast<UObjectiveSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (!Save || Save->FormatVersion != UObjectiveSaveGame::LatestFormatVersion)
	{
		OutError = FString::Printf(TEXT("Slot '%s' does not contain a supported objective checkpoint."), *SlotName);
		return false;
	}

	UObjectiveDataAsset* Definition = Save->Definition.LoadSynchronous();
	if (!Definition)
	{
		OutError = TEXT("The saved objective asset could not be loaded.");
		return false;
	}

	if (!Manager->RestoreCheckpoint(Definition, Save->Checkpoint, OutError))
	{
		return false;
	}

	OutCheckpointId = Save->CheckpointId;
	return true;
}
