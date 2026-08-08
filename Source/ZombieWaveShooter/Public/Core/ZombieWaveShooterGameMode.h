// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Gameplay/SpawnManager.h"
#include "ZombieWaveShooterGameMode.generated.h"

UCLASS(minimalapi)
class AZombieWaveShooterGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AZombieWaveShooterGameMode();

    // Game State Functions
    void HandleGameWin();
    void HandleGameOver();

    // Wave System Functions
    UFUNCTION(BlueprintCallable, Category = "Game|Wave System")
    void StartWaveSystem();

    UFUNCTION(BlueprintCallable, Category = "Game|Wave System")
    void NotifyZombieKilled();

    // Getters
    UFUNCTION(BlueprintPure, Category = "Game|Wave System")
    int32 GetCurrentWave() const { return CurrentWave; }

    UFUNCTION(BlueprintPure, Category = "Game|Wave System")
    int32 GetMaxWaves() const { return MaxWaves; }

    UFUNCTION(BlueprintPure, Category = "Game|Wave System")
    int32 GetRemainingZombies() const { return RemainingZombiesInWave; }

protected:
    virtual void BeginPlay() override;

    // Wave System Configuration
    UPROPERTY(EditDefaultsOnly, Category = "Game|Wave Settings", meta = (ClampMin = "1"))
    int32 MaxWaves = 10;

    UPROPERTY(EditDefaultsOnly, Category = "Game|Wave Settings", meta = (ClampMin = "1"))
    int32 BaseZombiesPerWave = 5;

    UPROPERTY(EditDefaultsOnly, Category = "Game|Wave Settings", meta = (ClampMin = "0"))
    int32 AdditionalZombiesPerWave = 2;

    UPROPERTY(EditDefaultsOnly, Category = "Game|Wave Settings", meta = (ClampMin = "0"))
    int32 MaxWaveSpawnRetries = 3;

    UPROPERTY(EditDefaultsOnly, Category = "Game|Wave Settings", meta = (ClampMin = "0.1"))
    float WaveSpawnRetryDelay = 1.0f;

    // Win/Lose UI
    UPROPERTY(EditDefaultsOnly, Category = "Game|UI")
    TSubclassOf<UUserWidget> GameOverWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category = "Game|UI")
    TSubclassOf<UUserWidget> GameWinWidgetClass;

private:
    // Wave System State
    int32 CurrentWave = 0;
    int32 RemainingZombiesInWave = 0;
    int32 CurrentWaveSpawnRetries = 0;
    bool bIsWaveActive = false;

    FTimerHandle WaveSpawnRetryTimerHandle;

    // Wave System Functions
    void StartNewWave();
    void TrySpawnCurrentWave();
    int32 CalculateZombiesForWave(int32 WaveNumber) const;

    // References
    UPROPERTY()
    ASpawnManager* SpawnManager = nullptr;
};



