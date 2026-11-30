#include "Objectives/ObjectiveEventChannel.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"

bool UObjectiveEventChannel::PublishEvent(AActor* Source, const FObjectiveEvent& Event)
{
	if (!IsInGameThread() || !IsValid(Source) || !Source->HasAuthority() || !Event.EventTag.IsValid())
	{
		return false;
	}

	const UWorld* World = Source->GetWorld();
	if (!World || !World->IsGameWorld() || World->GetNetMode() == NM_Client)
	{
		return false;
	}

	if (Event.ValueType != EObjectiveValueType::Integer && Event.ValueType != EObjectiveValueType::Boolean)
	{
		return false;
	}

	EventPublished.Broadcast(*Source, Event);
	return true;
}

FDelegateHandle UObjectiveEventChannel::AddListener(FOnObjectiveEvent::FDelegate Listener)
{
	return EventPublished.Add(MoveTemp(Listener));
}

void UObjectiveEventChannel::RemoveListener(FDelegateHandle Handle)
{
	EventPublished.Remove(Handle);
}
