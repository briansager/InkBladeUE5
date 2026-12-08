#include "Combat/InkCombatComponent.h"
#include "Combat/InkPostureComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"

UInkCombatComponent::UInkCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UInkCombatComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UInkCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (SecretArtCooldownRemaining > 0.0f)
	{
		SecretArtCooldownRemaining = FMath::Max(0.0f, SecretArtCooldownRemaining - DeltaTime);
	}

	if (AttackState == EInkAttackState::Staggered)
	{
		StaggerTimer -= DeltaTime;
		if (StaggerTimer <= 0.0f)
		{
			ResetCombatState();
		}
		return;
	}

	if (FallbackIFrameTimer > 0.0f)
	{
		FallbackIFrameTimer -= DeltaTime;
		if (FallbackIFrameTimer <= 0.0f)
		{
			bInvulnerable = false;
		}
	}

	if (FallbackActionTimer > 0.0f)
	{
		FallbackActionTimer -= DeltaTime;
		if (FallbackActionTimer <= 0.0f && ActiveMontage == nullptr)
		{
			ResetCombatState();
		}
	}
}

bool UInkCombatComponent::RequestLightAttack()
{
	if (AttackState == EInkAttackState::Staggered || AttackState == EInkAttackState::Dodging)
	{
		return false;
	}

	if (CanStartNewAttack())
	{
		return ExecuteLightStep();
	}

	if (AttackState == EInkAttackState::Windup || AttackState == EInkAttackState::Active || AttackState == EInkAttackState::Recovery)
	{
		bBufferedLight = true;
		bBufferedKick = false;
		bBufferedHeavy = false;
		return true;
	}

	return false;
}

bool UInkCombatComponent::RequestHeavyAttack()
{
	if (AttackState == EInkAttackState::Staggered || AttackState == EInkAttackState::Dodging)
	{
		return false;
	}

	if (CanStartNewAttack())
	{
		return ExecuteHeavyStep();
	}

	if (AttackState == EInkAttackState::Active || AttackState == EInkAttackState::Recovery)
	{
		bBufferedHeavy = true;
		bBufferedLight = false;
		bBufferedKick = false;
		return true;
	}

	return false;
}

bool UInkCombatComponent::RequestKickAttack()
{
	if (AttackState == EInkAttackState::Staggered || AttackState == EInkAttackState::Dodging)
	{
		return false;
	}

	if (CanStartNewAttack())
	{
		return ExecuteKickStep();
	}

	if (AttackState == EInkAttackState::Windup || AttackState == EInkAttackState::Active || AttackState == EInkAttackState::Recovery)
	{
		bBufferedKick = true;
		bBufferedLight = false;
		bBufferedHeavy = false;
		return true;
	}

	return false;
}

bool UInkCombatComponent::RequestSecretManualUltimate()
{
	if (AttackState == EInkAttackState::Staggered || AttackState == EInkAttackState::Dodging)
	{
		return false;
	}

	if (!EquippedMartialArt || SecretArtCooldownRemaining > 0.0f)
	{
		return false;
	}

	if (!CanStartNewAttack())
	{
		return false;
	}

	UInkPostureComponent* PostureComp = GetOwnerPostureComponent();
	if (PostureComp && !PostureComp->SpendShaChi(EquippedMartialArt->ShaChiCost))
	{
		return false;
	}

	ClearBufferedInputs();
	LightComboIndex = 0;
	KickComboIndex = 0;
	bComboWindowOpen = false;
	SecretArtCooldownRemaining = EquippedMartialArt->CooldownSeconds;

	SetAttackState(EInkAttackState::Windup);
	PlayCombatMontage(EquippedMartialArt->UltimateMontage, 1.0f, 1.15f);
	OnSecretArtExecuted.Broadcast(EquippedMartialArt);
	return true;
}

bool UInkCombatComponent::RequestDodgeRoll()
{
	if (AttackState == EInkAttackState::Staggered || AttackState == EInkAttackState::Dodging)
	{
		return false;
	}

	if (UInkPostureComponent* PostureComp = GetOwnerPostureComponent())
	{
		PostureComp->StopGuard();
	}

	ClearBufferedInputs();
	LightComboIndex = 0;
	KickComboIndex = 0;
	bComboWindowOpen = false;

	SetAttackState(EInkAttackState::Dodging);
	bInvulnerable = true;
	FallbackIFrameTimer = DodgeRollDefaultIFrameDuration;

	PlayCombatMontage(DodgeRollMontage, 1.0f, DodgeRollDefaultDuration);
	OnDodgeRollExecuted.Broadcast();
	return true;
}

void UInkCombatComponent::SetComboWindowOpen(bool bOpen)
{
	bComboWindowOpen = bOpen;

	if (!bOpen)
	{
		return;
	}

	if (bBufferedHeavy)
	{
		bBufferedHeavy = false;
		ExecuteHeavyStep();
	}
	else if (bBufferedLight)
	{
		bBufferedLight = false;
		ExecuteLightStep();
	}
	else if (bBufferedKick)
	{
		bBufferedKick = false;
		ExecuteKickStep();
	}
}

void UInkCombatComponent::SetInvulnerable(bool bInvuln)
{
	bInvulnerable = bInvuln;
	if (!bInvuln)
	{
		FallbackIFrameTimer = 0.0f;
	}
}

void UInkCombatComponent::SetAttackState(EInkAttackState NewState)
{
	if (AttackState == NewState)
	{
		return;
	}

	const EInkAttackState Previous = AttackState;
	AttackState = NewState;
	OnAttackStateChanged.Broadcast(Previous, NewState);
}

float UInkCombatComponent::ComputeOutgoingDamage(float BaseMoveMultiplier, bool bIsHeavy, bool bIsQiSkill) const
{
	const float WeaponAttack = EquippedWeapon ? EquippedWeapon->GetEffectiveAttack() : UnarmedBaseAttack;
	float Damage = WeaponAttack * FMath::Max(0.1f, BaseMoveMultiplier);

	if (bIsHeavy)
	{
		Damage *= CachedAttributes.GetHeavyDamageMultiplier();
	}
	else
	{
		Damage *= CachedAttributes.GetLightAndCritMultiplier();
	}

	if (bIsQiSkill)
	{
		Damage *= CachedAttributes.GetQiAndSkillMultiplier();
		if (EquippedMartialArt)
		{
			Damage *= EquippedMartialArt->GetRealmTierMultiplier();
		}
	}

	const float CritChance = EquippedWeapon ? FMath::Clamp(EquippedWeapon->CritChance, 0.0f, 1.0f) : 0.05f;
	if (FMath::FRand() < CritChance)
	{
		Damage *= CritDamageMultiplier;
	}

	return FMath::Max(1.0f, Damage);
}

void UInkCombatComponent::ResetCombatState()
{
	ActiveMontage = nullptr;
	FallbackActionTimer = 0.0f;
	FallbackIFrameTimer = 0.0f;
	StaggerTimer = 0.0f;
	LightComboIndex = 0;
	KickComboIndex = 0;
	bComboWindowOpen = false;
	bInvulnerable = false;
	ClearBufferedInputs();
	SetAttackState(EInkAttackState::Idle);
}

void UInkCombatComponent::EnterStaggerState(float DurationSeconds)
{
	ClearBufferedInputs();
	LightComboIndex = 0;
	KickComboIndex = 0;
	bComboWindowOpen = false;
	bInvulnerable = false;
	FallbackActionTimer = 0.0f;
	FallbackIFrameTimer = 0.0f;
	StaggerTimer = FMath::Max(0.1f, DurationSeconds);

	SetAttackState(EInkAttackState::Staggered);

	if (StaggerMontage)
	{
		PlayCombatMontage(StaggerMontage, 1.0f, StaggerTimer);
	}
}

bool UInkCombatComponent::IsAttacking() const
{
	return AttackState == EInkAttackState::Windup
		|| AttackState == EInkAttackState::Active
		|| AttackState == EInkAttackState::Recovery;
}

bool UInkCombatComponent::CanStartNewAttack() const
{
	return AttackState == EInkAttackState::Idle || bComboWindowOpen;
}

bool UInkCombatComponent::ExecuteLightStep()
{
	// Independent from kick chain: reset kick progression when using LMB light combo.
	KickComboIndex = 0;
	bBufferedKick = false;
	bComboWindowOpen = false;

	const int32 ExecutedIndex = LightComboIndex % MaxComboStages;
	LightComboIndex = (ExecutedIndex + 1) % MaxComboStages;

	const float PlayRate = EquippedWeapon ? EquippedWeapon->AttackSpeed : 1.0f;
	UAnimMontage* MontageToPlay = nullptr;
	if (EquippedWeapon && EquippedWeapon->LightComboMontages.Num() > 0)
	{
		const int32 SafeIndex = ExecutedIndex % EquippedWeapon->LightComboMontages.Num();
		MontageToPlay = EquippedWeapon->LightComboMontages[SafeIndex];
	}

	SetAttackState(EInkAttackState::Windup);
	PlayCombatMontage(MontageToPlay, PlayRate, 0.45f / FMath::Max(0.25f, PlayRate));
	OnLightComboExecuted.Broadcast(ExecutedIndex);
	return true;
}

bool UInkCombatComponent::ExecuteHeavyStep()
{
	LightComboIndex = 0;
	KickComboIndex = 0;
	ClearBufferedInputs();
	bComboWindowOpen = false;

	const float PlayRate = EquippedWeapon ? EquippedWeapon->AttackSpeed : 1.0f;
	UAnimMontage* MontageToPlay = EquippedWeapon ? EquippedWeapon->HeavyAttackMontage.Get() : nullptr;

	SetAttackState(EInkAttackState::Windup);
	PlayCombatMontage(MontageToPlay, PlayRate, 0.75f / FMath::Max(0.25f, PlayRate));
	OnHeavyAttackExecuted.Broadcast();
	return true;
}

bool UInkCombatComponent::ExecuteKickStep()
{
	// Independent from LMB light combo: reset light progression without cross-bleeding.
	LightComboIndex = 0;
	bBufferedLight = false;
	bComboWindowOpen = false;

	const int32 ExecutedIndex = KickComboIndex % MaxComboStages;
	KickComboIndex = (ExecutedIndex + 1) % MaxComboStages;

	UAnimMontage* MontageToPlay = nullptr;
	if (KickComboMontages.Num() > 0)
	{
		const int32 SafeIndex = ExecutedIndex % KickComboMontages.Num();
		MontageToPlay = KickComboMontages[SafeIndex];
	}

	SetAttackState(EInkAttackState::Windup);
	PlayCombatMontage(MontageToPlay, 1.0f, 0.42f);
	OnKickComboExecuted.Broadcast(ExecutedIndex);
	return true;
}

bool UInkCombatComponent::PlayCombatMontage(UAnimMontage* Montage, float PlayRate, float FallbackDuration)
{
	ActiveMontage = nullptr;
	FallbackActionTimer = 0.0f;

	if (Montage)
	{
		if (const ACharacter* OwnerChar = Cast<ACharacter>(GetOwner()))
		{
			if (USkeletalMeshComponent* MeshComp = OwnerChar->GetMesh())
			{
				if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
				{
					const float Duration = AnimInst->Montage_Play(Montage, FMath::Max(0.1f, PlayRate));
					if (Duration > 0.0f)
					{
						ActiveMontage = Montage;
						FOnMontageEnded EndDelegate;
						EndDelegate.BindUObject(this, &UInkCombatComponent::HandleMontageEnded);
						AnimInst->Montage_SetEndDelegate(EndDelegate, Montage);
						return true;
					}
				}
			}
		}
	}

	// No montage assigned or AnimInstance not yet active: recover cleanly via fallback timer.
	FallbackActionTimer = FMath::Max(0.1f, FallbackDuration);
	return false;
}

void UInkCombatComponent::ClearBufferedInputs()
{
	bBufferedLight = false;
	bBufferedKick = false;
	bBufferedHeavy = false;
}

UInkPostureComponent* UInkCombatComponent::GetOwnerPostureComponent() const
{
	if (const AActor* OwnerActor = GetOwner())
	{
		return OwnerActor->FindComponentByClass<UInkPostureComponent>();
	}
	return nullptr;
}

void UInkCombatComponent::HandleMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage != ActiveMontage)
	{
		return;
	}

	ActiveMontage = nullptr;

	// If interrupted by a chained combo or dodge, keep the new state intact.
	if (!bInterrupted && AttackState != EInkAttackState::Staggered)
	{
		ResetCombatState();
	}
}
