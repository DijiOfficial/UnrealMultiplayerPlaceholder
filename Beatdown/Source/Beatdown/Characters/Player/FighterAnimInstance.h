#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "FighterAnimInstance.generated.h"

class UCharacterMovementComponent;

UCLASS()
class UFighterAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

protected:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(const float deltaSeconds) override;

private:
	float CalculateDirection(const FVector& velocity) const;
	void CacheMovementComponent();

	UPROPERTY(Transient)
	TObjectPtr<UCharacterMovementComponent> MovementComponent = nullptr;

	UPROPERTY(EditDefaultsOnly, Category="Fighter|Locomotion", meta=(ClampMin="0.0", Units="cm/s"))
	float MovingSpeedThreshold = 3.0f;

	UPROPERTY(BlueprintReadOnly, Category="Fighter|Locomotion", meta=(AllowPrivateAccess="true"))
	float GroundSpeed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category="Fighter|Locomotion", meta=(AllowPrivateAccess="true"))
	float VerticalSpeed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category="Fighter|Locomotion", meta=(AllowPrivateAccess="true", Units="deg"))
	float Direction = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category="Fighter|Locomotion", meta=(AllowPrivateAccess="true"))
	bool bIsMoving = false;

	UPROPERTY(BlueprintReadOnly, Category="Fighter|Locomotion", meta=(AllowPrivateAccess="true"))
	bool bIsFalling = false;
};
