#include "Objectives/ObjectiveManagerComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "Objectives/ObjectiveDataAsset.h"
#include "Objectives/ObjectiveEventChannel.h"

bool FObjectiveConditionProgress::IsMet(const FObjectiveConditionDefinition& Condition) const
{
	if (Condition.ValueType == EObjectiveValueType::Integer)
	{
		return IntegerValue >= Condition.TargetInteger;
	}

	return bHasBooleanValue && bBooleanValue == Condition.bTargetBoolean;
}

UObjectiveManagerComponent::UObjectiveManagerComponent()
{
	SetIsReplicatedByDefault(true);
}

void UObjectiveManagerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, State);
}

bool UObjectiveManagerComponent::CanModifyState() const
{
	const AActor* Owner = GetOwner();
	const UWorld* World = GetWorld();
	return Owner && Owner->HasAuthority() && World && World->IsGameWorld() && World->GetNetMode() != NM_Client;
}

bool UObjectiveManagerComponent::ValidateRunnableDefinition(const UObjectiveDataAsset* Definition, FString& OutError)
{
	if (!IsValid(Definition))
	{
		OutError = TEXT("Assign an objective definition.");
		return false;
	}

	if (!Definition->ValidateDefinition(OutError))
	{
		return false;
	}

	if (Definition->EventChannels.IsEmpty())
	{
		OutError = TEXT("Assign at least one event channel before starting an objective.");
		return false;
	}

	return true;
}

bool UObjectiveManagerComponent::StartObjective(UObjectiveDataAsset* Definition, FString& OutError)
{
	OutError.Reset();

	if (!CanModifyState())
	{
		OutError = TEXT("Start the objective on the server.");
		return false;
	}

	if (State.Status == EObjectiveStatus::Active)
	{
		OutError = TEXT("An objective is already active.");
		return false;
	}

	if (!ValidateRunnableDefinition(Definition, OutError))
	{
		return false;
	}

	UnbindEventChannels();
	State.Definition = Definition;
	State.Status = EObjectiveStatus::Active;
	ActivateTask(0);
	BindEventChannels();
	NotifyStateChanged();
	return true;
}

bool UObjectiveManagerComponent::GetCurrentTask(FObjectiveTaskDefinition& OutTask) const
{
	OutTask = FObjectiveTaskDefinition();
	if (!State.Definition || !State.Definition->Tasks.IsValidIndex(State.TaskIndex))
	{
		return false;
	}

	OutTask = State.Definition->Tasks[State.TaskIndex];
	return true;
}

void UObjectiveManagerComponent::ActivateTask(int32 TaskIndex)
{
	State.TaskIndex = TaskIndex;
	State.Progress.Reset();
	State.Progress.SetNum(State.Definition->Tasks[TaskIndex].Conditions.Num());
}

void UObjectiveManagerComponent::BindEventChannels()
{
	for (UObjectiveEventChannel* Channel : State.Definition->EventChannels)
	{
		FChannelSubscription& Subscription = Subscriptions.AddDefaulted_GetRef();
		Subscription.Channel = Channel;
		Subscription.Handle = Channel->AddListener(FOnObjectiveEvent::FDelegate::CreateUObject(this, &ThisClass::HandleEvent));
	}
}

void UObjectiveManagerComponent::UnbindEventChannels()
{
	for (const FChannelSubscription& Subscription : Subscriptions)
	{
		if (UObjectiveEventChannel* Channel = Subscription.Channel.Get())
		{
			Channel->RemoveListener(Subscription.Handle);
		}
	}

	Subscriptions.Reset();
}

void UObjectiveManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindEventChannels();
	Super::EndPlay(EndPlayReason);
}

bool UObjectiveManagerComponent::IsTaskComplete(
	const FObjectiveTaskDefinition& Task, const TArray<FObjectiveConditionProgress>& Progress)
{
	int32 CompletedConditions = 0;
	for (int32 Index = 0; Index < Task.Conditions.Num(); ++Index)
	{
		if (Progress[Index].IsMet(Task.Conditions[Index]))
		{
			++CompletedConditions;
		}
	}

	if (Task.ConditionMode == EObjectiveConditionMode::All)
	{
		return CompletedConditions == Task.Conditions.Num();
	}

	return CompletedConditions > 0;
}

void UObjectiveManagerComponent::HandleEvent(const AActor& Source, const FObjectiveEvent& Event)
{
	// The asset can be shared across PIE worlds, even when each world has its own Game State.
	if (State.Status != EObjectiveStatus::Active || !CanModifyState() || Source.GetWorld() != GetWorld())
	{
		return;
	}

	if (!State.Definition || !State.Definition->Tasks.IsValidIndex(State.TaskIndex))
	{
		return;
	}

	const FObjectiveTaskDefinition& Task = State.Definition->Tasks[State.TaskIndex];
	if (State.Progress.Num() != Task.Conditions.Num())
	{
		return;
	}

	bool bProgressChanged = false;

	for (int32 Index = 0; Index < Task.Conditions.Num(); ++Index)
	{
		const FObjectiveConditionDefinition& Condition = Task.Conditions[Index];
		const bool bSubjectMatches = !Condition.RequiredSubjectTag.IsValid() ||
			Condition.RequiredSubjectTag == Event.SubjectTag;
		if (Condition.EventTag != Event.EventTag || Condition.ValueType != Event.ValueType || !bSubjectMatches)
		{
			continue;
		}

		FObjectiveConditionProgress& Progress = State.Progress[Index];
		if (Condition.ValueType == EObjectiveValueType::Integer)
		{
			const int64 Sum = static_cast<int64>(Progress.IntegerValue) + Event.IntegerValue;
			const int32 NewValue = static_cast<int32>(FMath::Clamp<int64>(Sum, 0, Condition.TargetInteger));
			bProgressChanged |= Progress.IntegerValue != NewValue;
			Progress.IntegerValue = NewValue;
		}
		else
		{
			bProgressChanged |= !Progress.bHasBooleanValue || Progress.bBooleanValue != Event.bBooleanValue;
			Progress.bHasBooleanValue = true;
			Progress.bBooleanValue = Event.bBooleanValue;
		}
	}

	if (!bProgressChanged)
	{
		return;
	}

	if (IsTaskComplete(Task, State.Progress))
	{
		const int32 NextTaskIndex = State.TaskIndex + 1;
		if (State.Definition->Tasks.IsValidIndex(NextTaskIndex))
		{
			ActivateTask(NextTaskIndex);
		}
		else
		{
			State.Status = EObjectiveStatus::Succeeded;
			UnbindEventChannels();
		}
	}

	NotifyStateChanged();
}

void UObjectiveManagerComponent::NotifyStateChanged()
{
	GetOwner()->ForceNetUpdate();
	OnObjectiveChanged.Broadcast();
}

void UObjectiveManagerComponent::OnRep_State()
{
	OnObjectiveChanged.Broadcast();
}
