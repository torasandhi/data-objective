#include "Objectives/ObjectiveManagerComponent.h"

#include "ObjectiveSaveGame.h"
#include "Objectives/ObjectiveDataAsset.h"

bool UObjectiveManagerComponent::CaptureCheckpoint(FObjectiveCheckpoint& OutCheckpoint, FString& OutError) const
{
	if ((State.Status != EObjectiveStatus::Active && State.Status != EObjectiveStatus::Succeeded) ||
		!State.Definition || !State.Definition->Tasks.IsValidIndex(State.TaskIndex))
	{
		OutError = TEXT("Start a mission before saving a checkpoint.");
		return false;
	}

	const FObjectiveTaskDefinition& Task = State.Definition->Tasks[State.TaskIndex];
	if (State.Progress.Num() != Task.Conditions.Num())
	{
		OutError = TEXT("The task definition changed while the objective was running.");
		return false;
	}

	OutCheckpoint.ObjectiveId = State.Definition->ObjectiveId;
	OutCheckpoint.ObjectiveVersion = State.Definition->CheckpointVersion;
	OutCheckpoint.TaskId = Task.TaskId;
	OutCheckpoint.Status = State.Status;
	OutCheckpoint.Conditions.Reset(Task.Conditions.Num());
	for (int32 Index = 0; Index < Task.Conditions.Num(); ++Index)
	{
		FObjectiveSavedCondition& SavedCondition = OutCheckpoint.Conditions.AddDefaulted_GetRef();
		SavedCondition.ConditionId = Task.Conditions[Index].ConditionId;
		SavedCondition.ValueType = Task.Conditions[Index].ValueType;
		SavedCondition.Progress = State.Progress[Index];
	}

	return true;
}

bool UObjectiveManagerComponent::RestoreCheckpoint(
	UObjectiveDataAsset* Definition, const FObjectiveCheckpoint& Checkpoint, FString& OutError)
{
	if (!CanModifyState())
	{
		OutError = TEXT("Restore mission state on the server.");
		return false;
	}

	if (!ValidateRunnableDefinition(Definition, OutError))
	{
		return false;
	}

	if (Checkpoint.ObjectiveId != Definition->ObjectiveId || Checkpoint.ObjectiveVersion != Definition->CheckpointVersion)
	{
		OutError = TEXT("The checkpoint does not match the current mission definition or version.");
		return false;
	}

	if (Checkpoint.Status != EObjectiveStatus::Active && Checkpoint.Status != EObjectiveStatus::Succeeded)
	{
		OutError = TEXT("The checkpoint has an invalid mission status.");
		return false;
	}

	const int32 TaskIndex = Definition->Tasks.IndexOfByPredicate([&Checkpoint](const FObjectiveTaskDefinition& Task)
	{
		return Task.TaskId == Checkpoint.TaskId;
	});
	if (!Definition->Tasks.IsValidIndex(TaskIndex))
	{
		OutError = TEXT("The checkpoint task does not exist in this mission.");
		return false;
	}

	const FObjectiveTaskDefinition& Task = Definition->Tasks[TaskIndex];
	if (Checkpoint.Conditions.Num() != Task.Conditions.Num())
	{
		OutError = TEXT("The checkpoint does not match the task's conditions.");
		return false;
	}

	TMap<FName, const FObjectiveSavedCondition*> SavedConditions;
	for (const FObjectiveSavedCondition& Saved : Checkpoint.Conditions)
	{
		SavedConditions.Add(Saved.ConditionId, &Saved);
	}

	TArray<FObjectiveConditionProgress> RestoredProgress;
	RestoredProgress.Reserve(Task.Conditions.Num());
	for (const FObjectiveConditionDefinition& Condition : Task.Conditions)
	{
		const FObjectiveSavedCondition* const* SavedEntry = SavedConditions.Find(Condition.ConditionId);
		if (!SavedEntry || (*SavedEntry)->ValueType != Condition.ValueType)
		{
			OutError = TEXT("A checkpoint condition no longer matches the mission.");
			return false;
		}

		const FObjectiveConditionProgress& Progress = (*SavedEntry)->Progress;
		const bool bInvalidInteger = Progress.IntegerValue < 0 || Progress.IntegerValue > Condition.TargetInteger ||
			Progress.bHasBooleanValue || Progress.bBooleanValue;
		const bool bInvalidBoolean = Progress.IntegerValue != 0 || (!Progress.bHasBooleanValue && Progress.bBooleanValue);
		if ((Condition.ValueType == EObjectiveValueType::Integer && bInvalidInteger) ||
			(Condition.ValueType == EObjectiveValueType::Boolean && bInvalidBoolean))
		{
			OutError = TEXT("The checkpoint contains an invalid condition value.");
			return false;
		}

		RestoredProgress.Add(Progress);
	}

	const bool bTaskComplete = IsTaskComplete(Task, RestoredProgress);
	const bool bSucceeded = Checkpoint.Status == EObjectiveStatus::Succeeded;
	if (bTaskComplete != bSucceeded || (bSucceeded && TaskIndex != Definition->Tasks.Num() - 1))
	{
		OutError = TEXT("The checkpoint status does not agree with its progress.");
		return false;
	}

	UnbindEventChannels();
	State.Definition = Definition;
	State.Status = Checkpoint.Status;
	State.TaskIndex = TaskIndex;
	State.Progress = MoveTemp(RestoredProgress);
	if (State.Status == EObjectiveStatus::Active)
	{
		BindEventChannels();
	}

	NotifyStateChanged();
	return true;
}
