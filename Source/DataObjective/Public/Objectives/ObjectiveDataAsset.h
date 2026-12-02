#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Objectives/ObjectiveTypes.h"
#include "ObjectiveDataAsset.generated.h"

class UObjectiveEventChannel;

UCLASS(BlueprintType)
class DATAOBJECTIVE_API UObjectiveDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	FName ObjectiveId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective", meta = (MultiLine = true))
	FText Description;

	// Increment when changes to this mission make old checkpoints incompatible.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective|Checkpoints", meta = (ClampMin = "1"))
	int32 CheckpointVersion = 1;

	// Tasks run in the order authored here.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	TArray<FObjectiveTaskDefinition> Tasks;

	// Assign the same assets that gameplay actors publish to.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective|Events")
	TArray<TObjectPtr<UObjectiveEventChannel>> EventChannels;

	bool ValidateDefinition(FString& OutError) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
