#include "CombatFunctionLibrary.h"

#include "Core/GameTags.h"
#include "Resources/ResourceComponent.h"

void UCombatFunctionLibrary::DealDamage(AActor* damagedActor, const float damageAmount, AActor* damageSource)
{
	if (damageAmount <= 0.0f) return;

	UResourceComponent* healthComponent = UResourceComponent::FindResource(damagedActor, GameTags::Resource_Health);
	if (healthComponent == nullptr)
		return;

	healthComponent->ApplyChange(-damageAmount, damageSource);
}
