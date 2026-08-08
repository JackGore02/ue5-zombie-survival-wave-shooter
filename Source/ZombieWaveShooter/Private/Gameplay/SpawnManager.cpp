// Fill out your copyright notice in the Description page of Project Settings.


#include "Gameplay/SpawnManager.h"
#include "NavigationSystem.h"
#include "Algo/RandomShuffle.h"
#include "Engine/TargetPoint.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
ASpawnManager::ASpawnManager()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

}

// Called when the game starts or when spawned
void ASpawnManager::BeginPlay()
{
	Super::BeginPlay();

	// Spawn pickups at game start
	SpawnPickups();

}

TArray<AActor*> ASpawnManager::FindSpawnPoints() const
{
    TArray<AActor*> AllTargetPoints;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATargetPoint::StaticClass(), AllTargetPoints);

    TArray<AActor*> SpawnPoints;
    for (AActor* TargetPoint : AllTargetPoints)
    {
        if (IsValid(TargetPoint) && TargetPoint->ActorHasTag(PickupSpawnPointTag))
        {
            SpawnPoints.Add(TargetPoint);
        }
    }

    // Preserve existing maps that predate the tag, while making the ambiguity visible.
    if (SpawnPoints.Num() == 0 && AllTargetPoints.Num() > 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("No TargetPoints are tagged '%s'. Falling back to all TargetPoints for pickup spawning."),
            *PickupSpawnPointTag.ToString());
        SpawnPoints = MoveTemp(AllTargetPoints);
    }

    return SpawnPoints;

}

void ASpawnManager::SpawnPickups()
{
	TArray<AActor*> SpawnPoints = FindSpawnPoints();
	if (SpawnPoints.Num() == 0) return;

	// Randomly distribute spawn points
	Algo::RandomShuffle(SpawnPoints);

	// Spawn up to MaxPickupsToSpawn or available spawn points, whichever is smaller
	int32 SpawnCount = FMath::Min(MaxPickupsToSpawn, SpawnPoints.Num());

	for (int32 i = 0; i < SpawnCount; i++)
	{
		if (SpawnPoints[i])
		{
			SpawnPickupAtLocation(SpawnPoints[i]);
		}
	}
}

void ASpawnManager::SpawnPickupAtLocation(AActor* SpawnPoint)
{
	if (!SpawnPoint) return;

	TSubclassOf<AActor> SelectedPickup = GetRandomPickupType();
	if (!SelectedPickup) return;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;

	GetWorld()->SpawnActor<AActor>(SelectedPickup,SpawnPoint->GetActorLocation(),FRotator::ZeroRotator,SpawnParams);
}

TSubclassOf<AActor> ASpawnManager::GetRandomPickupType() const
{
	if (PickupTypes.Num() == 0) return nullptr;

	// Calculate total weight for probability distribution
	float TotalWeight = 0.0f;
	for (const FPickupType& PickupType : PickupTypes)
	{
		TotalWeight += PickupType.SpawnRate;
	}
	if (TotalWeight <= 0.0f) return nullptr;

	// Select pickup based on weighted probability
	float RandomValue = FMath::FRandRange(0.0f, TotalWeight);
	float CumulativeWeight = 0.0f;

	for (const FPickupType& PickupType : PickupTypes)
	{
		CumulativeWeight += PickupType.SpawnRate;
		if (RandomValue <= CumulativeWeight)
		{
			return PickupType.PickupClasses;
		}
	}

	return nullptr;
}

TSubclassOf<AZombieBase> ASpawnManager::GetRandomZombieType() const
{
	if (ZombieTypes.Num() == 0) return nullptr;

	float TotalWeight = 0.0f;
	for (const FZombieType& ZombieType : ZombieTypes)
	{
		TotalWeight += ZombieType.SpawnRate;
	}
	if (TotalWeight <= 0.0f) return nullptr;

	float RandomValue = FMath::FRandRange(0.0f, TotalWeight);
	float CumulativeWeight = 0.0f;

	for (const FZombieType& ZombieType : ZombieTypes)
	{
		CumulativeWeight += ZombieType.SpawnRate;
		if (RandomValue <= CumulativeWeight)
		{
			return ZombieType.ZombieClass;
		}
	}

	return nullptr;
}

FVector ASpawnManager::GetRandomNavMeshLocation() const
{
	if (UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		FVector Origin = GetActorLocation();
		float Radius = 5000.0f;

		for (int32 Attempts = 0; Attempts < 10; Attempts++) // Try multiple times to find a valid location
		{
			FNavLocation RandomLocation;
			bool bFound = NavSystem->GetRandomReachablePointInRadius(Origin,Radius,RandomLocation,nullptr,nullptr);

			if (bFound)
			{
				// Check if this is a valid spawn location
				FVector ValidatedLocation;
				if (ValidateSpawnLocation(RandomLocation.Location, ValidatedLocation))
				{
					return ValidatedLocation;
				}
			}
		}
	}

	return FVector::ZeroVector;
}

bool ASpawnManager::ValidateSpawnLocation(const FVector& ProposedLocation, FVector& ValidatedLocation) const
{
	UWorld* World = GetWorld();
	if (!World) return false;

	// High trace for exterior spawn and low trace for interior spawns
	const float HighTraceHeight = 1000.0f;  
	const float LowTraceHeight = 200.0f;  

	// Randomly decide which trace to try first
	float FirstTrace = FMath::RandBool() ? HighTraceHeight : LowTraceHeight;
	float SecondTrace = (FirstTrace == HighTraceHeight) ? LowTraceHeight : HighTraceHeight;

	// Try both heights with random order
	for (float TraceHeight : {FirstTrace, SecondTrace})
	{
		FVector TraceStart = ProposedLocation + FVector(0, 0, TraceHeight);
		FVector TraceEnd = ProposedLocation - FVector(0, 0, TraceHeight);

		FCollisionQueryParams QueryParams;
		QueryParams.bTraceComplex = true;
		QueryParams.AddIgnoredActor(this);

		FHitResult HitResult;
		bool bHit = World->LineTraceSingleByChannel(HitResult,TraceStart,TraceEnd,ECC_Visibility,QueryParams);

		if (bHit)
		{
			// Get the ground/floor location
			FVector GroundLocation = HitResult.ImpactPoint + FVector(0, 0, 100);

			// Check for clearance 
			FCollisionShape CapsuleShape = FCollisionShape::MakeCapsule(40.0f, 90.0f);

			bool bHasOverlap = World->OverlapAnyTestByChannel(GroundLocation,FQuat::Identity,ECC_Pawn,CapsuleShape,QueryParams);

			if (!bHasOverlap)
			{
				// Validate against NavMesh
				if (UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
				{
					FNavLocation ProjectedLocation;
					if (NavSystem->ProjectPointToNavigation(GroundLocation, ProjectedLocation, INVALID_NAVEXTENT))
					{
						ValidatedLocation = GroundLocation;
						return true;
					}
				}
			}
		}
	}

	return false;
}

int32 ASpawnManager::SpawnWaveZombies(int32 NumZombies)
{
	int32 SuccessfullySpawnedZombies = 0;

	// Spawn zombies at random nav mesh locations
	for (int32 i = 0; i < NumZombies; i++)
	{
		FVector SpawnLocation = GetRandomNavMeshLocation();
		if (!SpawnLocation.IsZero() && SpawnZombieAtLocation(SpawnLocation))
		{
			SuccessfullySpawnedZombies++;
		}
	}

	return SuccessfullySpawnedZombies;
}

bool ASpawnManager::SpawnZombieAtLocation(const FVector& SpawnLocation)
{
	TSubclassOf<AZombieBase> SelectedZombie = GetRandomZombieType();
	if (!SelectedZombie) return false;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	// Spawn the zombie slightly above ground
	FVector FinalSpawnLocation = SpawnLocation + FVector(0, 0, 2);

	if (AZombieBase* SpawnedZombie = GetWorld()->SpawnActor<AZombieBase>(SelectedZombie, FinalSpawnLocation, FRotator::ZeroRotator, SpawnParams))
	{
		// Ensure the AI controller is created
		if (!SpawnedZombie->GetController())
		{
			SpawnedZombie->SpawnDefaultController();
		}

		// Add a small delay to ensure AI is fully initialized before starting patrol
		FTimerHandle InitTimer;
		TWeakObjectPtr<AZombieBase> WeakZombie = SpawnedZombie;
		GetWorld()->GetTimerManager().SetTimer(InitTimer, [WeakZombie]()
		{
				if (WeakZombie.IsValid())
				{
					WeakZombie->StartPatrolling();
				}
			}, 0.1f, false);

		return true;
	}

	return false;
}
