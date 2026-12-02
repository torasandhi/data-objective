#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Objectives/ObjectiveManagerComponent.h"
#include "ObjectiveSaveGame.generated.h"

class UObjectiveDataAsset;

USTRUCT()
struct FObjectiveSavedCondition
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FName ConditionId = NAME_None;

	UPROPERTY(SaveGame)
	EObjectiveValueType ValueType = EObjectiveValueType::Integer;

	UPROPERTY(SaveGame)
	FObjectiveConditionProgress Progress;
};

USTRUCT()
struct FObjectiveCheckpoint
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FName ObjectiveId = NAME_None;

	UPROPERTY(SaveGame)
	int32 ObjectiveVersion = 0;

	UPROPERTY(SaveGame)
	FName TaskId = NAME_None;

	UPROPERTY(SaveGame)
	EObjectiveStatus Status = EObjectiveStatus::Inactive;

	UPROPERTY(SaveGame)
	TArray<FObjectiveSavedCondition> Conditions;
};

UCLASS()
class UObjectiveSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 LatestFormatVersion = 1;

	UPROPERTY(SaveGame)
	int32 FormatVersion = 0;

	UPROPERTY(SaveGame)
	FName CheckpointId = NAME_None;

	UPROPERTY(SaveGame)
	TSoftObjectPtr<UObjectiveDataAsset> Definition;

	UPROPERTY(SaveGame)
	FObjectiveCheckpoint Checkpoint;
};
