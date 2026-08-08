#pragma once

#include "CoreMinimal.h"
#include "InventoryStruct.generated.h"

USTRUCT(BlueprintType)
struct FInventoryStruct
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Item", meta = (ToolTip = "Reference to the actual item actor"))
    AActor* Item = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|UI", meta = (ToolTip = "Icon displayed in inventory"))
    UTexture2D* ItemImage = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|UI", meta = (ToolTip = "Text shown when item can be picked up"))
    FText PickupText = FText::FromString("Pick up item");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|UI", meta = (ToolTip = "Text shown when item can be used"))
    FText ActionText = FText::FromString("Use item");
};
