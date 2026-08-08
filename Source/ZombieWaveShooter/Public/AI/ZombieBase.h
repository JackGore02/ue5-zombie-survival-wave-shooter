// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Navigation/PathFollowingComponent.h"
#include "Components/SphereComponent.h"
#include "Perception/PawnSensingComponent.h"
#include "Interfaces/DamageableInterface.h"
#include "Interfaces/AttackerInterface.h"
#include "ZombieBase.generated.h"

UCLASS()
class ZOMBIEWAVESHOOTER_API AZombieBase : public ACharacter, public IDamageableInterface, public IAttackerInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AZombieBase();

    // Called every frame
    virtual void Tick(float DeltaTime) override;

    // Interface Implementations
    UFUNCTION(BlueprintCallable, Category = "Zombie|Combat")
    virtual void HandleAttackStart() override;

    UFUNCTION(BlueprintCallable, Category = "Zombie|Combat")
    virtual void HandleAttackEnd() override;

    // Called from SpawnManager to start patrol logic
    UFUNCTION()
    void StartPatrolling();

    // Engine Overrides
    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

protected:
    virtual void BeginPlay() override;

    // Interface Implementations
    virtual float TakeDamage(float DamageAmount) override;
    virtual void OnDeath() override;
    virtual void PerformAttack() override;

    // AI Component
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zombie|AI")
    class UPawnSensingComponent* PawnSensingComponent;

    // Sphere Component
    UPROPERTY(VisibleAnywhere, Category = "Zombie|AI")
    class USphereComponent* DetectionSphere;

    // AI Properties
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zombie|AI")
    APawn* PlayerPawn = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zombie|AI")
    bool bHasSeenPlayer = false;

    UPROPERTY(EditAnywhere, Category = "Zombie|Patrolling", meta = (ClampMin = "0.0"))
    float PatrolRadius = 1000.0f;

    // Combat Properties
    UPROPERTY(EditAnywhere, Category = "Zombie|Combat", meta = (ClampMin = "0.0"))
    float AttackRange = 100.0f;

    UPROPERTY(EditAnywhere, Category = "Zombie|Combat", meta = (ClampMin = "0.0"))
    float AttackDamage = 20.0f;

    UPROPERTY(EditAnywhere, Category = "Zombie|Combat", meta = (ClampMin = "0.0"))
    float AttackCooldown = 2.0f;

    UPROPERTY(EditAnywhere, Category = "Zombie|Combat", meta = (ClampMin = "0.0"))
    float StoppingDistance = 100.0f;

    UPROPERTY(EditAnywhere, Category = "Zombie|Combat", meta = (ClampMin = "0.0"))
    float RotationSpeed = 5.0f;

    UPROPERTY(EditAnywhere, Category = "Zombie|AI", meta = (ClampMin = "0.1"))
    float ChaseRetryDelay = 0.5f;

    UPROPERTY(EditAnywhere, Category = "Zombie|Combat")
    UAnimMontage* AttackMontage;

    UPROPERTY(EditAnywhere, Category = "Zombie|Combat")
    FName AttackTraceSocket = TEXT("RightHand");

    UPROPERTY(EditAnywhere, Category = "Zombie|Combat", meta = (ClampMin = "0.0"))
    float SphereTraceRadius = 50.0f;

    // Health System
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zombie|Combat", meta = (ClampMin = "0.0"))
    float Health = 100.0f;

    // Sound Effects
    UPROPERTY(VisibleAnywhere, Category = "Zombie|Audio")
    UAudioComponent* ZombieAudioComponent;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zombie|Audio")
    USoundBase* DetectionSound = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zombie|Audio")
    USoundBase* DeathSound = nullptr;

private:
    // State Flags
    bool bIsAttacking = false;
    bool bIsPatrolling = false;
    bool bIsChasing = false;
    bool bIsDead = false;
    bool bHasPlayedDetectionSound = false;
    float NextChaseRequestTime = 0.0f;

    // Timers
    FTimerHandle PatrolDelayTimerHandle;
    FTimerHandle AttackTimerHandle;
    FTimerHandle DestroyTimerHandle;

    // AI Functions
    UFUNCTION()
    void OnSeePawn(APawn* Pawn);

    UFUNCTION()
    void OnDetectionOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

    void MoveToPlayer();
    void Patrol();
    void OnPatrolPointReached(FAIRequestID RequestID, const FPathFollowingResult& Result);
    void ResetPatrolFlag();
    void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result);
    void HandlePlayerDeath();
    void ResetZombieState();
    void ResetAttackState();

    // Combat Functions
    void PerformAttackTrace();
    bool IsPlayerAlive() const;
    void DestroyZombie();

    // Helper Functions
    void UpdateRotationToPlayer(float DeltaTime);
};
