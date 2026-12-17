#include "FighterPlayerController.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"

void AFighterPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (IsLocalPlayerController() == false)
		return;

	UEnhancedInputLocalPlayerSubsystem* inputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (inputSubsystem == nullptr)
		return;

	for (const TObjectPtr<UInputMappingContext>& mappingContext : DefaultMappingContexts)
	{
		inputSubsystem->AddMappingContext(mappingContext, 0);
	}
}
