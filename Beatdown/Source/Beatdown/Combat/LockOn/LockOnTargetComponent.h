#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "LockOnTargetComponent.generated.h"

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class ULockOnTargetComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category="Combat|Lock On")
	bool IsTargetable() const { return bIsTargetable; }

	UFUNCTION(BlueprintCallable, Category="Combat|Lock On")
	void SetTargetable(const bool isTargetable) { bIsTargetable = isTargetable; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type endPlayReason) override;

private:
	UPROPERTY(EditAnywhere, Category="Combat|Lock On")
	bool bIsTargetable = true;
};
