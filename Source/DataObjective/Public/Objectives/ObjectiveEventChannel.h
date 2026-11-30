#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Objectives/ObjectiveTypes.h"
#include "ObjectiveEventChannel.generated.h"

class AActor;

USTRUCT(BlueprintType)
struct DATAOBJECTIVE_API FObjectiveEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective Event")
	FGameplayTag EventTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective Event")
	FGameplayTag SubjectTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective Event")
	EObjectiveValueType ValueType = EObjectiveValueType::Integer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective Event",
		meta = (EditCondition = "ValueType == EObjectiveValueType::Integer", EditConditionHides))
	int32 IntegerValue = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective Event",
		meta = (EditCondition = "ValueType == EObjectiveValueType::Boolean", EditConditionHides))
	bool bBooleanValue = true;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnObjectiveEvent, const AActor&, const FObjectiveEvent&);

UCLASS(BlueprintType)
class DATAOBJECTIVE_API UObjectiveEventChannel : public UDataAsset
{
	GENERATED_BODY()

public:
	// Publishes immediately on the game thread. A true result means the event was broadcast.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Objective")
	bool PublishEvent(AActor* Source, const FObjectiveEvent& Event);

	// Channel assets can be shared between PIE worlds. Compare the source world before processing.
	FDelegateHandle AddListener(FOnObjectiveEvent::FDelegate Listener);
	void RemoveListener(FDelegateHandle Handle);

private:
	FOnObjectiveEvent EventPublished;
};
