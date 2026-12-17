#include "ResourceComponent.h"

#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UResourceComponent::UResourceComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	bWantsInitializeComponent = true;
	SetIsReplicatedByDefault(true);
}

void UResourceComponent::InitializeComponent()
{
	Super::InitializeComponent();

	CurrentValue = MaxValue;
}

void UResourceComponent::TickComponent(const float deltaTime, const ELevelTick tickType, FActorComponentTickFunction* thisTickFunction)
{
	Super::TickComponent(deltaTime, tickType, thisTickFunction);

	if (RegenDelayRemaining > 0.0f)
	{
		RegenDelayRemaining = FMath::Max(RegenDelayRemaining - deltaTime, 0.0f);
		return;
	}

	ChangeCurrentValue(RegenPerSecond * deltaTime, nullptr);
}

void UResourceComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UResourceComponent, MaxValue);
	DOREPLIFETIME(UResourceComponent, CurrentValue);
}

UResourceComponent* UResourceComponent::FindResource(const AActor* actor, const FGameplayTag resourceTag)
{
	if (actor == nullptr)
		return nullptr;

	TInlineComponentArray<UResourceComponent*> resourceComponents(actor);
	for (UResourceComponent* resourceComponent : resourceComponents)
	{
		if (resourceComponent->GetResourceTag().MatchesTagExact(resourceTag))
			return resourceComponent;
	}

	return nullptr;
}

void UResourceComponent::ApplyChange(const float amount, AActor* source)
{
	if (CanChangeLocally())
		ChangeCurrentValue(amount, source);
	else if (ShouldForwardToOwningClient())
		ClientApplyChange(amount, source);
}

void UResourceComponent::SetMaxValue(const float newMaxValue)
{
	if (CanChangeLocally())
		ChangeMaxValue(newMaxValue);
	else if (ShouldForwardToOwningClient())
		ClientSetMaxValue(newMaxValue);
}

float UResourceComponent::GetPercent() const
{
	if (FMath::IsNearlyZero(MaxValue))
		return 0.0f;

	return CurrentValue / MaxValue;
}

bool UResourceComponent::IsDepleted() const
{
	return FMath::IsNearlyZero(CurrentValue);
}

void UResourceComponent::BeginPlay()
{
	Super::BeginPlay();

	UpdateRegenTick();
}

bool UResourceComponent::CanChangeLocally() const
{
	const AActor* ownerActor = GetOwner();
	if (ownerActor == nullptr)
		return false;

	if (Authority == EResourceAuthority::Server)
		return ownerActor->HasAuthority();

	return ownerActor->HasLocalNetOwner();
}

bool UResourceComponent::ShouldForwardToOwningClient() const
{
	const AActor* ownerActor = GetOwner();
	if (ownerActor == nullptr)
		return false;

	return Authority == EResourceAuthority::OwningClient && ownerActor->HasAuthority();
}

void UResourceComponent::ChangeCurrentValue(const float amount, AActor* source)
{
	const float previousValue = CurrentValue;
	CurrentValue = FMath::Clamp(CurrentValue + amount, 0.0f, MaxValue);

	if (amount < 0.0f)
		RegenDelayRemaining = RegenDelay;

	UpdateRegenTick();

	if (FMath::IsNearlyEqual(previousValue, CurrentValue))
		return;

	OnResourceChanged.Broadcast(CurrentValue, MaxValue);

	if (IsDepleted())
		OnDepleted.Broadcast(source);
}

void UResourceComponent::ChangeMaxValue(const float newMaxValue)
{
	MaxValue = FMath::Max(newMaxValue, 0.0f);
	CurrentValue = FMath::Min(CurrentValue, MaxValue);

	UpdateRegenTick();

	OnResourceChanged.Broadcast(CurrentValue, MaxValue);
}

void UResourceComponent::UpdateRegenTick()
{
	const bool bCanRegenerate = RegenPerSecond > 0.0f && CurrentValue < MaxValue && CanChangeLocally();
	SetComponentTickEnabled(bCanRegenerate);
}

void UResourceComponent::ClientApplyChange_Implementation(const float amount, AActor* source)
{
	ChangeCurrentValue(amount, source);
}

void UResourceComponent::ClientSetMaxValue_Implementation(const float newMaxValue)
{
	ChangeMaxValue(newMaxValue);
}

void UResourceComponent::OnRep_CurrentValue() const
{
	OnResourceChanged.Broadcast(CurrentValue, MaxValue);
}

void UResourceComponent::OnRep_MaxValue() const
{
	OnResourceChanged.Broadcast(CurrentValue, MaxValue);
}
