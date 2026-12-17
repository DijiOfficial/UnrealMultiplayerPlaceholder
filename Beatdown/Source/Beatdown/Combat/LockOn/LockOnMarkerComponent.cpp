#include "LockOnMarkerComponent.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Combat/LockOn/LockOnTargetComponent.h"

void ULockOnMarkerComponent::ShowOnTarget(ULockOnTargetComponent* target)
{
	Hide();

	if (target == nullptr || MarkerSystem == nullptr)
		return;

	MarkerEffect = UNiagaraFunctionLibrary::SpawnSystemAttached(MarkerSystem, target, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTarget, false, true, ENCPoolMethod::None);
}

void ULockOnMarkerComponent::Hide()
{
	if (IsValid(MarkerEffect))
	{
		MarkerEffect->DestroyComponent();
	}

	MarkerEffect = nullptr;
}

void ULockOnMarkerComponent::EndPlay(const EEndPlayReason::Type endPlayReason)
{
	Hide();

	Super::EndPlay(endPlayReason);
}
