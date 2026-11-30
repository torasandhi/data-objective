#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ObjectiveTypes.generated.h"

UENUM(BlueprintType)
enum class EObjectiveValueType : uint8
{
	Integer,
	Boolean
};

UENUM(BlueprintType)
enum class EObjectiveConditionMode : uint8
{
	All UMETA(DisplayName = "All Conditions"),
	Any UMETA(DisplayName = "Any Condition")
};

USTRUCT(BlueprintType)
struct DATAOBJECTIVE_API FObjectiveConditionDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Condition")
	FName ConditionId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Condition")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Condition")
	FGameplayTag EventTag;

	// Leave empty to accept any subject for this event.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Condition")
	FGameplayTag RequiredSubjectTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Condition")
	EObjectiveValueType ValueType = EObjectiveValueType::Integer;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Condition",
		meta = (ClampMin = "1", EditCondition = "ValueType == EObjectiveValueType::Integer", EditConditionHides))
	int32 TargetInteger = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Condition",
		meta = (EditCondition = "ValueType == EObjectiveValueType::Boolean", EditConditionHides))
	bool bTargetBoolean = true;
};

USTRUCT(BlueprintType)
struct DATAOBJECTIVE_API FObjectiveTaskDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	FName TaskId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	EObjectiveConditionMode ConditionMode = EObjectiveConditionMode::All;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TArray<FObjectiveConditionDefinition> Conditions;
};
