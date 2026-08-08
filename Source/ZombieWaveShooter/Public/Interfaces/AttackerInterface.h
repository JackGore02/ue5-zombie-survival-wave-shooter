// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "AttackerInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UAttackerInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class ZOMBIEWAVESHOOTER_API IAttackerInterface
{
	GENERATED_BODY()

public:
	virtual void PerformAttack() = 0;
	virtual void HandleAttackStart() = 0;
	virtual void HandleAttackEnd() = 0;
};
