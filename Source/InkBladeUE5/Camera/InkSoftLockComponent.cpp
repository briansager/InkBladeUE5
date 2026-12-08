#include "Camera/InkSoftLockComponent.h"
#include "Combat/InkCombatComponent.h"
#include "Combat/InkPostureComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

UInkSoftLockComponent::UInkSoftLockComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UInkSoftLockComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!CurrentTarget)
	{
		return;
	}

	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !IsTargetAliveAndEligible(CurrentTarget))
	{
		ClearLockOn();
		return;
	}

	const float DistSq = FVector::DistSquared(OwnerActor->GetActorLocation(), CurrentTarget->GetActorLocation());
	const float BreakRange = MaxLockRange * BreakLockRangeMultiplier;
	if (DistSq > BreakRange * BreakRange)
	{
		ClearLockOn();
		return;
	}

	const UInkCombatComponent* CombatComp = OwnerActor->FindComponentByClass<UInkCombatComponent>();
	const bool bIsAttacking = CombatComp && CombatComp->IsAttacking();

	if (bIsAttacking)
	{
		OrientOwnerTowardTarget(DeltaTime);
	}

	// Smoothly frame the target with the controller camera:
	// stronger guidance during attacks, gentle/non-aggressive pull during free movement.
	const APawn* OwnerPawn = Cast<APawn>(OwnerActor);
	AController* Controller = OwnerPawn ? OwnerPawn->GetController() : nullptr;
	if (Controller)
	{
		const float CameraSpeed = bIsAttacking ? AttackCameraInterpSpeed : FreeMoveCameraInterpSpeed;
		if (CameraSpeed > 0.0f)
		{
			FVector ViewLocation;
			FRotator ViewRotation;
			Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);

			const FVector AimLocation = CurrentTarget->GetActorLocation() + FVector(0.0f, 0.0f, TargetAimHeightOffset);
			const FRotator DesiredRot = (AimLocation - ViewLocation).Rotation();
			const FRotator CurrentControlRot = Controller->GetControlRotation();

			FRotator TargetControlRot = CurrentControlRot;
			TargetControlRot.Yaw = DesiredRot.Yaw;
			TargetControlRot.Pitch = FMath::Clamp(DesiredRot.Pitch, -35.0f, 20.0f);

			const FRotator SmoothedRot = FMath::RInterpTo(CurrentControlRot, TargetControlRot, DeltaTime, CameraSpeed);
			Controller->SetControlRotation(SmoothedRot);
		}
	}
}

bool UInkSoftLockComponent::ToggleLockOn()
{
	if (HasValidTarget())
	{
		ClearLockOn();
		return false;
	}

	TArray<AActor*> Candidates;
	FVector ViewLocation;
	FVector ViewForward;
	GatherValidCandidates(Candidates, ViewLocation, ViewForward);

	if (Candidates.Num() == 0)
	{
		return false;
	}

	const AActor* OwnerActor = GetOwner();
	const FVector OwnerLoc = OwnerActor ? OwnerActor->GetActorLocation() : ViewLocation;

	AActor* BestTarget = nullptr;
	float BestScore = TNumericLimits<float>::Max();

	for (AActor* Candidate : Candidates)
	{
		const float Dist = FVector::Dist(OwnerLoc, Candidate->GetActorLocation());
		const FVector DirFromView = (Candidate->GetActorLocation() - ViewLocation).GetSafeNormal();
		const float Alignment = FMath::Clamp(FVector::DotProduct(ViewForward, DirFromView), 0.0f, 1.0f);

		// Prefer targets closer to the player and centered in front of the camera.
		const float Score = Dist * (1.5f - 0.5f * Alignment);
		if (Score < BestScore)
		{
			BestScore = Score;
			BestTarget = Candidate;
		}
	}

	if (BestTarget)
	{
		SetCurrentTarget(BestTarget);
		return true;
	}

	return false;
}

bool UInkSoftLockComponent::CycleLockTarget(bool bCycleRight)
{
	if (!HasValidTarget())
	{
		return ToggleLockOn();
	}

	TArray<AActor*> Candidates;
	FVector ViewLocation;
	FVector ViewForward;
	GatherValidCandidates(Candidates, ViewLocation, ViewForward);

	if (Candidates.Num() <= 1)
	{
		return false;
	}

	const FVector CurrentDir = (CurrentTarget->GetActorLocation() - ViewLocation).GetSafeNormal2D();
	const FVector RightAxis = FVector::CrossProduct(FVector::UpVector, CurrentDir).GetSafeNormal2D();

	AActor* BestCandidate = nullptr;
	float BestLateralDist = TNumericLimits<float>::Max();

	for (AActor* Candidate : Candidates)
	{
		if (Candidate == CurrentTarget)
		{
			continue;
		}

		const FVector ToCandidate = (Candidate->GetActorLocation() - ViewLocation).GetSafeNormal2D();
		const float Lateral = FVector::DotProduct(RightAxis, ToCandidate);
		const bool bMatchesSide = bCycleRight ? (Lateral > 0.01f) : (Lateral < -0.01f);

		if (bMatchesSide)
		{
			const float AbsLateral = FMath::Abs(Lateral);
			if (AbsLateral < BestLateralDist)
			{
				BestLateralDist = AbsLateral;
				BestCandidate = Candidate;
			}
		}
	}

	if (BestCandidate)
	{
		SetCurrentTarget(BestCandidate);
		return true;
	}

	return false;
}

void UInkSoftLockComponent::ClearLockOn()
{
	if (CurrentTarget != nullptr)
	{
		SetCurrentTarget(nullptr);
	}
}

void UInkSoftLockComponent::OrientOwnerTowardTarget(float DeltaTime)
{
	if (!HasValidTarget())
	{
		return;
	}

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	FVector ToTarget = CurrentTarget->GetActorLocation() - OwnerActor->GetActorLocation();
	ToTarget.Z = 0.0f;
	if (ToTarget.IsNearlyZero())
	{
		return;
	}

	const FRotator CurrentRot = OwnerActor->GetActorRotation();
	const FRotator DesiredYawRot(0.0f, ToTarget.Rotation().Yaw, 0.0f);
	const FRotator NewRot = (DeltaTime > 0.0f)
		? FMath::RInterpTo(CurrentRot, DesiredYawRot, DeltaTime, AttackCharacterTurnSpeed)
		: DesiredYawRot;

	OwnerActor->SetActorRotation(FRotator(CurrentRot.Pitch, NewRot.Yaw, CurrentRot.Roll));
}

bool UInkSoftLockComponent::HasValidTarget() const
{
	return CurrentTarget != nullptr && IsTargetAliveAndEligible(CurrentTarget);
}

void UInkSoftLockComponent::GatherValidCandidates(TArray<AActor*>& OutCandidates, FVector& OutViewLocation, FVector& OutViewForward) const
{
	OutCandidates.Reset();

	const AActor* OwnerActor = GetOwner();
	UWorld* World = GetWorld();
	if (!OwnerActor || !World)
	{
		return;
	}

	OutViewLocation = OwnerActor->GetActorLocation();
	OutViewForward = OwnerActor->GetActorForwardVector();

	if (const APawn* OwnerPawn = Cast<APawn>(OwnerActor))
	{
		if (const AController* Controller = OwnerPawn->GetController())
		{
			FRotator ViewRot;
			Controller->GetPlayerViewPoint(OutViewLocation, ViewRot);
			OutViewForward = ViewRot.Vector();
		}
	}

	const float MaxRangeSq = MaxLockRange * MaxLockRange;
	const FVector OwnerLoc = OwnerActor->GetActorLocation();

	for (TActorIterator<APawn> It(World); It; ++It)
	{
		APawn* Candidate = *It;
		if (!Candidate || Candidate == OwnerActor)
		{
			continue;
		}

		if (!IsTargetAliveAndEligible(Candidate))
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(OwnerLoc, Candidate->GetActorLocation());
		if (DistSq > MaxRangeSq)
		{
			continue;
		}

		const FVector DirFromView = (Candidate->GetActorLocation() - OutViewLocation).GetSafeNormal();
		if (FVector::DotProduct(OutViewForward, DirFromView) < MinCameraForwardDot)
		{
			continue;
		}

		if (bRequireLineOfSight && !HasLineOfSightTo(Candidate, OutViewLocation))
		{
			continue;
		}

		OutCandidates.Add(Candidate);
	}
}

bool UInkSoftLockComponent::IsTargetAliveAndEligible(const AActor* Candidate) const
{
	if (!IsValid(Candidate) || Candidate == GetOwner())
	{
		return false;
	}

	const UInkPostureComponent* PostureComp = Candidate->FindComponentByClass<UInkPostureComponent>();
	if (PostureComp && PostureComp->bIsDead)
	{
		return false;
	}

	const bool bHasHostileTag = !HostileActorTag.IsNone() && Candidate->ActorHasTag(HostileActorTag);
	if (bHasHostileTag)
	{
		return true;
	}

	return bAcceptAnyPosturePawn && PostureComp != nullptr;
}

bool UInkSoftLockComponent::HasLineOfSightTo(const AActor* Candidate, const FVector& ViewLocation) const
{
	const UWorld* World = GetWorld();
	if (!World || !Candidate)
	{
		return false;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(InkSoftLockLOS), false, GetOwner());
	QueryParams.AddIgnoredActor(Candidate);

	FHitResult HitResult;
	const FVector TargetPoint = Candidate->GetActorLocation() + FVector(0.0f, 0.0f, TargetAimHeightOffset);
	const bool bBlocked = World->LineTraceSingleByChannel(HitResult, ViewLocation, TargetPoint, ECC_Visibility, QueryParams);
	return !bBlocked;
}

void UInkSoftLockComponent::SetCurrentTarget(AActor* NewTarget)
{
	if (CurrentTarget == NewTarget)
	{
		return;
	}

	CurrentTarget = NewTarget;
	OnSoftLockTargetChanged.Broadcast(CurrentTarget);
}
