// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "DamageableInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UDamageableInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Interface class to define damage and death functions
 */
class ZOMBIEWAVESHOOTER_API IDamageableInterface
{
	GENERATED_BODY()

public:
	virtual float TakeDamage(float Damage) = 0;
	virtual void OnDeath() = 0;
};
