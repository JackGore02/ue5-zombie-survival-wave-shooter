// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/AudioComponent.h"
#include "WeaponBase.generated.h"

class USceneComponent;

UCLASS()
class ZOMBIEWAVESHOOTER_API AWeaponBase : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AWeaponBase();

	// Weapon Actions
	void StartFiring();
	void StopFiring();
	void Reload();
	void StopAllWeaponSounds();
	void DisableWeapon();

	// Getters
	UFUNCTION(BlueprintCallable, Category = "Weapon|Ammo")
	int32 GetCurrentAmmo() const { return CurrentAmmo; }

	UFUNCTION(BlueprintCallable, Category = "Weapon|Ammo")
	int32 GetReserveAmmo() const { return ReserveAmmo; }

	// Setters
	UFUNCTION(BlueprintCallable, Category = "Weapon|Ammo")
	void SetReserveAmmo(int NewReserveAmmo);

	// State
	UPROPERTY(VisibleAnywhere, Category = "Weapon|State")
	bool bCanFire = true;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	// Weapon Stats
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Stats", meta = (ClampMin = "0.0"))
	float Damage = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Stats", meta = (ClampMin = "0.0"))
	float Range = 3000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Stats", meta = (ClampMin = "0.0"))
	float FireRate = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Ammo", meta = (ClampMin = "0.0"))
	int32 MagazineSize = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Ammo", meta = (ClampMin = "0.0"))
	int32 ReserveAmmo = 30;

	// Visual Effects
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Effects")
	UParticleSystem* MuzzleFlash = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Effects")
	UParticleSystem* DamageableImpactEffect = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Effects")
	UParticleSystem* NonDamageableImpactEffect = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Effects")
	FName MuzzleSocketName = TEXT("MuzzleFlash");

	// Sound Effects
	UPROPERTY(VisibleAnywhere, Category = "Weapon|Audio")
	UAudioComponent* WeaponAudioComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Audio")
	USoundBase* FiringSound = nullptr;

	UPROPERTY(EditAnywhere, Category = "Weapon|Audio")
	USoundBase* ReloadSound = nullptr;

private:
	UPROPERTY(VisibleAnywhere, Category = "Weapon|State")
	int32 CurrentAmmo;

	UPROPERTY(VisibleAnywhere, Category = "Weapon|State")
	bool bIsDisabled = false;

	UPROPERTY(VisibleAnywhere, Category = "Weapon|Components")
	USceneComponent* SceneRoot;

	// Combat Functions
	void Fire();
	void PerformLineTrace();

	// Timers
	FTimerHandle FireRateTimerHandle;

	// References
	UPROPERTY()
	APlayerController* PlayerController = nullptr;

	// Helper Functions
	void SpawnMuzzleFlash();
	void SpawnImpactEffect(const FHitResult& HitResult, bool bIsDamageable);
	void HandleWeaponHit(const FHitResult& HitResult);
	bool HasAmmo() const;
};
