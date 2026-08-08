// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ActionInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UActionInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Interface class to define UseAction and DropAction functions for the inventory
 */
class ZOMBIEWAVESHOOTER_API IActionInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Actions")
	void UseAction();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Actions")
	void DropAction(AActor* ItemToDrop);
};
