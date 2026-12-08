#include "Combat/InkPostureComponent.h"
#include "Combat/InkCombatComponent.h"
#include "Engine/World.h"

UInkPostureComponent::UInkPostureComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UInkPostureComponent::BeginPlay()
{
	Super::BeginPlay();

	BaseMaxHealth = MaxHealth;
	BaseMaxPosture = MaxPosture;
	CurrentHealth = FMath::Clamp(CurrentHealth, 0.0f, MaxHealth);
	CurrentPosture = FMath::Clamp(CurrentPosture, 0.0f, MaxPosture);
	CurrentShaChi = FMath::Clamp(CurrentShaChi, 0.0f, MaxShaChi);
}

void UInkPostureComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bIsDead)
	{
		return;
	}

	if (bIsPostureBroken)
	{
		GuardBreakTimerRemaining -= DeltaTime;
		if (GuardBreakTimerRemaining <= 0.0f)
		{
			bIsPostureBroken = false;
			GuardBreakTimerRemaining = 0.0f;
			CurrentPosture = 0.0f;
			OnPostureChanged.Broadcast(CurrentPosture, MaxPosture);
			OnPostureBreakRecovered.Broadcast();
		}
		return;
	}

	if (CurrentPosture > 0.0f && !bIsGuarding)
	{
		TimeSinceLastPostureImpact += DeltaTime;
		if (TimeSinceLastPostureImpact >= PostureRecoveryDelaySeconds)
		{
			const float PreviousPosture = CurrentPosture;
			CurrentPosture = FMath::Max(0.0f, CurrentPosture - PostureRecoveryRatePerSecond * DeltaTime);
			if (!FMath::IsNearlyEqual(PreviousPosture, CurrentPosture))
			{
				OnPostureChanged.Broadcast(CurrentPosture, MaxPosture);
			}
		}
	}
}

void UInkPostureComponent::StartGuard()
{
	if (bIsDead || bIsPostureBroken)
	{
		return;
	}

	bIsGuarding = true;
	if (const UWorld* World = GetWorld())
	{
		GuardStartTimeSeconds = World->GetTimeSeconds();
	}
}

void UInkPostureComponent::StopGuard()
{
	bIsGuarding = false;
}

bool UInkPostureComponent::IsWithinDeflectWindow() const
{
	if (!bIsGuarding || bIsPostureBroken || bIsDead)
	{
		return false;
	}

	if (const UWorld* World = GetWorld())
	{
		const double Elapsed = World->GetTimeSeconds() - GuardStartTimeSeconds;
		return Elapsed >= 0.0 && Elapsed <= static_cast<double>(DeflectWindowSeconds);
	}

	return false;
}

EInkStrikeResult UInkPostureComponent::ReceiveStrike(float HealthDamage, float PostureDamage, AActor* InstigatorActor, bool bUnblockable)
{
	if (bIsDead)
	{
		return EInkStrikeResult::Hit;
	}

	// Respect dodge-roll invulnerability frames if owner has a combat component.
	if (const AActor* OwnerActor = GetOwner())
	{
		if (const UInkCombatComponent* CombatComp = OwnerActor->FindComponentByClass<UInkCombatComponent>())
		{
			if (CombatComp->IsInvulnerable())
			{
				return EInkStrikeResult::Invulnerable;
			}
		}
	}

	const float ClampedHealthDamage = FMath::Max(0.0f, HealthDamage);
	const float ClampedPostureDamage = FMath::Max(0.0f, PostureDamage);

	// 1. Check 0.20s Deflect window (only for blockable strikes).
	if (!bUnblockable && IsWithinDeflectWindow())
	{
		// Minimal self-posture; a successful deflect never breaks the defender's own posture.
		const float SelfPostureCost = ClampedPostureDamage * DeflectSelfPostureRatio;
		const float SafeMax = FMath::Max(0.0f, MaxPosture - 1.0f);
		CurrentPosture = FMath::Clamp(CurrentPosture + SelfPostureCost, 0.0f, SafeMax);
		TimeSinceLastPostureImpact = 0.0f;
		OnPostureChanged.Broadcast(CurrentPosture, MaxPosture);

		GainShaChi(DeflectShaChiGain);

		// Reflect heavy posture damage back onto the attacker.
		if (InstigatorActor && InstigatorActor != GetOwner())
		{
			if (UInkPostureComponent* AttackerPosture = InstigatorActor->FindComponentByClass<UInkPostureComponent>())
			{
				const float CounterPosture = FMath::Max(ClampedPostureDamage * DeflectCounterPostureMultiplier, MinDeflectCounterPosture);
				AttackerPosture->ApplyPostureDamage(CounterPosture, GetOwner());
			}
		}

		OnDeflectSuccess.Broadcast(InstigatorActor);
		return EInkStrikeResult::Deflected;
	}

	// 2. Check regular Guard (outside deflect window, blockable strikes).
	if (!bUnblockable && bIsGuarding && !bIsPostureBroken)
	{
		const float MitigatedHealthDamage = ClampedHealthDamage * (1.0f - FMath::Clamp(GuardHealthMitigation, 0.0f, 1.0f));
		if (MitigatedHealthDamage > 0.0f)
		{
			ApplyHealthDamageInternal(MitigatedHealthDamage, InstigatorActor);
		}

		TimeSinceLastPostureImpact = 0.0f;
		CurrentPosture = FMath::Clamp(CurrentPosture + ClampedPostureDamage, 0.0f, MaxPosture);
		OnPostureChanged.Broadcast(CurrentPosture, MaxPosture);

		if (CurrentPosture >= MaxPosture)
		{
			TriggerPostureBreak(InstigatorActor);
			return EInkStrikeResult::GuardBroken;
		}

		OnGuardBlock.Broadcast(InstigatorActor, MitigatedHealthDamage, ClampedPostureDamage);
		return EInkStrikeResult::Guarded;
	}

	// 3. Direct unguarded or unblockable hit.
	ApplyHealthDamageInternal(ClampedHealthDamage, InstigatorActor);

	if (!bIsDead && ClampedPostureDamage > 0.0f)
	{
		ApplyPostureDamage(ClampedPostureDamage * 0.65f, InstigatorActor);
	}

	return EInkStrikeResult::Hit;
}

void UInkPostureComponent::ApplyPostureDamage(float PostureDamage, AActor* InstigatorActor)
{
	if (bIsDead || bIsPostureBroken || PostureDamage <= 0.0f)
	{
		return;
	}

	TimeSinceLastPostureImpact = 0.0f;
	CurrentPosture = FMath::Clamp(CurrentPosture + PostureDamage, 0.0f, MaxPosture);
	OnPostureChanged.Broadcast(CurrentPosture, MaxPosture);

	if (CurrentPosture >= MaxPosture)
	{
		TriggerPostureBreak(InstigatorActor);
	}
}

bool UInkPostureComponent::SpendShaChi(float Amount)
{
	if (Amount <= 0.0f)
	{
		return true;
	}

	if (CurrentShaChi < Amount)
	{
		return false;
	}

	CurrentShaChi = FMath::Clamp(CurrentShaChi - Amount, 0.0f, MaxShaChi);
	OnShaChiChanged.Broadcast(CurrentShaChi, MaxShaChi);
	return true;
}

void UInkPostureComponent::GainShaChi(float Amount)
{
	if (Amount <= 0.0f || bIsDead)
	{
		return;
	}

	const float Previous = CurrentShaChi;
	CurrentShaChi = FMath::Clamp(CurrentShaChi + Amount, 0.0f, MaxShaChi);
	if (!FMath::IsNearlyEqual(Previous, CurrentShaChi))
	{
		OnShaChiChanged.Broadcast(CurrentShaChi, MaxShaChi);
	}
}

void UInkPostureComponent::Heal(float Amount)
{
	if (Amount <= 0.0f || bIsDead)
	{
		return;
	}

	const float Previous = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0.0f, MaxHealth);
	if (!FMath::IsNearlyEqual(Previous, CurrentHealth))
	{
		OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
	}
}

void UInkPostureComponent::ApplyAttributeBonuses(const FInkCharacterAttributes& Attributes)
{
	const float PreviousMaxHealth = MaxHealth;
	MaxHealth = BaseMaxHealth + Attributes.GetBonusMaxHP();
	if (MaxHealth > PreviousMaxHealth && !bIsDead)
	{
		CurrentHealth = FMath::Clamp(CurrentHealth + (MaxHealth - PreviousMaxHealth), 0.0f, MaxHealth);
	}
	else
	{
		CurrentHealth = FMath::Clamp(CurrentHealth, 0.0f, MaxHealth);
	}

	MaxPosture = BaseMaxPosture + Attributes.GetBonusMaxPosture();
	CurrentPosture = FMath::Clamp(CurrentPosture, 0.0f, MaxPosture);

	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
	OnPostureChanged.Broadcast(CurrentPosture, MaxPosture);
}

void UInkPostureComponent::TriggerPostureBreak(AActor* InstigatorActor)
{
	bIsGuarding = false;
	bIsPostureBroken = true;
	GuardBreakTimerRemaining = GuardBreakDurationSeconds;

	if (AActor* OwnerActor = GetOwner())
	{
		if (UInkCombatComponent* CombatComp = OwnerActor->FindComponentByClass<UInkCombatComponent>())
		{
			CombatComp->EnterStaggerState(GuardBreakDurationSeconds);
		}
	}

	OnPostureBroken.Broadcast(InstigatorActor);
}

void UInkPostureComponent::ApplyHealthDamageInternal(float Damage, AActor* InstigatorActor)
{
	if (Damage <= 0.0f || bIsDead)
	{
		return;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth - Damage, 0.0f, MaxHealth);
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

	if (CurrentHealth <= 0.0f)
	{
		bIsDead = true;
		bIsGuarding = false;
		OnDeath.Broadcast(InstigatorActor);
	}
}
