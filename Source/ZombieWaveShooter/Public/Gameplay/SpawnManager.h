// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DataStructures/PickupTypesStruct.h"
#include "DataStructures/ZombieTypesStruct.h"
#include "SpawnManager.generated.h"

UCLASS()
class ZOMBIEWAVESHOOTER_API ASpawnManager : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ASpawnManager();

	// Pickup Spawn System
	UFUNCTION(BlueprintCallable, Category = "Spawn Manager|Pickups|Spawning")
	void SpawnPickups();

	// Zombie Spawn System
	UFUNCTION(BlueprintCallable, Category = "Spawn Manager|Zombies|Spawning")
	int32 SpawnWaveZombies(int32 NumZombies);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

private:
	// Pickup Spawn Configuration
	UPROPERTY(EditAnywhere, Category = "Spawn Manager|Pickups|Spawn Settings", meta = (ClampMin = "0", ToolTip = "Maximum number of pickups that can exist at once"))
	int32 MaxPickupsToSpawn = 5;

	UPROPERTY(EditAnywhere, Category = "Spawn Manager|Pickups|Spawn Settings", meta = (ToolTip = "Available pickup types and their spawn rates"))
	TArray<FPickupType> PickupTypes;

	UPROPERTY(EditAnywhere, Category = "Spawn Manager|Pickups|Spawn Settings", meta = (ToolTip = "Actor tag used to identify pickup target points"))
	FName PickupSpawnPointTag = TEXT("PickupSpawn");

	// Zombie Spawn Configuration
	UPROPERTY(EditAnywhere, Category = "Spawn Manager|Zombies|Wave Settings")
	TArray<FZombieType> ZombieTypes;

	// Pickup Spawn Helper Functions
	void SpawnPickupAtLocation(AActor* SpawnPoint);
	TArray<AActor*> FindSpawnPoints() const;
	TSubclassOf<AActor> GetRandomPickupType() const;

	// Zombie Spawn Helper Functions
	TSubclassOf<AZombieBase> GetRandomZombieType() const;
	bool SpawnZombieAtLocation(const FVector& SpawnLocation);
	FVector GetRandomNavMeshLocation() const;
	bool ValidateSpawnLocation(const FVector& ProposedLocation, FVector& ValidatedLocation) const;
};
