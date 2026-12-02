#include "Objectives/ObjectiveDataAsset.h"

#include "Objectives/ObjectiveEventChannel.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

bool UObjectiveDataAsset::ValidateDefinition(FString& OutError) const
{
	OutError.Reset();

	if (ObjectiveId.IsNone() || Tasks.IsEmpty())
	{
		OutError = TEXT("An objective needs an ID and at least one task.");
		return false;
	}

	if (CheckpointVersion < 1)
	{
		OutError = TEXT("The checkpoint version must be positive.");
		return false;
	}

	TSet<const UObjectiveEventChannel*> UniqueChannels;
	for (const UObjectiveEventChannel* Channel : EventChannels)
	{
		if (!IsValid(Channel) || UniqueChannels.Contains(Channel))
		{
			OutError = TEXT("Configured objective event channels must be valid and unique.");
			return false;
		}
		UniqueChannels.Add(Channel);
	}

	TSet<FName> TaskIds;
	for (const FObjectiveTaskDefinition& Task : Tasks)
	{
		if (Task.TaskId.IsNone() || TaskIds.Contains(Task.TaskId) || Task.Conditions.IsEmpty())
		{
			OutError = FString::Printf(TEXT("Task '%s' needs a unique ID and at least one condition."),
				*Task.TaskId.ToString());
			return false;
		}
		TaskIds.Add(Task.TaskId);

		if (Task.ConditionMode != EObjectiveConditionMode::All && Task.ConditionMode != EObjectiveConditionMode::Any)
		{
			OutError = FString::Printf(TEXT("Task '%s' needs a valid condition mode."), *Task.TaskId.ToString());
			return false;
		}

		TSet<FName> ConditionIds;
		for (const FObjectiveConditionDefinition& Condition : Task.Conditions)
		{
			if (Condition.ConditionId.IsNone() || ConditionIds.Contains(Condition.ConditionId) ||
				!Condition.EventTag.IsValid())
			{
				OutError = FString::Printf(TEXT("Each condition in '%s' needs a unique ID and a valid event tag."),
					*Task.TaskId.ToString());
				return false;
			}
			ConditionIds.Add(Condition.ConditionId);

			if (Condition.ValueType != EObjectiveValueType::Integer && Condition.ValueType != EObjectiveValueType::Boolean)
			{
				OutError = FString::Printf(TEXT("Condition '%s' needs a valid value type."), *Condition.ConditionId.ToString());
				return false;
			}

			if (Condition.ValueType == EObjectiveValueType::Integer && Condition.TargetInteger < 1)
			{
				OutError = FString::Printf(TEXT("Integer condition '%s' in '%s' needs a positive target."),
					*Condition.ConditionId.ToString(), *Task.TaskId.ToString());
				return false;
			}
		}
	}

	return true;
}

#if WITH_EDITOR
EDataValidationResult UObjectiveDataAsset::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult ParentResult = Super::IsDataValid(Context);

	FString Error;
	if (!ValidateDefinition(Error))
	{
		Context.AddError(FText::FromString(Error));
		return EDataValidationResult::Invalid;
	}

	if (ParentResult == EDataValidationResult::Invalid)
	{
		return ParentResult;
	}

	return EDataValidationResult::Valid;
}
#endif
