#include "LockOnTargetComponent.h"

#include "Combat/LockOn/LockOnTargetSubsystem.h"

void ULockOnTargetComponent::BeginPlay()
{
	Super::BeginPlay();

	ULockOnTargetSubsystem* lockOnTargetSubsystem = GetWorld()->GetSubsystem<ULockOnTargetSubsystem>();
	if (lockOnTargetSubsystem == nullptr)
		return;

	lockOnTargetSubsystem->RegisterTarget(this);
}

void ULockOnTargetComponent::EndPlay(const EEndPlayReason::Type endPlayReason)
{
	ULockOnTargetSubsystem* lockOnTargetSubsystem = GetWorld()->GetSubsystem<ULockOnTargetSubsystem>();
	if (lockOnTargetSubsystem != nullptr)
	{
		lockOnTargetSubsystem->UnregisterTarget(this);
	}

	Super::EndPlay(endPlayReason);
}
