#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "LockOnTargetSubsystem.generated.h"

class ULockOnTargetComponent;

UCLASS()
class ULockOnTargetSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void RegisterTarget(ULockOnTargetComponent* target);
	void UnregisterTarget(ULockOnTargetComponent* target);

	const TArray<TObjectPtr<ULockOnTargetComponent>>& GetTargets() const { return Targets; }

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<ULockOnTargetComponent>> Targets;
};
