#include "LockOnTargetSubsystem.h"

#include "Combat/LockOn/LockOnTargetComponent.h"

void ULockOnTargetSubsystem::RegisterTarget(ULockOnTargetComponent* target)
{
	if (target == nullptr) return;

	Targets.AddUnique(target);
}

void ULockOnTargetSubsystem::UnregisterTarget(ULockOnTargetComponent* target)
{
	Targets.Remove(target);
}
