#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InkSoftLockComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInkSoftLockTargetChanged, AActor*, NewTarget);

/**
 * Smart Soft-Lock targeting component ([Tab]).
 * Finds/cycles hostile targets within 18m in front of the camera and smoothly
 * orients the character/controller during attacks without aggressive snapping during free movement.
 */
UCLASS(ClassGroup = (InkBlade), meta = (BlueprintSpawnableComponent))
class INKBLADEUE5_API UInkSoftLockComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInkSoftLockComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- Configuration ---

	/** Maximum lock-on acquisition distance in cm (1800 cm = 18m). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|SoftLock", meta = (ClampMin = "200.0"))
	float MaxLockRange = 1800.0f;

	/** Multiplier applied to MaxLockRange before an active lock breaks automatically. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|SoftLock", meta = (ClampMin = "1.0"))
	float BreakLockRangeMultiplier = 1.25f;

	/** Minimum dot product with camera forward vector to qualify as in front of the camera. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|SoftLock", meta = (ClampMin = "-1.0", ClampMax = "0.99"))
	float MinCameraForwardDot = 0.25f;

	/** Character yaw interpolation speed when actively attacking a locked target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|SoftLock", meta = (ClampMin = "1.0"))
	float AttackCharacterTurnSpeed = 14.0f;

	/** Controller camera interpolation speed while attacking a locked target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|SoftLock", meta = (ClampMin = "0.5"))
	float AttackCameraInterpSpeed = 6.5f;

	/** Gentle camera framing interpolation speed during free movement (non-aggressive). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|SoftLock", meta = (ClampMin = "0.0"))
	float FreeMoveCameraInterpSpeed = 2.0f;

	/** Vertical aim offset (cm) to frame the target's torso/upper chest. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|SoftLock")
	float TargetAimHeightOffset = 45.0f;

	/** Tag identifying hostile actors for soft-lock targeting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|SoftLock")
	FName HostileActorTag = FName(TEXT("Hostile"));

	/** If true, any non-owner Pawn with a living UInkPostureComponent is also valid for lock-on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|SoftLock")
	bool bAcceptAnyPosturePawn = true;

	/** Require unobstructed visibility trace to acquire a lock target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InkBlade|SoftLock")
	bool bRequireLineOfSight = true;

	// --- Runtime State ---

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "InkBlade|SoftLock")
	TObjectPtr<AActor> CurrentTarget;

	// --- Delegates ---

	UPROPERTY(BlueprintAssignable, Category = "InkBlade|SoftLock")
	FOnInkSoftLockTargetChanged OnSoftLockTargetChanged;

	// --- API ---

	/** Toggles lock-on: acquires nearest valid target if unlocked, or clears if locked. */
	UFUNCTION(BlueprintCallable, Category = "InkBlade|SoftLock")
	bool ToggleLockOn();

	/** Cycles to the next valid hostile target to the right or left of the current target. */
	UFUNCTION(BlueprintCallable, Category = "InkBlade|SoftLock")
	bool CycleLockTarget(bool bCycleRight = true);

	/** Clears the active soft-lock target. */
	UFUNCTION(BlueprintCallable, Category = "InkBlade|SoftLock")
	void ClearLockOn();

	/** Immediately aligns character facing toward the locked target if one is active (call on attack start). */
	UFUNCTION(BlueprintCallable, Category = "InkBlade|SoftLock")
	void OrientOwnerTowardTarget(float DeltaTime);

	UFUNCTION(BlueprintPure, Category = "InkBlade|SoftLock")
	bool HasValidTarget() const;

	UFUNCTION(BlueprintPure, Category = "InkBlade|SoftLock")
	AActor* GetCurrentTarget() const { return CurrentTarget; }

private:
	void GatherValidCandidates(TArray<AActor*>& OutCandidates, FVector& OutViewLocation, FVector& OutViewForward) const;
	bool IsTargetAliveAndEligible(const AActor* Candidate) const;
	bool HasLineOfSightTo(const AActor* Candidate, const FVector& ViewLocation) const;
	void SetCurrentTarget(AActor* NewTarget);
};
