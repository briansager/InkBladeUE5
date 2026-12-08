#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "Data/InkItemTypes.h"
#include "InkPlayerCharacter.generated.h"

class UCameraComponent;
class UInkCombatComponent;
class UInkMartialArtDataAsset;
class UInkPostureComponent;
class UInkSoftLockComponent;
class UInkWeaponDataAsset;
class UInputAction;
class UInputMappingContext;
class UMaterialInstanceDynamic;
class UNiagaraComponent;
class USpringArmComponent;
class UStaticMeshComponent;

/**
 * Customizable Murim Regressor player character.
 * Integrates third-person camera, Posture/Deflect, 4-hit Combo/Kick/Roll/Ultimate combat,
 * Smart Soft-Lock targeting, Enhanced Input, and runtime Primary/Accent material customization.
 */
UCLASS()
class INKBLADEUE5_API AInkPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AInkPlayerCharacter();

	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// --- Camera & Weapon Components ---

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|Visuals")
	TObjectPtr<UStaticMeshComponent> WeaponMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|Visuals")
	TObjectPtr<UStaticMeshComponent> SecondaryWeaponMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|Visuals")
	TObjectPtr<UNiagaraComponent> WeaponTrailNiagaraComponent;

	// --- Core Gameplay Components ---

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|Combat")
	TObjectPtr<UInkPostureComponent> PostureComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|Combat")
	TObjectPtr<UInkCombatComponent> CombatComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|Camera")
	TObjectPtr<UInkSoftLockComponent> SoftLockComponent;

	// --- Progression & Equipment ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Progression")
	FInkCharacterAttributes Attributes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Progression")
	EInkFaction Faction = EInkFaction::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Equipment")
	TObjectPtr<UInkWeaponDataAsset> EquippedWeapon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Equipment")
	TObjectPtr<UInkMartialArtDataAsset> EquippedMartialArt;

	// --- Gourd Healing ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Gourd", meta = (ClampMin = "0"))
	int32 MaxGourdCharges = 4;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|Gourd")
	int32 CurrentGourdCharges = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Gourd", meta = (ClampMin = "1.0"))
	float BaseGourdHealAmount = 75.0f;

	// --- Customization ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Appearance")
	FLinearColor PrimaryRobeColor = FLinearColor(0.08f, 0.10f, 0.14f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Appearance")
	FLinearColor AccentColor = FLinearColor(0.18f, 0.68f, 0.62f, 1.0f);

	/** Hold duration (seconds) on IA_LightOrHeavy before firing a Heavy Attack instead of Light. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Input", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float HeavyAttackHoldThreshold = 0.24f;

	// --- Enhanced Input ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "InkBlade|Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "InkBlade|Input")
	TObjectPtr<UInputAction> IA_Move;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "InkBlade|Input")
	TObjectPtr<UInputAction> IA_Look;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "InkBlade|Input")
	TObjectPtr<UInputAction> IA_Jump;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "InkBlade|Input")
	TObjectPtr<UInputAction> IA_DodgeRoll;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "InkBlade|Input")
	TObjectPtr<UInputAction> IA_LightOrHeavy;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "InkBlade|Input")
	TObjectPtr<UInputAction> IA_GuardDeflect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "InkBlade|Input")
	TObjectPtr<UInputAction> IA_Kick;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "InkBlade|Input")
	TObjectPtr<UInputAction> IA_SecretArt;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "InkBlade|Input")
	TObjectPtr<UInputAction> IA_GourdHeal;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "InkBlade|Input")
	TObjectPtr<UInputAction> IA_ToggleLockOn;

	// --- Public Blueprint API ---

	/** Applies PrimaryColor and AccentColor via UMaterialInstanceDynamic across character, weapon, and trail materials. */
	UFUNCTION(BlueprintCallable, Category = "InkBlade|Appearance")
	void ApplyCharacterColors(FLinearColor InPrimaryRobeColor, FLinearColor InAccentColor);

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Equipment")
	void EquipWeapon(UInkWeaponDataAsset* NewWeapon);

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Equipment")
	void EquipMartialArt(UInkMartialArtDataAsset* NewMartialArt);

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Gourd")
	bool UseGourdHeal();

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Gourd")
	void RefillGourdCharges();

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Progression")
	void RefreshAttributes();

protected:
	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleDodgeRoll();
	void HandleLightOrHeavyStarted();
	void HandleLightOrHeavyTriggered();
	void HandleLightOrHeavyCompleted();
	void HandleGuardStarted();
	void HandleGuardCompleted();
	void HandleKick();
	void HandleSecretArt();
	void HandleGourdHeal();
	void HandleToggleLockOn();

private:
	double AttackPressStartTime = 0.0;
	bool bHeavyTriggeredThisPress = false;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DynamicMaterialInstances;

	void ApplyColorsToMeshComponent(UMeshComponent* MeshComp, const FLinearColor& InPrimary, const FLinearColor& InAccent);
};
