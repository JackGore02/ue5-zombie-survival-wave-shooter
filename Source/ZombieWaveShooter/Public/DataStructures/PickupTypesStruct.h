#pragma once

#include "CoreMinimal.h"
#include "Gameplay/PickupBase.h"
#include "PickupTypesStruct.generated.h"

USTRUCT(BlueprintType)
struct FPickupType
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn Settings", meta = (ToolTip = "Pickup class to spawn"))
    TSubclassOf<APickupBase> PickupClasses;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn Settings", meta = (ClampMin = "0.0", ToolTip = "Relative probability for this"))
    float SpawnRate = 1.0f; 
};