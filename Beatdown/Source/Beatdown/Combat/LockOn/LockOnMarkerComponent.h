#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LockOnMarkerComponent.generated.h"

class ULockOnTargetComponent;
class UNiagaraComponent;
class UNiagaraSystem;

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class ULockOnMarkerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void ShowOnTarget(ULockOnTargetComponent* target);
	void Hide();

protected:
	virtual void EndPlay(const EEndPlayReason::Type endPlayReason) override;

private:
	UPROPERTY(EditDefaultsOnly, Category="Combat|Lock On")
	TObjectPtr<UNiagaraSystem> MarkerSystem = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> MarkerEffect = nullptr;
};
