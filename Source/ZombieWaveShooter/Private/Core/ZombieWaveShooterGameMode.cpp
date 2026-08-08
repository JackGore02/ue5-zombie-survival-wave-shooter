// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/ZombieWaveShooterGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Character/ZombieWaveShooterCharacter.h"
#include "Kismet/GameplayStatics.h"

AZombieWaveShooterGameMode::AZombieWaveShooterGameMode()
{
	// Using constructor helpers here caused Unreal Editor to consistently freeze and hang at 75% when building project so created
    // child blueprint class of this game mode and used that as the game mode override. Unsure why this occurs.
}

void AZombieWaveShooterGameMode::BeginPlay()
{
    Super::BeginPlay();

    // Find the SpawnManager in the level
    TArray<AActor*> FoundActors;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ASpawnManager::StaticClass(), FoundActors);
    if (FoundActors.Num() > 0)
    {
        SpawnManager = Cast<ASpawnManager>(FoundActors[0]);
    }

    // Start the wave system
    StartWaveSystem();
}

void AZombieWaveShooterGameMode::StartWaveSystem()
{
    CurrentWave = 0;
    bIsWaveActive = false;
    StartNewWave();
}

void AZombieWaveShooterGameMode::StartNewWave()
{
    if (CurrentWave >= MaxWaves)
    {
        HandleGameWin();
        return;
    }

    CurrentWave++;
    CurrentWaveSpawnRetries = 0;
    TrySpawnCurrentWave();
}

void AZombieWaveShooterGameMode::TrySpawnCurrentWave()
{
    const int32 ZombiesToSpawn = CalculateZombiesForWave(CurrentWave);
    RemainingZombiesInWave = 0;
    bIsWaveActive = false;

    // Reacquire the manager in case it was created after GameMode::BeginPlay.
    if (!IsValid(SpawnManager))
    {
        TArray<AActor*> FoundActors;
        UGameplayStatics::GetAllActorsOfClass(GetWorld(), ASpawnManager::StaticClass(), FoundActors);
        SpawnManager = FoundActors.Num() > 0 ? Cast<ASpawnManager>(FoundActors[0]) : nullptr;
    }

    if (SpawnManager)
    {
        const int32 SuccessfullySpawnedZombies = SpawnManager->SpawnWaveZombies(ZombiesToSpawn);
        RemainingZombiesInWave = SuccessfullySpawnedZombies;

        if (SuccessfullySpawnedZombies > 0)
        {
            bIsWaveActive = true;
            return;
        }
    }

    CurrentWaveSpawnRetries++;
    if (CurrentWaveSpawnRetries <= MaxWaveSpawnRetries)
    {
        UE_LOG(LogTemp, Warning, TEXT("Wave %d spawned no zombies. Retrying in %.1f seconds (%d/%d)."),
            CurrentWave, WaveSpawnRetryDelay, CurrentWaveSpawnRetries, MaxWaveSpawnRetries);
        GetWorldTimerManager().SetTimer(
            WaveSpawnRetryTimerHandle,
            this,
            &AZombieWaveShooterGameMode::TrySpawnCurrentWave,
            WaveSpawnRetryDelay,
            false);
        return;
    }

    UE_LOG(LogTemp, Error, TEXT("Wave %d could not spawn after %d retries. Ending the game to avoid a soft lock."),
        CurrentWave, MaxWaveSpawnRetries);
    HandleGameOver();
}

void AZombieWaveShooterGameMode::NotifyZombieKilled()
{
    if (!bIsWaveActive) return;

    RemainingZombiesInWave--;

    if (RemainingZombiesInWave <= 0)
    {
        bIsWaveActive = false;
        StartNewWave();
    }
}

int32 AZombieWaveShooterGameMode::CalculateZombiesForWave(int32 WaveNumber) const
{
    return BaseZombiesPerWave + ((WaveNumber - 1) * AdditionalZombiesPerWave);
}

void AZombieWaveShooterGameMode::HandleGameWin()
{
    bIsWaveActive = false;
    GetWorldTimerManager().ClearTimer(WaveSpawnRetryTimerHandle);

    // Stop all character actions and movement
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    if (PC)
    {
        AZombieWaveShooterCharacter* PlayerCharacter = Cast<AZombieWaveShooterCharacter>(PC->GetPawn());
        if (PlayerCharacter)
        {
            PlayerCharacter->StopAllActions();
        }

        // Disable input to prevent further actions
        PC->DisableInput(PC);
    }

    // Clear all widgets from the viewport
    UGameInstance* GameInstance = GetGameInstance();
    if (GameInstance)
    {
        UWorld* World = GetWorld();
        TArray<UUserWidget*> AllWidgets;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, AllWidgets, UUserWidget::StaticClass(), false);
        for (UUserWidget* Widget : AllWidgets)
        {
            if (Widget)
            {
                Widget->RemoveFromParent();
            }
        }
    }

    // Add the Game Win Widget to the viewport
    if (GameWinWidgetClass)
    {
        UUserWidget* GameWinWidget = CreateWidget(GetWorld(), GameWinWidgetClass);
        if (GameWinWidget)
        {
            GameWinWidget->AddToViewport();
        }
    }

    if (PC)
    {
        PC->SetInputMode(FInputModeUIOnly());
        PC->bShowMouseCursor = true;
    }
}


void AZombieWaveShooterGameMode::HandleGameOver()
{
    bIsWaveActive = false;
    GetWorldTimerManager().ClearTimer(WaveSpawnRetryTimerHandle);

    // Clear all existing widgets from the viewport
    UGameInstance* GameInstance = GetGameInstance();
    if (GameInstance)
    {
        UWorld* World = GetWorld();
        TArray<UUserWidget*> AllWidgets;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, AllWidgets, UUserWidget::StaticClass(), false);

        for (UUserWidget* Widget : AllWidgets)
        {
            if (Widget)
            {
                Widget->RemoveFromParent();
            }
        }
    }

    if (GameOverWidgetClass)
    {
        UUserWidget* GameOverWidget = CreateWidget(GetWorld(), GameOverWidgetClass);
        if (GameOverWidget)
        {
            GameOverWidget->AddToViewport();
        }
    }

    // Set input mode to UI only
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
    {
        PC->SetInputMode(FInputModeUIOnly());
        PC->bShowMouseCursor = true;
    }
}
