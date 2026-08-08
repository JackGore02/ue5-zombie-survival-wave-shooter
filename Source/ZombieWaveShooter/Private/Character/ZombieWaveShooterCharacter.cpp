// Copyright Epic Games, Inc. All Rights Reserved.

#include "Character/ZombieWaveShooterCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Core/ZombieWaveShooterGameMode.h"
#include "Kismet/GameplayStatics.h"

//////////////////////////////////////////////////////////////////////////
// AZombieWaveShooterCharacter

AZombieWaveShooterCharacter::AZombieWaveShooterCharacter()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true; // Character moves in the direction of input...	
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f); // ...at this rotation rate
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 700.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 400.f;
	GetCharacterMovement()->MaxWalkSpeedCrouched = 200.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f; // The camera follows at this distance behind the character	
	CameraBoom->bUsePawnControlRotation = true; // Rotate the arm based on the controller

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName); // Attach the camera to the end of the boom and let the boom adjust to match the controller orientation
	FollowCamera->bUsePawnControlRotation = false; // Camera does not rotate relative to arm

	// Create the Weapon Mesh Component and attach it to the character's hand
	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(GetMesh(), FName("hand_r")); 
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void AZombieWaveShooterCharacter::BeginPlay()
{
	// Call the base class  
	Super::BeginPlay();

	// Add Input Mapping Context
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

	// Spawn initial weapon class if set
	if (WeaponClass)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = this;
		SpawnParameters.Instigator = this;
		EquippedWeapon = GetWorld()->SpawnActor<AWeaponBase>(WeaponClass, GetActorTransform(), SpawnParameters);
	}
}

//////////////////////////////////////////////////////////////////////////
// Input

void AZombieWaveShooterCharacter::SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		//Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Triggered, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		//Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AZombieWaveShooterCharacter::Move);

		//Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AZombieWaveShooterCharacter::Look);

		//Sprinting (Keyboard)
		EnhancedInputComponent->BindAction(SprintActionKeyboard, ETriggerEvent::Started, this, &AZombieWaveShooterCharacter::StartSprint);
		EnhancedInputComponent->BindAction(SprintActionKeyboard, ETriggerEvent::Completed, this, &AZombieWaveShooterCharacter::StopSprint);

		// Sprinting (Controller)
		EnhancedInputComponent->BindAction(SprintActionController, ETriggerEvent::Triggered, this, &AZombieWaveShooterCharacter::ToggleSprint);

		//Crouching
		EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &AZombieWaveShooterCharacter::ToggleCrouch);

		//Firing
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &AZombieWaveShooterCharacter::StartFiringWeapon);
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed, this, &AZombieWaveShooterCharacter::StopFiringWeapon);

		//Reloading
		EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Triggered, this, &AZombieWaveShooterCharacter::ReloadWeapon);
	}
}

void AZombieWaveShooterCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();
		if (Controller != nullptr && !bMenuOpen)
		{
			// find out which way is forward
			const FRotator Rotation = Controller->GetControlRotation();
			const FRotator YawRotation(0, Rotation.Yaw, 0);

			// get forward vector
			const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

			// get right vector 
			const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

			// add movement 
			AddMovementInput(ForwardDirection, MovementVector.Y);
			AddMovementInput(RightDirection, MovementVector.X);
		}
}

void AZombieWaveShooterCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr && !bMenuOpen)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void AZombieWaveShooterCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	HandleMovementStamina(DeltaTime);
}

void AZombieWaveShooterCharacter::HandleMovementStamina(float DeltaTime)
{
	bool bIsMoving = GetVelocity().SizeSquared() > 0.0f;
	bool bIsGrounded = GetCharacterMovement()->IsMovingOnGround();

	// Handle stamina consumption during sprint
	if (bIsSprinting && bIsMoving)
	{
		if (CurrentStamina > 0.0f)
		{
			CurrentStamina = FMath::Clamp(CurrentStamina - StaminaConsumptionRate * DeltaTime, 0.0f, MaxStamina);
		}

		if (CurrentStamina <= 0.0f)
		{
			StopSprint();
		}
	}

	// Regenerate stamina when not sprinting or jumping
	if (bIsGrounded && (!bIsSprinting || !bIsMoving) && CurrentStamina < MaxStamina)
	{
		RegenerateStamina(DeltaTime);
	}
}


void AZombieWaveShooterCharacter::StartSprint()
{
	if (CurrentStamina <= 0.0f || bMenuOpen) return;

	if (CurrentStamina > 0.0f && !bMenuOpen)
	{
		bIsSprinting = true;
		GetCharacterMovement()->MaxWalkSpeed = 600.0f;
	}
}

void AZombieWaveShooterCharacter::StopSprint()
{
	bIsSprinting = false;
	GetCharacterMovement()->MaxWalkSpeed = 400.0f;
}

void AZombieWaveShooterCharacter::ToggleSprint()
{
	if (CurrentStamina <= 0.0f || bMenuOpen) return;

	if (CurrentStamina > 0.0f && !bMenuOpen)
	{
		bIsSprinting = !bIsSprinting;

		if (bIsSprinting)
		{
			GetCharacterMovement()->MaxWalkSpeed = 600.0f;
		}
		else
		{
			GetCharacterMovement()->MaxWalkSpeed = 400.0f;
		}
	}
}

void AZombieWaveShooterCharacter::ToggleCrouch()
{
	if (bMenuOpen) return;

	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void AZombieWaveShooterCharacter::Jump()
{
	if (!GetCharacterMovement()->IsMovingOnGround() || CurrentStamina < StaminaCostPerJump || bMenuOpen) return;

	CurrentStamina = FMath::Clamp(CurrentStamina - StaminaCostPerJump, 0.0f, MaxStamina);
	Super::Jump();
	bCanJump = false;
}

void AZombieWaveShooterCharacter::StopJumping()
{
	Super::StopJumping();

	if (GetCharacterMovement()->IsMovingOnGround())
	{
		bCanJump = true;
	}
}

void AZombieWaveShooterCharacter::RegenerateStamina(float DeltaTime)
{
	CurrentStamina = FMath::Clamp(CurrentStamina + (StaminaRegenRate * DeltaTime), 0.0f, MaxStamina);
}

void AZombieWaveShooterCharacter::SetStaminaRegenRate(float NewStaminaRegenRate)
{
	StaminaRegenRate = NewStaminaRegenRate;
}

void AZombieWaveShooterCharacter::SetHealth(float NewHealth)
{
	CurrentHealth = FMath::Clamp(NewHealth, 0.0f, MaxHealth);
}

float AZombieWaveShooterCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	return TakeDamage(ActualDamage);
}

float AZombieWaveShooterCharacter::TakeDamage(float DamageAmount)
{
	if (bIsDead) return 0.0f;

	CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0.0f, MaxHealth);

	// Only play damage sound if its not a fatal hit
	if (CurrentHealth > 0 && DamageSound)
	{
		UGameplayStatics::PlaySoundAtLocation(GetWorld(), DamageSound, GetActorLocation());
	}

	// Check for death
	if (CurrentHealth <= 0.0f)
	{
		OnDeath();
	}

	return DamageAmount;
}

void AZombieWaveShooterCharacter::OnDeath()
{
	if (bIsDead) return;
	bIsDead = true;

	// Play death sound
	if (DeathSound)
	{
		UGameplayStatics::PlaySoundAtLocation(GetWorld(), DeathSound, GetActorLocation());
	}

	// Disable player input
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		DisableInput(PlayerController);
	}

	// Stop any current actions
	StopFiringWeapon();
	StopSprint();

	// Disable collision and movement
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECR_Ignore);
	GetCharacterMovement()->DisableMovement();

	// Attach camera boom to the mesh before enabling ragdoll
	if (CameraBoom)
	{
		CameraBoom->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepWorldTransform);
		CameraBoom->bDoCollisionTest = false; // Prevent camera from clipping
	}

	// Setup ragdoll physics
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));

	// Detach weapon from hand
	if (WeaponMesh)
	{
		WeaponMesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		WeaponMesh->SetSimulatePhysics(true);
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	}

	// Notify gamemode
	if (AGameModeBase* GameMode = GetWorld()->GetAuthGameMode())
	{
		if (AZombieWaveShooterGameMode* MyGameMode = Cast<AZombieWaveShooterGameMode>(GameMode))
		{
			MyGameMode->HandleGameOver();
		}
	}
}

void AZombieWaveShooterCharacter::StartFiringWeapon()
{
	if (!EquippedWeapon || bMenuOpen) return;

	EquippedWeapon->StartFiring();
}

void AZombieWaveShooterCharacter::StopFiringWeapon()
{
	if (!EquippedWeapon) return;

	EquippedWeapon->StopFiring();
}

void AZombieWaveShooterCharacter::ReloadWeapon()
{
	if (!EquippedWeapon || bMenuOpen) return;

	EquippedWeapon->Reload();
}

void AZombieWaveShooterCharacter::StopAllActions()
{
	StopFiringWeapon();
	if (EquippedWeapon)
	{
		EquippedWeapon->DisableWeapon();
	}
	StopSprint();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
}
