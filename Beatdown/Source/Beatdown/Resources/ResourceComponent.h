#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "ResourceComponent.generated.h"

UENUM(BlueprintType)
enum class EResourceAuthority : uint8
{
	Server,
	OwningClient
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnResourceChanged, float, currentValue, float, maxValue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnResourceDepleted, AActor*, source);

UCLASS(ClassGroup=(Resources), meta=(BlueprintSpawnableComponent))
class UResourceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UResourceComponent();

	virtual void InitializeComponent() override;
	virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category="Resource", meta=(DefaultToSelf="actor"))
	static UResourceComponent* FindResource(const AActor* actor, FGameplayTag resourceTag);

	UFUNCTION(BlueprintCallable, Category="Resource")
	void ApplyChange(float amount, AActor* source);

	UFUNCTION(BlueprintCallable, Category="Resource")
	void SetMaxValue(float newMaxValue);

	UFUNCTION(BlueprintPure, Category="Resource")
	float GetCurrentValue() const { return CurrentValue; }

	UFUNCTION(BlueprintPure, Category="Resource")
	float GetMaxValue() const { return MaxValue; }

	UFUNCTION(BlueprintPure, Category="Resource")
	float GetPercent() const;

	UFUNCTION(BlueprintPure, Category="Resource")
	bool HasEnough(const float amount) const { return CurrentValue >= amount; }

	UFUNCTION(BlueprintPure, Category="Resource")
	bool IsDepleted() const;

	UFUNCTION(BlueprintPure, Category="Resource")
	FGameplayTag GetResourceTag() const { return ResourceTag; }

	void SetResourceTag(const FGameplayTag newResourceTag) { ResourceTag = newResourceTag; }

protected:
	virtual void BeginPlay() override;

private:
	bool CanChangeLocally() const;
	bool ShouldForwardToOwningClient() const;
	void ChangeCurrentValue(float amount, AActor* source);
	void ChangeMaxValue(float newMaxValue);
	void UpdateRegenTick();

	UFUNCTION(Client, Reliable)
	void ClientApplyChange(float amount, AActor* source);

	UFUNCTION(Client, Reliable)
	void ClientSetMaxValue(float newMaxValue);

	UFUNCTION()
	void OnRep_CurrentValue() const;

	UFUNCTION()
	void OnRep_MaxValue() const;

	UPROPERTY(EditAnywhere, Category="Resource", meta=(Categories="Resource"))
	FGameplayTag ResourceTag;

	UPROPERTY(EditAnywhere, Category="Resource")
	EResourceAuthority Authority = EResourceAuthority::Server;

	UPROPERTY(EditAnywhere, ReplicatedUsing=OnRep_MaxValue, Category="Resource", meta=(ClampMin="0"))
	float MaxValue = 100.0f;

	UPROPERTY(ReplicatedUsing=OnRep_CurrentValue)
	float CurrentValue = 0.0f;

	UPROPERTY(EditAnywhere, Category="Resource|Regeneration", meta=(ClampMin="0"))
	float RegenPerSecond = 0.0f;

	UPROPERTY(EditAnywhere, Category="Resource|Regeneration", meta=(ClampMin="0"))
	float RegenDelay = 0.0f;

	float RegenDelayRemaining = 0.0f;

	UPROPERTY(BlueprintAssignable, Category="Resource", meta=(AllowPrivateAccess="true"))
	FOnResourceChanged OnResourceChanged;

	UPROPERTY(BlueprintAssignable, Category="Resource", meta=(AllowPrivateAccess="true"))
	FOnResourceDepleted OnDepleted;
};
