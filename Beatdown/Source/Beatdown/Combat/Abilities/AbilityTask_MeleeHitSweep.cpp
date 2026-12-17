#include "AbilityTask_MeleeHitSweep.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

UAbilityTask_MeleeHitSweep::UAbilityTask_MeleeHitSweep()
{
	bTickingTask = true;
}

UAbilityTask_MeleeHitSweep* UAbilityTask_MeleeHitSweep::CreateMeleeHitSweep(UGameplayAbility* owningAbility, USkeletalMeshComponent* mesh, const FName socketName, const float radius)
{
	UAbilityTask_MeleeHitSweep* task = NewAbilityTask<UAbilityTask_MeleeHitSweep>(owningAbility);
	task->Mesh = mesh;
	task->SocketName = socketName;
	task->Radius = radius;
	return task;
}

void UAbilityTask_MeleeHitSweep::Activate()
{
	Super::Activate();

	if (Mesh == nullptr)
	{
		EndTask();
		return;
	}

	PreviousSocketLocation = Mesh->GetSocketLocation(SocketName);
	Sweep(PreviousSocketLocation, PreviousSocketLocation);
}

void UAbilityTask_MeleeHitSweep::TickTask(const float deltaTime)
{
	Super::TickTask(deltaTime);

	if (Mesh == nullptr)
		return;

	const FVector socketLocation = Mesh->GetSocketLocation(SocketName);
	Sweep(PreviousSocketLocation, socketLocation);
	PreviousSocketLocation = socketLocation;
}

void UAbilityTask_MeleeHitSweep::Sweep(const FVector& startLocation, const FVector& endLocation)
{
	FCollisionQueryParams queryParams(SCENE_QUERY_STAT(MeleeHitSweep), false);
	queryParams.AddIgnoredActor(GetAvatarActor());

	TArray<FHitResult> hitResults;
	GetWorld()->SweepMultiByObjectType(hitResults, startLocation, endLocation, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Radius), queryParams);

	for (const FHitResult& hitResult : hitResults)
	{
		AActor* hitActor = hitResult.GetActor();
		if (hitActor == nullptr || HitActors.Contains(hitActor))
			continue;

		HitActors.Add(hitActor);
		OnHitDetected.Broadcast(hitResult);
	}
}
