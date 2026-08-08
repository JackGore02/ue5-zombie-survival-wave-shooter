// Fill out your copyright notice in the Description page of Project Settings.


#include "Gameplay/WeaponBase.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Character/ZombieWaveShooterCharacter.h"
#include "AI/ZombieBase.h"

// Sets default values
AWeaponBase::AWeaponBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

    CurrentAmmo = MagazineSize;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    // Create audio component
    WeaponAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("FiringAudioComponent"));
	WeaponAudioComponent->bAutoActivate = false;
    WeaponAudioComponent->bStopWhenOwnerDestroyed = true;  
    WeaponAudioComponent->SetupAttachment(RootComponent);
}

// Called when the game starts or when spawned
void AWeaponBase::BeginPlay()
{
	Super::BeginPlay();

	PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	
}

void AWeaponBase::StartFiring()
{
    if (bIsDisabled || !bCanFire) return;

    bCanFire = false;
    Fire();

    // Set timer for automatic fire
    GetWorld()->GetTimerManager().SetTimer(FireRateTimerHandle, this, &AWeaponBase::Fire, FireRate, true);
}

void AWeaponBase::StopFiring()
{
    GetWorld()->GetTimerManager().ClearTimer(FireRateTimerHandle);

    bCanFire = !bIsDisabled;

    // Stop firing sound
    if (WeaponAudioComponent)
    {
        WeaponAudioComponent->SetSound(nullptr); 
        WeaponAudioComponent->Stop();
    }
}

void AWeaponBase::Fire()
{
    if (!PlayerController || !HasAmmo()) return;

    PerformLineTrace();
    CurrentAmmo--;
    SpawnMuzzleFlash();

    // Play firing sound
    if (FiringSound && WeaponAudioComponent)
    {
        WeaponAudioComponent->SetSound(FiringSound);
        WeaponAudioComponent->Play();
    }

    // Stop automatic fire when magazine is empty
    if (CurrentAmmo <= 0)
    {
        StopFiring();
    }
}

void AWeaponBase::SpawnMuzzleFlash()
{
    if (!MuzzleFlash) return;

    if (AZombieWaveShooterCharacter* PlayerCharacter = Cast<AZombieWaveShooterCharacter>(PlayerController->GetPawn()))
    {
        UGameplayStatics::SpawnEmitterAttached(MuzzleFlash,PlayerCharacter->GetWeaponMesh(), MuzzleSocketName,FVector(0.0f),FRotator(0.0f),FVector(0.5f),EAttachLocation::SnapToTarget,true);
    }
}

void AWeaponBase::PerformLineTrace()
{
    // Get camera view point from trace start
    FVector CameraLocation;
    FRotator CameraRotation;
    PlayerController->GetPlayerViewPoint(CameraLocation, CameraRotation);

    FVector TraceStart = CameraLocation;
    FVector TraceEnd = TraceStart + (CameraRotation.Vector() * Range);

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(this);
    QueryParams.AddIgnoredActor(PlayerController->GetPawn());

    FHitResult HitResult;
    if (GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
    {
        HandleWeaponHit(HitResult);
    }
}

void AWeaponBase::HandleWeaponHit(const FHitResult& HitResult)
{
    if (!HitResult.GetActor()) return;

    // Apply damage is hit actor is a zombie
    bool bIsDamageable = false;
    if (AZombieBase* Zombie = Cast<AZombieBase>(HitResult.GetActor()))
    {
        UGameplayStatics::ApplyDamage(Zombie, Damage, PlayerController, this, UDamageType::StaticClass());
        bIsDamageable = true;
    }

    // Spawn appropriate impact effect
    SpawnImpactEffect(HitResult, bIsDamageable);
}

void AWeaponBase::SpawnImpactEffect(const FHitResult& HitResult, bool bIsDamageable)
{
    UParticleSystem* ImpactEffect = bIsDamageable ? DamageableImpactEffect : NonDamageableImpactEffect;
    if (!ImpactEffect) return;

    // Calculate impact effect rotation from surface normal
    FRotator ImpactRotation = (-HitResult.ImpactNormal).Rotation();
    UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ImpactEffect, HitResult.ImpactPoint, ImpactRotation,true);
}

void AWeaponBase::Reload()
{
    if (ReserveAmmo <= 0) return;

    int32 AmmoNeeded = MagazineSize - CurrentAmmo;
    if (AmmoNeeded <= 0) return;

    // Calculate and transfer ammo from reserve to magazine
    int32 AmmoToLoad = FMath::Min(AmmoNeeded, ReserveAmmo);
    CurrentAmmo += AmmoToLoad;
    ReserveAmmo -= AmmoToLoad;

    // Play reload sound
    if (ReloadSound && PlayerController)
    {
        if (AZombieWaveShooterCharacter* PlayerCharacter = Cast<AZombieWaveShooterCharacter>(PlayerController->GetPawn()))
        {
            UGameplayStatics::PlaySoundAtLocation(GetWorld(), ReloadSound, PlayerCharacter->GetActorLocation());
        }
    }
}

bool AWeaponBase::HasAmmo() const
{
    return CurrentAmmo > 0;
}

void AWeaponBase::SetReserveAmmo(int NewReserveAmmo)
{
    ReserveAmmo = FMath::Max(0, NewReserveAmmo);
}

void AWeaponBase::StopAllWeaponSounds()
{
    if (WeaponAudioComponent)
    {
        WeaponAudioComponent->Stop();
        WeaponAudioComponent->SetSound(nullptr);
    }
}

void AWeaponBase::DisableWeapon()
{
    bIsDisabled = true;

    // Clear all timers
    GetWorld()->GetTimerManager().ClearAllTimersForObject(this);
    StopAllWeaponSounds();
    bCanFire = false;
}
