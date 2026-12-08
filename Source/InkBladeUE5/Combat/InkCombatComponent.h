#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/InkItemTypes.h"
#include "InkCombatComponent.generated.h"

class UAnimMontage;
class UInkMartialArtDataAsset;
class UInkPostureComponent;
class UInkWeaponDataAsset;

/** High-level combat action state machine. */
UENUM(BlueprintType)
enum class EInkAttackState : uint8
{
	Idle      UMETA(DisplayName = "Idle"),
	Windup    UMETA(DisplayName = "Windup"),
	Active    UMETA(DisplayName = "Active"),
	Recovery  UMETA(DisplayName = "Recovery"),
	Dodging   UMETA(DisplayName = "Dodging"),
	Staggered UMETA(DisplayName = "Staggered")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInkAttackStateChanged, EInkAttackState, PreviousState, EInkAttackState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInkLightComboExecuted, int32, ComboIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInkKickComboExecuted, int32, KickIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInkHeavyAttackExecuted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInkSecretArtExecuted, UInkMartialArtDataAsset*, MartialArt);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInkDodgeRollExecuted);

/**
 * Drives InkBlade's 4-hit light combo, hold-heavy attack, independent 4-stage kick chain,
 * Secret Manual ultimate, grounded dodge roll with i-frames, and AnimNotify combat hooks.
 */
UCLASS(ClassGroup = (InkBlade), meta = (BlueprintSpawnableComponent))
class INKBLADEUE5_API UInkCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInkCombatComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- Equipped Gear & Montages ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Equipment")
	TObjectPtr<UInkWeaponDataAsset> EquippedWeapon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Equipment")
	TObjectPtr<UInkMartialArtDataAsset> EquippedMartialArt;

	/** Independent 4-stage martial arts kick combo montages ([X]). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Animation")
	TArray<TObjectPtr<UAnimMontage>> KickComboMontages;

	/** Grounded shoulder-roll dodge montage ([Space]). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Animation")
	TObjectPtr<UAnimMontage> DodgeRollMontage;

	/** Guard-break stagger montage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Animation")
	TObjectPtr<UAnimMontage> StaggerMontage;

	// --- Combat Tuning ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Combat", meta = (ClampMin = "1.0"))
	float UnarmedBaseAttack = 16.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Combat", meta = (ClampMin = "1.0"))
	float CritDamageMultiplier = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Combat", meta = (ClampMin = "0.1"))
	float DodgeRollDefaultDuration = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Combat", meta = (ClampMin = "0.05"))
	float DodgeRollDefaultIFrameDuration = 0.30f;

	// --- Runtime State ---

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|State")
	EInkAttackState AttackState = EInkAttackState::Idle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|State")
	int32 LightComboIndex = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|State")
	int32 KickComboIndex = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|State")
	bool bComboWindowOpen = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|State")
	bool bBufferedLight = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|State")
	bool bBufferedKick = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|State")
	bool bBufferedHeavy = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|State")
	bool bInvulnerable = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|State")
	float SecretArtCooldownRemaining = 0.0f;

	// --- Delegates ---

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|Events")
	FOnInkAttackStateChanged OnAttackStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|Events")
	FOnInkLightComboExecuted OnLightComboExecuted;

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|Events")
	FOnInkKickComboExecuted OnKickComboExecuted;

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|Events")
	FOnInkHeavyAttackExecuted OnHeavyAttackExecuted;

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|Events")
	FOnInkSecretArtExecuted OnSecretArtExecuted;

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|Events")
	FOnInkDodgeRollExecuted OnDodgeRollExecuted;

	// --- Combat Requests ---

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Combat")
	bool RequestLightAttack();

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Combat")
	bool RequestHeavyAttack();

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Combat")
	bool RequestKickAttack();

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Combat")
	bool RequestSecretManualUltimate();

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Combat")
	bool RequestDodgeRoll();

	// --- AnimNotify & State Hooks ---

	UFUNCTION(BlueprintCallable, Category = "InkBlade|AnimNotify")
	void SetComboWindowOpen(bool bOpen);

	UFUNCTION(BlueprintCallable, Category = "InkBlade|AnimNotify")
	void SetInvulnerable(bool bInvuln);

	UFUNCTION(BlueprintCallable, Category = "InkBlade|AnimNotify")
	void SetAttackState(EInkAttackState NewState);

	UFUNCTION(BlueprintPure, Category = "InkBlade|Combat")
	float ComputeOutgoingDamage(float BaseMoveMultiplier, bool bIsHeavy, bool bIsQiSkill) const;

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Combat")
	void ResetCombatState();

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Combat")
	void EnterStaggerState(float DurationSeconds);

	UFUNCTION(BlueprintPure, Category = "InkBlade|Combat")
	bool IsInvulnerable() const { return bInvulnerable; }

	UFUNCTION(BlueprintPure, Category = "InkBlade|Combat")
	bool IsAttacking() const;

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Combat")
	void SetCharacterAttributes(const FInkCharacterAttributes& InAttributes) { CachedAttributes = InAttributes; }

private:
	static constexpr int32 MaxComboStages = 4;

	FInkCharacterAttributes CachedAttributes;

	UPROPERTY()
	TObjectPtr<UAnimMontage> ActiveMontage;

	float FallbackActionTimer = 0.0f;
	float FallbackIFrameTimer = 0.0f;
	float StaggerTimer = 0.0f;

	bool CanStartNewAttack() const;
	bool ExecuteLightStep();
	bool ExecuteHeavyStep();
	bool ExecuteKickStep();
	bool PlayCombatMontage(UAnimMontage* Montage, float PlayRate, float FallbackDuration);
	void ClearBufferedInputs();
	UInkPostureComponent* GetOwnerPostureComponent() const;

	UFUNCTION()
	void HandleMontageEnded(UAnimMontage* Montage, bool bInterrupted);
};
