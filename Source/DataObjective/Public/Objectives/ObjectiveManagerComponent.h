#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Objectives/ObjectiveTypes.h"
#include "ObjectiveManagerComponent.generated.h"

class UObjectiveDataAsset;
class UObjectiveEventChannel;
class UObjectiveTrackerSubsystem;
struct FObjectiveCheckpoint;
struct FObjectiveEvent;

UENUM(BlueprintType)
enum class EObjectiveStatus : uint8
{
	Inactive,
	Active,
	Succeeded
};

USTRUCT(BlueprintType)
struct DATAOBJECTIVE_API FObjectiveConditionProgress
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Objective")
	int32 IntegerValue = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Objective")
	bool bHasBooleanValue = false;

	UPROPERTY(BlueprintReadOnly, Category = "Objective")
	bool bBooleanValue = false;

	bool IsMet(const FObjectiveConditionDefinition& Condition) const;
};

USTRUCT(BlueprintType)
struct DATAOBJECTIVE_API FObjectiveState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Objective")
	TObjectPtr<UObjectiveDataAsset> Definition = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Objective")
	EObjectiveStatus Status = EObjectiveStatus::Inactive;

	UPROPERTY(BlueprintReadOnly, Category = "Objective")
	int32 TaskIndex = INDEX_NONE;

	// Entries correspond to the current task's conditions in definition order.
	UPROPERTY(BlueprintReadOnly, Category = "Objective")
	TArray<FObjectiveConditionProgress> Progress;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnObjectiveChanged);

UCLASS(BlueprintType, ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class DATAOBJECTIVE_API UObjectiveManagerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UObjectiveManagerComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Objective")
	bool StartObjective(UObjectiveDataAsset* Definition, FString& OutError);

	UFUNCTION(BlueprintPure, Category = "Objective")
	const FObjectiveState& GetObjectiveState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Objective")
	bool GetCurrentTask(FObjectiveTaskDefinition& OutTask) const;

	// Read the current state upon binding and each time this event fires.
	UPROPERTY(BlueprintAssignable, Category = "Objective")
	FOnObjectiveChanged OnObjectiveChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	friend class UObjectiveTrackerSubsystem;

	struct FChannelSubscription
	{
		TWeakObjectPtr<UObjectiveEventChannel> Channel;
		FDelegateHandle Handle;
	};

	bool CanModifyState() const;
	static bool ValidateRunnableDefinition(const UObjectiveDataAsset* Definition, FString& OutError);
	static bool IsTaskComplete(const FObjectiveTaskDefinition& Task, const TArray<FObjectiveConditionProgress>& Progress);
	void ActivateTask(int32 TaskIndex);
	void BindEventChannels();
	void UnbindEventChannels();
	void HandleEvent(const AActor& Source, const FObjectiveEvent& Event);
	void NotifyStateChanged();

	bool CaptureCheckpoint(FObjectiveCheckpoint& OutCheckpoint, FString& OutError) const;
	bool RestoreCheckpoint(UObjectiveDataAsset* Definition, const FObjectiveCheckpoint& Checkpoint, FString& OutError);

	UFUNCTION()
	void OnRep_State();

	UPROPERTY(Transient, ReplicatedUsing = OnRep_State)
	FObjectiveState State;

	TArray<FChannelSubscription> Subscriptions;
};
