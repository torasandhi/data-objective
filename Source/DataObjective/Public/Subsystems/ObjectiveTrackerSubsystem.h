#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ObjectiveTrackerSubsystem.generated.h"

class UObjectiveManagerComponent;

/** Saves the latest mission state in each local slot on the server. */
UCLASS()
class DATAOBJECTIVE_API UObjectiveTrackerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// CheckpointId is an optional caller-defined label. Each save replaces the slot's previous checkpoint.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Objective|Checkpoints")
	bool SaveLatestCheckpoint(UObjectiveManagerComponent* Manager, const FString& SlotName,
		FName CheckpointId, FString& OutError);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Objective|Checkpoints")
	bool LoadLatestCheckpoint(UObjectiveManagerComponent* Manager, const FString& SlotName,
		FName& OutCheckpointId, FString& OutError);

private:
	bool CanAccessCheckpoint(const UObjectiveManagerComponent* Manager, const FString& SlotName, FString& OutError) const;
};
