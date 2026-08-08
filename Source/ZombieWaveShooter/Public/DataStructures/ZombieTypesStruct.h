#pragma once

#include "CoreMinimal.h"
#include "AI/ZombieBase.h"
#include "ZombieTypesStruct.generated.h"

USTRUCT(BlueprintType)
struct FZombieType
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zombie")
    TSubclassOf<AZombieBase> ZombieClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zombie", meta = (ClampMin = "0.0"))
    float SpawnRate = 1.0f;
};