#include "Character/InkPlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Camera/InkSoftLockComponent.h"
#include "Combat/InkCombatComponent.h"
#include "Combat/InkPostureComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/MeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"

AInkPlayerCharacter::AInkPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// Standard third-person action RPG movement orientation.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->bOrientRotationToMovement = true;
		MoveComp->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
		MoveComp->JumpZVelocity = 520.0f;
		MoveComp->AirControl = 0.35f;
		MoveComp->MaxWalkSpeed = 520.0f;
		MoveComp->MinAnalogWalkSpeed = 20.0f;
		MoveComp->BrakingDecelerationWalking = 2000.0f;
	}

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 340.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 35.0f, 55.0f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 10.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	WeaponMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMeshComponent"));
	WeaponMeshComponent->SetupAttachment(GetMesh());
	WeaponMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SecondaryWeaponMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SecondaryWeaponMeshComponent"));
	SecondaryWeaponMeshComponent->SetupAttachment(GetMesh());
	SecondaryWeaponMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	WeaponTrailNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("WeaponTrailNiagaraComponent"));
	WeaponTrailNiagaraComponent->SetupAttachment(WeaponMeshComponent);
	WeaponTrailNiagaraComponent->bAutoActivate = false;

	PostureComponent = CreateDefaultSubobject<UInkPostureComponent>(TEXT("PostureComponent"));
	CombatComponent = CreateDefaultSubobject<UInkCombatComponent>(TEXT("CombatComponent"));
	SoftLockComponent = CreateDefaultSubobject<UInkSoftLockComponent>(TEXT("SoftLockComponent"));
}

void AInkPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	CurrentGourdCharges = MaxGourdCharges;

	// Register Enhanced Input Mapping Context on the local player.
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}

	RefreshAttributes();

	if (EquippedWeapon)
	{
		EquipWeapon(EquippedWeapon);
	}
	if (EquippedMartialArt)
	{
		EquipMartialArt(EquippedMartialArt);
	}

	ApplyCharacterColors(PrimaryRobeColor, AccentColor);
}

void AInkPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		return;
	}

	if (IA_Move)
	{
		EnhancedInput->BindAction(IA_Move, ETriggerEvent::Triggered, this, &AInkPlayerCharacter::HandleMove);
	}
	if (IA_Look)
	{
		EnhancedInput->BindAction(IA_Look, ETriggerEvent::Triggered, this, &AInkPlayerCharacter::HandleLook);
	}
	if (IA_Jump)
	{
		EnhancedInput->BindAction(IA_Jump, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInput->BindAction(IA_Jump, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}
	if (IA_DodgeRoll)
	{
		EnhancedInput->BindAction(IA_DodgeRoll, ETriggerEvent::Started, this, &AInkPlayerCharacter::HandleDodgeRoll);
	}
	if (IA_LightOrHeavy)
	{
		EnhancedInput->BindAction(IA_LightOrHeavy, ETriggerEvent::Started, this, &AInkPlayerCharacter::HandleLightOrHeavyStarted);
		EnhancedInput->BindAction(IA_LightOrHeavy, ETriggerEvent::Triggered, this, &AInkPlayerCharacter::HandleLightOrHeavyTriggered);
		EnhancedInput->BindAction(IA_LightOrHeavy, ETriggerEvent::Ongoing, this, &AInkPlayerCharacter::HandleLightOrHeavyTriggered);
		EnhancedInput->BindAction(IA_LightOrHeavy, ETriggerEvent::Completed, this, &AInkPlayerCharacter::HandleLightOrHeavyCompleted);
		EnhancedInput->BindAction(IA_LightOrHeavy, ETriggerEvent::Canceled, this, &AInkPlayerCharacter::HandleLightOrHeavyCompleted);
	}
	if (IA_GuardDeflect)
	{
		EnhancedInput->BindAction(IA_GuardDeflect, ETriggerEvent::Started, this, &AInkPlayerCharacter::HandleGuardStarted);
		EnhancedInput->BindAction(IA_GuardDeflect, ETriggerEvent::Completed, this, &AInkPlayerCharacter::HandleGuardCompleted);
		EnhancedInput->BindAction(IA_GuardDeflect, ETriggerEvent::Canceled, this, &AInkPlayerCharacter::HandleGuardCompleted);
	}
	if (IA_Kick)
	{
		EnhancedInput->BindAction(IA_Kick, ETriggerEvent::Started, this, &AInkPlayerCharacter::HandleKick);
	}
	if (IA_SecretArt)
	{
		EnhancedInput->BindAction(IA_SecretArt, ETriggerEvent::Started, this, &AInkPlayerCharacter::HandleSecretArt);
	}
	if (IA_GourdHeal)
	{
		EnhancedInput->BindAction(IA_GourdHeal, ETriggerEvent::Started, this, &AInkPlayerCharacter::HandleGourdHeal);
	}
	if (IA_ToggleLockOn)
	{
		EnhancedInput->BindAction(IA_ToggleLockOn, ETriggerEvent::Started, this, &AInkPlayerCharacter::HandleToggleLockOn);
	}
}

void AInkPlayerCharacter::ApplyCharacterColors(FLinearColor InPrimaryRobeColor, FLinearColor InAccentColor)
{
	PrimaryRobeColor = InPrimaryRobeColor;
	AccentColor = InAccentColor;

	DynamicMaterialInstances.Reset();

	ApplyColorsToMeshComponent(GetMesh(), PrimaryRobeColor, AccentColor);
	ApplyColorsToMeshComponent(WeaponMeshComponent, PrimaryRobeColor, AccentColor);
	ApplyColorsToMeshComponent(SecondaryWeaponMeshComponent, PrimaryRobeColor, AccentColor);

	if (WeaponTrailNiagaraComponent)
	{
		WeaponTrailNiagaraComponent->SetVariableLinearColor(FName(TEXT("PrimaryColor")), PrimaryRobeColor);
		WeaponTrailNiagaraComponent->SetVariableLinearColor(FName(TEXT("AccentColor")), AccentColor);
	}
}

void AInkPlayerCharacter::EquipWeapon(UInkWeaponDataAsset* NewWeapon)
{
	EquippedWeapon = NewWeapon;

	if (CombatComponent)
	{
		CombatComponent->EquippedWeapon = NewWeapon;
	}

	if (WeaponMeshComponent)
	{
		if (NewWeapon && NewWeapon->WeaponMesh)
		{
			WeaponMeshComponent->SetStaticMesh(NewWeapon->WeaponMesh);
			WeaponMeshComponent->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, NewWeapon->PrimaryGripSocket);
			WeaponMeshComponent->SetVisibility(true);
		}
		else
		{
			WeaponMeshComponent->SetStaticMesh(nullptr);
			WeaponMeshComponent->SetVisibility(false);
		}
	}

	if (SecondaryWeaponMeshComponent)
	{
		if (NewWeapon && NewWeapon->WeaponMesh && !NewWeapon->SecondaryGripSocket.IsNone())
		{
			SecondaryWeaponMeshComponent->SetStaticMesh(NewWeapon->WeaponMesh);
			SecondaryWeaponMeshComponent->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, NewWeapon->SecondaryGripSocket);
			SecondaryWeaponMeshComponent->SetVisibility(true);
		}
		else
		{
			SecondaryWeaponMeshComponent->SetStaticMesh(nullptr);
			SecondaryWeaponMeshComponent->SetVisibility(false);
		}
	}

	ApplyCharacterColors(PrimaryRobeColor, AccentColor);
}

void AInkPlayerCharacter::EquipMartialArt(UInkMartialArtDataAsset* NewMartialArt)
{
	EquippedMartialArt = NewMartialArt;

	if (CombatComponent)
	{
		CombatComponent->EquippedMartialArt = NewMartialArt;
	}
}

bool AInkPlayerCharacter::UseGourdHeal()
{
	if (CurrentGourdCharges <= 0 || !PostureComponent || PostureComponent->bIsDead)
	{
		return false;
	}

	if (CombatComponent && CombatComponent->AttackState == EInkAttackState::Staggered)
	{
		return false;
	}

	--CurrentGourdCharges;
	const float HealAmount = BaseGourdHealAmount * Attributes.GetGourdHealMultiplier();
	PostureComponent->Heal(HealAmount);
	return true;
}

void AInkPlayerCharacter::RefillGourdCharges()
{
	CurrentGourdCharges = MaxGourdCharges;
}

void AInkPlayerCharacter::RefreshAttributes()
{
	if (PostureComponent)
	{
		PostureComponent->ApplyAttributeBonuses(Attributes);
	}
	if (CombatComponent)
	{
		CombatComponent->SetCharacterAttributes(Attributes);
	}
}

void AInkPlayerCharacter::HandleMove(const FInputActionValue& Value)
{
	if (!Controller)
	{
		return;
	}

	if (CombatComponent && CombatComponent->AttackState == EInkAttackState::Staggered)
	{
		return;
	}

	const FVector2D MovementVector = Value.Get<FVector2D>();
	const FRotator ControlRot = Controller->GetControlRotation();
	const FRotator YawRot(0.0f, ControlRot.Yaw, 0.0f);

	const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
	const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDir, MovementVector.Y);
	AddMovementInput(RightDir, MovementVector.X);
}

void AInkPlayerCharacter::HandleLook(const FInputActionValue& Value)
{
	const FVector2D LookAxis = Value.Get<FVector2D>();
	AddControllerYawInput(LookAxis.X);
	AddControllerPitchInput(LookAxis.Y);
}

void AInkPlayerCharacter::HandleDodgeRoll()
{
	if (CombatComponent)
	{
		CombatComponent->RequestDodgeRoll();
	}
}

void AInkPlayerCharacter::HandleLightOrHeavyStarted()
{
	bHeavyTriggeredThisPress = false;
	if (const UWorld* World = GetWorld())
	{
		AttackPressStartTime = World->GetTimeSeconds();
	}
}

void AInkPlayerCharacter::HandleLightOrHeavyTriggered()
{
	if (bHeavyTriggeredThisPress)
	{
		return;
	}

	if (const UWorld* World = GetWorld())
	{
		const double HeldDuration = World->GetTimeSeconds() - AttackPressStartTime;
		if (HeldDuration >= static_cast<double>(HeavyAttackHoldThreshold))
		{
			bHeavyTriggeredThisPress = true;
			if (SoftLockComponent && SoftLockComponent->HasValidTarget())
			{
				SoftLockComponent->OrientOwnerTowardTarget(0.0f);
			}
			if (CombatComponent)
			{
				CombatComponent->RequestHeavyAttack();
			}
		}
	}
}

void AInkPlayerCharacter::HandleLightOrHeavyCompleted()
{
	if (!bHeavyTriggeredThisPress)
	{
		if (SoftLockComponent && SoftLockComponent->HasValidTarget())
		{
			SoftLockComponent->OrientOwnerTowardTarget(0.0f);
		}
		if (CombatComponent)
		{
			CombatComponent->RequestLightAttack();
		}
	}

	bHeavyTriggeredThisPress = false;
}

void AInkPlayerCharacter::HandleGuardStarted()
{
	if (PostureComponent)
	{
		PostureComponent->StartGuard();
	}
}

void AInkPlayerCharacter::HandleGuardCompleted()
{
	if (PostureComponent)
	{
		PostureComponent->StopGuard();
	}
}

void AInkPlayerCharacter::HandleKick()
{
	if (SoftLockComponent && SoftLockComponent->HasValidTarget())
	{
		SoftLockComponent->OrientOwnerTowardTarget(0.0f);
	}
	if (CombatComponent)
	{
		CombatComponent->RequestKickAttack();
	}
}

void AInkPlayerCharacter::HandleSecretArt()
{
	if (SoftLockComponent && SoftLockComponent->HasValidTarget())
	{
		SoftLockComponent->OrientOwnerTowardTarget(0.0f);
	}
	if (CombatComponent)
	{
		CombatComponent->RequestSecretManualUltimate();
	}
}

void AInkPlayerCharacter::HandleGourdHeal()
{
	UseGourdHeal();
}

void AInkPlayerCharacter::HandleToggleLockOn()
{
	if (SoftLockComponent)
	{
		SoftLockComponent->ToggleLockOn();
	}
}

void AInkPlayerCharacter::ApplyColorsToMeshComponent(UMeshComponent* MeshComp, const FLinearColor& InPrimary, const FLinearColor& InAccent)
{
	if (!MeshComp)
	{
		return;
	}

	const int32 NumMaterials = MeshComp->GetNumMaterials();
	for (int32 SlotIndex = 0; SlotIndex < NumMaterials; ++SlotIndex)
	{
		UMaterialInterface* BaseMat = MeshComp->GetMaterial(SlotIndex);
		if (!BaseMat)
		{
			continue;
		}

		UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(BaseMat);
		if (!MID)
		{
			MID = MeshComp->CreateAndSetMaterialInstanceDynamic(SlotIndex);
		}

		if (MID)
		{
			MID->SetVectorParameterValue(FName(TEXT("PrimaryColor")), InPrimary);
			MID->SetVectorParameterValue(FName(TEXT("AccentColor")), InAccent);
			DynamicMaterialInstances.Add(MID);
		}
	}
}
