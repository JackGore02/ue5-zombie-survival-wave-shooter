// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "Gameplay/WeaponBase.h"
#include "Interfaces/DamageableInterface.h"
#include "ZombieWaveShooterCharacter.generated.h"

UCLASS(config=Game)
class AZombieWaveShooterCharacter : public ACharacter, public IDamageableInterface
{
	GENERATED_BODY()

public:
	AZombieWaveShooterCharacter();

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Getters
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	UFUNCTION(BlueprintCallable, Category = "Character|Stats")
	float GetHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintCallable, Category = "Character|Stats")
	float GetStamina() const { return CurrentStamina; }

	UFUNCTION(BlueprintCallable, Category = "Character|Stats")
	float GetStaminaRegenRate() const { return StaminaRegenRate; }

	UFUNCTION(BlueprintCallable, Category = "Character|Weapon")
	AWeaponBase* GetEquippedWeapon() const { return EquippedWeapon; }

	USkeletalMeshComponent* GetWeaponMesh() const { return WeaponMesh; }

	// Setters
	UFUNCTION(BlueprintCallable, Category = "Character|Stats")
	void SetStaminaRegenRate(float NewStaminaRegenRate);

	UFUNCTION(BlueprintCallable, Category = "Character|Stats")
	void SetHealth(float NewHealth);

	// Called when game is won
	void StopAllActions();

	// Engine Overrides
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

protected:
	// To add mapping context
	virtual void BeginPlay() override;

	// APawn interface
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// Interface Implementations
	virtual float TakeDamage(float DamageAmount) override;
	virtual void OnDeath() override;

	// State Flags
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Character|UI")
	bool bMenuOpen = false;

private:
	// Components
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	class USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	class UCameraComponent* FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character|Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* WeaponMesh;

	// Input Actions
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputMappingContext* DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* SprintActionKeyboard;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* SprintActionController;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* CrouchAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* FireAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* ReloadAction;

	// Health System
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Stats", meta = (AllowPrivateAccess = true, ClampMin = "0.0", ClampMax = "100.0"))
	float CurrentHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Stats", meta = (AllowPrivateAccess = true, ClampMin = "0.0", ClampMax = "100.0"))
	float MaxHealth = 100.0f;

	// Stamina System
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Stats", meta = (AllowPrivateAccess = true, ClampMin = "0.0", ClampMax = "100.0"))
	float CurrentStamina = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Stats", meta = (AllowPrivateAccess = true, ClampMin = "0.0", ClampMax = "100.0"))
	float MaxStamina = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Stats", meta = (AllowPrivateAccess = true, ClampMin = "0.0"))
	float StaminaConsumptionRate = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Stats", meta = (AllowPrivateAccess = true, ClampMin = "0.0"))
	float StaminaRegenRate = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Stats", meta = (AllowPrivateAccess = true, ClampMin = "0.0"))
	float StaminaCostPerJump = 20.0f;

	// Weapon System
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Weapon", meta = (AllowPrivateAccess = true))
	TSubclassOf<AWeaponBase> WeaponClass;

	UPROPERTY()
	AWeaponBase* EquippedWeapon = nullptr;

	// Sound Effects
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Audio", meta = (AllowPrivateAccess = true))
	USoundBase* DamageSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Audio", meta = (AllowPrivateAccess = true))
	USoundBase* DeathSound = nullptr;

	// State flags
	bool bIsSprinting = false;
	bool bCanJump = true;
	bool bIsDead = false;

	// Input Handling
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartSprint();
	void StopSprint();
	void ToggleSprint();
	void ToggleCrouch();
	virtual void Jump() override;
	virtual void StopJumping() override;

	// Combat Functions
	void StartFiringWeapon();
	void StopFiringWeapon();
	void ReloadWeapon();

	// Helper Functions
	void RegenerateStamina(float DeltaTime);
	void HandleMovementStamina(float DeltaTime);
};

