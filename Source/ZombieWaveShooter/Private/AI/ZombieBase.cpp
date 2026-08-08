#include "AI/ZombieBase.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationSystem.h"
#include "Character/ZombieWaveShooterCharacter.h"
#include "Core/ZombieWaveShooterGameMode.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
AZombieBase::AZombieBase()
{
    PrimaryActorTick.bCanEverTick = true;

    // AI component setup
    AIControllerClass = AAIController::StaticClass();
    PawnSensingComponent = CreateDefaultSubobject<UPawnSensingComponent>(TEXT("PawnSensingComponent"));
    PawnSensingComponent->SetPeripheralVisionAngle(90.0f);
    PawnSensingComponent->HearingThreshold = 600.0f;

    // Collision setup
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECR_Block);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

    // Zombies should not block one another or intercept another zombie's melee trace.
    GetMesh()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

    // Movement setup
    GetCharacterMovement()->MaxWalkSpeed = 100.0f;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 480.0f, 0.0f);
    bUseControllerRotationYaw = false;

    // Audio Component Setup
    ZombieAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("ZombieAudioComponent"));
    ZombieAudioComponent->bAutoActivate = false;
    ZombieAudioComponent->SetupAttachment(RootComponent);

    // Create and setup detection sphere
    DetectionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("DetectionSphere"));
    DetectionSphere->SetupAttachment(RootComponent);
    DetectionSphere->SetSphereRadius(1000.0f); 
    DetectionSphere->SetCollisionProfileName(TEXT("Trigger"));
    DetectionSphere->SetGenerateOverlapEvents(true);
}

void AZombieBase::BeginPlay()
{
    Super::BeginPlay();

    // Bind player detection event
    if (PawnSensingComponent)
    {
        PawnSensingComponent->OnSeePawn.AddDynamic(this, &AZombieBase::OnSeePawn);
    }

    // Bind overlap event
    DetectionSphere->OnComponentBeginOverlap.AddDynamic(this, &AZombieBase::OnDetectionOverlap);
}

void AZombieBase::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (bIsDead) return;

    // Update behaviour when player is detected
    if (bHasSeenPlayer && PlayerPawn)
    {
        if (!IsPlayerAlive())
        {
            HandlePlayerDeath();
            return;
        }

        if (bIsAttacking)
        {
            UpdateRotationToPlayer(DeltaTime);
            return;
        }

        const float DistanceToPlayer = FVector::Dist2D(GetActorLocation(), PlayerPawn->GetActorLocation());
        if (DistanceToPlayer <= AttackRange + SphereTraceRadius)
        {
            PerformAttack();
        }
        else
        {
            MoveToPlayer();
        }
    }
}

void AZombieBase::UpdateRotationToPlayer(float DeltaTime)
{
    // Smooth rotation towards player's position
    FVector Direction = PlayerPawn->GetActorLocation() - GetActorLocation();
    Direction.Z = 0.0f;
    FRotator DesiredRotation = Direction.Rotation();
    FRotator NewRotation = FMath::RInterpTo(GetActorRotation(), DesiredRotation, DeltaTime, RotationSpeed);
    SetActorRotation(NewRotation);
}

void AZombieBase::OnSeePawn(APawn* Pawn)
{
    // Make sure detected pawn is the player character
    if (Pawn && Pawn->IsA(AZombieWaveShooterCharacter::StaticClass()))
    {
        bHasSeenPlayer = true;
        PlayerPawn = Pawn;
        bIsPatrolling = false;
    }
}

void AZombieBase::OnDetectionOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    if (!bHasSeenPlayer && !PlayerPawn)
    {
        if (AZombieWaveShooterCharacter* Player = Cast<AZombieWaveShooterCharacter>(OtherActor))
        {
            bHasSeenPlayer = true;
            PlayerPawn = Player;
            bIsPatrolling = false;
        }
    }
}

void AZombieBase::MoveToPlayer()
{
    // Play detection sound once when first detecting player
    if (!bHasPlayedDetectionSound && DetectionSound && ZombieAudioComponent)
    {
        ZombieAudioComponent->SetSound(DetectionSound);
        ZombieAudioComponent->Play();
        bHasPlayedDetectionSound = true;
    }

    if (bIsChasing || !GetWorld() || GetWorld()->GetTimeSeconds() < NextChaseRequestTime) return;
    NextChaseRequestTime = GetWorld()->GetTimeSeconds() + ChaseRetryDelay;

    if (AAIController* AIController = Cast<AAIController>(GetController()))
    {
        // Move to player's location with a defined stopping distance
        EPathFollowingRequestResult::Type MoveResult = AIController->MoveToActor(PlayerPawn, StoppingDistance);

        if (MoveResult == EPathFollowingRequestResult::RequestSuccessful)
        {
            bIsChasing = true;
            // Clear previous bindings and bind new move completion event
            AIController->GetPathFollowingComponent()->OnRequestFinished.RemoveAll(this);
            AIController->GetPathFollowingComponent()->OnRequestFinished.AddUObject(this, &AZombieBase::OnMoveCompleted);
        }
        else if (MoveResult == EPathFollowingRequestResult::AlreadyAtGoal)
        {
            PerformAttack();
        }
    }
}

void AZombieBase::StartPatrolling()
{
    bIsPatrolling = false;
    bHasSeenPlayer = false;

    // Start the patrol behavior
    Patrol();
}

void AZombieBase::Patrol()
{
    if (bHasSeenPlayer || bIsPatrolling) return;

    bIsPatrolling = true;

    if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
    {
        // Find random reachable point within patrol radius
        FVector RandomLocation;
        if (NavSys->K2_GetRandomReachablePointInRadius(GetWorld(), GetActorLocation(), RandomLocation, PatrolRadius))
        {
            if (AAIController* AIController = Cast<AAIController>(GetController()))
            {
                const EPathFollowingRequestResult::Type MoveResult =
                    AIController->MoveToLocation(RandomLocation, -1.0f, true, true, true, false, 0, true);

                if (MoveResult == EPathFollowingRequestResult::RequestSuccessful)
                {
                    AIController->GetPathFollowingComponent()->OnRequestFinished.RemoveAll(this);
                    AIController->GetPathFollowingComponent()->OnRequestFinished.AddUObject(this, &AZombieBase::OnPatrolPointReached);
                    return;
                }
            }
        }
    }

    // A temporary navigation failure should not leave this zombie permanently idle.
    GetWorldTimerManager().SetTimer(PatrolDelayTimerHandle, this, &AZombieBase::ResetPatrolFlag, 1.0f, false);
}

void AZombieBase::OnPatrolPointReached(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
    if (AAIController* AIController = Cast<AAIController>(GetController()))
    {
        AIController->GetPathFollowingComponent()->OnRequestFinished.RemoveAll(this);
    }

    // Set timer for next patrol point when current point is reached
    if (Result.Code == EPathFollowingResult::Success)
    {
        GetWorldTimerManager().SetTimer(PatrolDelayTimerHandle, this, &AZombieBase::ResetPatrolFlag, 2.0f, false);
    }
}

void AZombieBase::ResetPatrolFlag()
{
    bIsPatrolling = false;
    Patrol();
}

void AZombieBase::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
    bIsChasing = false;
    if (AAIController* AIController = Cast<AAIController>(GetController()))
    {
        AIController->GetPathFollowingComponent()->OnRequestFinished.RemoveAll(this);
    }

    // Initiate attack when movement to player is complete
    if (Result.Code == EPathFollowingResult::Success)
    {
        PerformAttack();
    }
}

void AZombieBase::HandlePlayerDeath()
{
    ResetZombieState();
}

void AZombieBase::ResetZombieState()
{
    // Reset all relevant flags
    bHasSeenPlayer = false;
    bIsAttacking = false;
    bIsPatrolling = false;
    bIsChasing = false;
    PlayerPawn = nullptr;

    // Stop any current movement
    if (AAIController* AIController = Cast<AAIController>(GetController()))
    {
        AIController->StopMovement();
        AIController->GetPathFollowingComponent()->OnRequestFinished.RemoveAll(this);
    }

    // Reset movement settings
    GetCharacterMovement()->bOrientRotationToMovement = true;

    // Start patrolling again
    Patrol();
}

void AZombieBase::PerformAttack()
{
    if (bIsDead || !IsPlayerAlive() || bIsAttacking || !PlayerPawn) return;

    const float DistanceToPlayer = FVector::Dist2D(GetActorLocation(), PlayerPawn->GetActorLocation());
    if (DistanceToPlayer > AttackRange + SphereTraceRadius) return;

    bIsAttacking = true;
    bIsChasing = false;
    GetCharacterMovement()->bOrientRotationToMovement = false;

    if (AAIController* AIController = Cast<AAIController>(GetController()))
    {
        AIController->StopMovement();
        AIController->GetPathFollowingComponent()->OnRequestFinished.RemoveAll(this);
    }

    // Play attack animation montage
    if (AttackMontage)
    {
        const float MontageDuration = PlayAnimMontage(AttackMontage);
        if (MontageDuration > 0.0f)
        {
            // Animation notifies normally drive the attack. This timer prevents a bad montage
            // from leaving the zombie permanently stuck in its attacking state.
            GetWorldTimerManager().SetTimer(
                AttackTimerHandle,
                this,
                &AZombieBase::ResetAttackState,
                MontageDuration + AttackCooldown,
                false);
        }
        else
        {
            PerformAttackTrace();
            HandleAttackEnd();
        }
    }
    else
    {
        // Remain functional even if a concrete zombie Blueprint has no montage assigned.
        PerformAttackTrace();
        HandleAttackEnd();
    }
}

void AZombieBase::HandleAttackStart()
{
    PerformAttackTrace();
}

void AZombieBase::HandleAttackEnd()
{
    if (bIsDead) return;

    GetCharacterMovement()->bOrientRotationToMovement = true;

    // Set cooldown timer before next attack
    GetWorldTimerManager().SetTimer(AttackTimerHandle, this, &AZombieBase::ResetAttackState, AttackCooldown, false);
}

void AZombieBase::ResetAttackState()
{
    bIsAttacking = false;
    if (!bIsDead)
    {
        GetCharacterMovement()->bOrientRotationToMovement = true;
    }
}

void AZombieBase::PerformAttackTrace()
{
    if (!IsPlayerAlive() || !PlayerPawn) return;

    // Setup trace points for attack hit detection
    FVector TraceStart = GetMesh()->GetSocketLocation(AttackTraceSocket);
    FVector TraceEnd = TraceStart + GetActorForwardVector() * AttackRange;
    TraceEnd.Z += 50.0f; // Slight upward adjustment for better hit detection

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(this);

    QueryParams.bTraceComplex = true;

    // Perform sphere trace for hit detection
    FHitResult HitResult;
    bool bHit = GetWorld()->SweepSingleByChannel(HitResult, TraceStart, TraceEnd,FQuat::Identity,ECC_Pawn, FCollisionShape::MakeSphere(SphereTraceRadius), QueryParams);

    // Apply damage if player is hit
    if (bHit)
    {
        if (AZombieWaveShooterCharacter* Player = Cast<AZombieWaveShooterCharacter>(HitResult.GetActor()))
        {
            UGameplayStatics::ApplyDamage(Player, AttackDamage, GetController(), this, UDamageType::StaticClass());
        }
    }
}

float AZombieBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
    float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
    return TakeDamage(ActualDamage);
}

float AZombieBase::TakeDamage(float DamageAmount)
{
    if (bIsDead) return 0.0f;

    Health -= DamageAmount;
    if (Health <= 0)
    {
        OnDeath();
    }
    return DamageAmount;
}

void AZombieBase::OnDeath()
{
    if (bIsDead) return;
    bIsDead = true;
    bIsAttacking = false;
    bIsChasing = false;
    GetWorldTimerManager().ClearAllTimersForObject(this);

    // Stop any ongoing sounds
    if (ZombieAudioComponent)
    {
        ZombieAudioComponent->Stop();
    }

    // Play death sound
    if (DeathSound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), DeathSound, GetActorLocation());
    }

    // Disable AI and movement
    if (AAIController* AIController = Cast<AAIController>(GetController()))
    {
        AIController->StopMovement();
    }

    // Disable collision and movement
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECR_Ignore);
    GetCharacterMovement()->DisableMovement();

    // Setup ragdoll physics
    DetachFromControllerPendingDestroy();
    GetMesh()->SetSimulatePhysics(true);
    GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));

    // Notify GameMode 
    if (AGameModeBase* GameMode = GetWorld()->GetAuthGameMode())
    {
        if (AZombieWaveShooterGameMode* MyGameMode = Cast<AZombieWaveShooterGameMode>(GameMode))
        {
            MyGameMode->NotifyZombieKilled();
        }
    }

    // Set timer to destroy actor
    GetWorldTimerManager().SetTimer(DestroyTimerHandle, this, &AZombieBase::DestroyZombie, 10.0f, false);
}

bool AZombieBase::IsPlayerAlive() const
{
    if (PlayerPawn)
    {
        if (AZombieWaveShooterCharacter* Player = Cast<AZombieWaveShooterCharacter>(PlayerPawn))
        {
            return Player->GetHealth() > 0.0f;
        }
    }
    return false;
}

void AZombieBase::DestroyZombie()
{
    Destroy();
}
