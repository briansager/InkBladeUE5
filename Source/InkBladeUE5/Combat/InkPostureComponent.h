#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/InkItemTypes.h"
#include "InkPostureComponent.generated.h"

/** Outcome of an incoming strike evaluated by UInkPostureComponent. */
UENUM(BlueprintType)
enum class EInkStrikeResult : uint8
{
	Hit          UMETA(DisplayName = "Direct Hit"),
	Guarded      UMETA(DisplayName = "Guarded"),
	Deflected    UMETA(DisplayName = "Deflected"),
	GuardBroken  UMETA(DisplayName = "Guard Broken"),
	Invulnerable UMETA(DisplayName = "Invulnerable (Dodged)")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInkDeflectSuccess, AActor*, InstigatorActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnInkGuardBlock, AActor*, InstigatorActor, float, ChipHealthDamage, float, PostureTaken);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInkPostureBroken, AActor*, InstigatorActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInkPostureBreakRecovered);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInkResourceChanged, float, CurrentValue, float, MaxValue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInkDeath, AActor*, KillerActor);

/**
 * Manages Health, Posture, Sha-Chi, Guarding, 0.20s Deflect timing,
 * Guard-Break vulnerability, and delayed automatic Posture recovery.
 */
UCLASS(ClassGroup = (InkBlade), meta = (BlueprintSpawnableComponent))
class INKBLADEUE5_API UInkPostureComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInkPostureComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- Vitals & Resources ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Vitals", meta = (ClampMin = "1.0"))
	float MaxHealth = 220.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|Vitals")
	float CurrentHealth = 220.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Posture", meta = (ClampMin = "1.0"))
	float MaxPosture = 120.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|Posture")
	float CurrentPosture = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|ShaChi", meta = (ClampMin = "1.0"))
	float MaxShaChi = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|ShaChi", meta = (ClampMin = "0.0"))
	float CurrentShaChi = 40.0f;

	// --- Guard & Deflect Tuning ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Guard", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float DeflectWindowSeconds = 0.20f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Guard", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GuardHealthMitigation = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Guard", meta = (ClampMin = "0.0"))
	float DeflectShaChiGain = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Guard", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DeflectSelfPostureRatio = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Guard", meta = (ClampMin = "0.0"))
	float DeflectCounterPostureMultiplier = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Guard", meta = (ClampMin = "0.0"))
	float MinDeflectCounterPosture = 32.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Posture", meta = (ClampMin = "0.0"))
	float PostureRecoveryDelaySeconds = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Posture", meta = (ClampMin = "0.0"))
	float PostureRecoveryRatePerSecond = 28.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|Posture", meta = (ClampMin = "0.1"))
	float GuardBreakDurationSeconds = 2.0f;

	// --- Runtime State ---

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|Guard")
	bool bIsGuarding = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|Posture")
	bool bIsPostureBroken = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|Vitals")
	bool bIsDead = false;

	// --- Delegates ---

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|Events")
	FOnInkDeflectSuccess OnDeflectSuccess;

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|Events")
	FOnInkGuardBlock OnGuardBlock;

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|Events")
	FOnInkPostureBroken OnPostureBroken;

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|Events")
	FOnInkPostureBreakRecovered OnPostureBreakRecovered;

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|Events")
	FOnInkResourceChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|Events")
	FOnInkResourceChanged OnPostureChanged;

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|Events")
	FOnInkResourceChanged OnShaChiChanged;

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|Events")
	FOnInkDeath OnDeath;

	// --- API ---

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Guard")
	void StartGuard();

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Guard")
	void StopGuard();

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Combat")
	EInkStrikeResult ReceiveStrike(float HealthDamage, float PostureDamage, AActor* InstigatorActor, bool bUnblockable = false);

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Posture")
	void ApplyPostureDamage(float PostureDamage, AActor* InstigatorActor = nullptr);

	UFUNCTION(BlueprintCallable, Category = "InkBlade|ShaChi")
	bool SpendShaChi(float Amount);

	UFUNCTION(BlueprintCallable, Category = "InkBlade|ShaChi")
	void GainShaChi(float Amount);

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Vitals")
	void Heal(float Amount);

	UFUNCTION(BlueprintCallable, Category = "InkBlade|Vitals")
	void ApplyAttributeBonuses(const FInkCharacterAttributes& Attributes);

	UFUNCTION(BlueprintPure, Category = "InkBlade|Guard")
	bool IsWithinDeflectWindow() const;

	UFUNCTION(BlueprintPure, Category = "InkBlade|Vitals")
	float GetHealthNormalized() const { return MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f; }

	UFUNCTION(BlueprintPure, Category = "InkBlade|Posture")
	float GetPostureNormalized() const { return MaxPosture > 0.0f ? CurrentPosture / MaxPosture : 0.0f; }

	UFUNCTION(BlueprintPure, Category = "InkBlade|ShaChi")
	float GetShaChiNormalized() const { return MaxShaChi > 0.0f ? CurrentShaChi / MaxShaChi : 0.0f; }

private:
	float BaseMaxHealth = 220.0f;
	float BaseMaxPosture = 120.0f;
	double GuardStartTimeSeconds = -100.0;
	float TimeSinceLastPostureImpact = 0.0f;
	float GuardBreakTimerRemaining = 0.0f;

	void TriggerPostureBreak(AActor* InstigatorActor);
	void ApplyHealthDamageInternal(float Damage, AActor* InstigatorActor);
};
