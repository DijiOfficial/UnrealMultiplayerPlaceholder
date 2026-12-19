#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace GameTags
{
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Resource_Health);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Attacking);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Attack_Light);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Attack_Heavy);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Attack);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Attack_Light);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Attack_Heavy);
}
