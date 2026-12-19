#include "FighterCharacter.h"

#include "AbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "MotionWarpingComponent.h"
#include "Characters/Player/FighterMovementComponent.h"
#include "Characters/Player/FighterSpringArmComponent.h"
#include "Combat/Abilities/FighterGameplayAbility.h"
#include "Combat/FighterCombatComponent.h"
#include "Combat/LockOn/LockOnComponent.h"
#include "Combat/LockOn/LockOnMarkerComponent.h"
#include "Combat/LockOn/LockOnTargetComponent.h"
#include "Core/FighterPlayerState.h"
#include "Core/GameTags.h"
#include "Resources/ResourceComponent.h"

AFighterCharacter::AFighterCharacter(const FObjectInitializer& objectInitializer)
	: Super(objectInitializer.SetDefaultSubobjectClass<UFighterMovementComponent>(CharacterMovementComponentName))
{
	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* characterMovement = GetCharacterMovement();
	characterMovement->bOrientRotationToMovement = true;
	characterMovement->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	characterMovement->JumpZVelocity = 500.0f;
	characterMovement->AirControl = 0.35f;
	characterMovement->MinAnalogWalkSpeed = 20.0f;
	characterMovement->BrakingDecelerationWalking = 2000.0f;
	characterMovement->BrakingDecelerationFalling = 1500.0f;

	CameraBoom = CreateDefaultSubobject<UFighterSpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	HealthComponent = CreateDefaultSubobject<UResourceComponent>(TEXT("HealthComponent"));
	HealthComponent->SetResourceTag(GameTags::Resource_Health);

	LockOnComponent = CreateDefaultSubobject<ULockOnComponent>(TEXT("LockOnComponent"));

	LockOnTargetComponent = CreateDefaultSubobject<ULockOnTargetComponent>(TEXT("LockOnTargetComponent"));
	LockOnTargetComponent->SetupAttachment(RootComponent);
	LockOnTargetComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 40.0f));

	LockOnMarkerComponent = CreateDefaultSubobject<ULockOnMarkerComponent>(TEXT("LockOnMarkerComponent"));

	CombatComponent = CreateDefaultSubobject<UFighterCombatComponent>(TEXT("CombatComponent"));

	MotionWarpingComponent = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarpingComponent"));
}

UAbilitySystemComponent* AFighterCharacter::GetAbilitySystemComponent() const
{
	const AFighterPlayerState* fighterPlayerState = GetPlayerState<AFighterPlayerState>();
	if (fighterPlayerState == nullptr)
		return nullptr;

	return fighterPlayerState->GetAbilitySystemComponent();
}

void AFighterCharacter::MoveRelativeToCamera(const FVector2D& moveInput)
{
	if (Controller == nullptr) return;

	const FRotator yawRotation = FRotator(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	const FVector forwardDirection = FRotationMatrix(yawRotation).GetUnitAxis(EAxis::X);
	const FVector rightDirection = FRotationMatrix(yawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(forwardDirection, moveInput.Y);
	AddMovementInput(rightDirection, moveInput.X);
}

void AFighterCharacter::StartRunning() const
{
	UFighterMovementComponent* fighterMovement = GetFighterMovement();
	if (fighterMovement == nullptr)
		return;

	fighterMovement->SetWantsToRun(true);
}

void AFighterCharacter::StopRunning() const
{
	UFighterMovementComponent* fighterMovement = GetFighterMovement();
	if (fighterMovement == nullptr)
		return;

	fighterMovement->SetWantsToRun(false);
}

UFighterMovementComponent* AFighterCharacter::GetFighterMovement() const
{
	return Cast<UFighterMovementComponent>(GetCharacterMovement());
}

void AFighterCharacter::RotateCamera(const FVector2D& lookInput)
{
	if (LockOnComponent->IsLockedOn()) return;

	if (lookInput.IsNearlyZero() == false)
	{
		CameraBoom->NotifyCameraInput();
	}

	AddControllerYawInput(lookInput.X);
	AddControllerPitchInput(lookInput.Y);
}

UResourceComponent* AFighterCharacter::GetResource(const EFighterResource resource) const
{
	switch (resource)
	{
		case EFighterResource::Health:
			return HealthComponent;
	}

	return nullptr;
}

void AFighterCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	LockOnComponent->GetOnTargetChanged().AddDynamic(this, &AFighterCharacter::HandleLockOnTargetChanged);
}

void AFighterCharacter::PossessedBy(AController* newController)
{
	Super::PossessedBy(newController);

	InitializeAbilitySystem();
	GrantDefaultAbilities();
}

void AFighterCharacter::UnPossessed()
{
	ClearGrantedAbilities();

	Super::UnPossessed();
}

void AFighterCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	InitializeAbilitySystem();
}

void AFighterCharacter::InitializeAbilitySystem()
{
	AFighterPlayerState* fighterPlayerState = GetPlayerState<AFighterPlayerState>();
	if (fighterPlayerState == nullptr)
		return;

	UAbilitySystemComponent* abilitySystemComponent = fighterPlayerState->GetAbilitySystemComponent();
	abilitySystemComponent->InitAbilityActorInfo(fighterPlayerState, this);
}

// ReSharper disable once CppMemberFunctionMayBeConst // UE events require non-const functions
void AFighterCharacter::HandleLockOnTargetChanged(ULockOnTargetComponent* newTarget)
{
	UFighterMovementComponent* fighterMovement = GetFighterMovement();
	if (fighterMovement != nullptr)
	{
		fighterMovement->SetWantsToStrafe(newTarget != nullptr);
	}

	if (IsLocallyControlled() == false)
		return;

	CameraBoom->SetAutoRotateBlocked(newTarget != nullptr);
	LockOnMarkerComponent->ShowOnTarget(newTarget);
}

bool AFighterCharacter::ActivateAbilityByTag(const FGameplayTag abilityTag) const
{
	UAbilitySystemComponent* abilitySystemComponent = GetAbilitySystemComponent();
	if (abilitySystemComponent == nullptr)
		return false;

	return abilitySystemComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(abilityTag));
}

void AFighterCharacter::PlayMeleeHitFeedback(AActor* hitActor, const FVector& hitLocation)
{
	OnMeleeHitLanded(hitActor, hitLocation);
}

void AFighterCharacter::MulticastMeleeHitFeedback_Implementation(AActor* hitActor, const FVector_NetQuantize& hitLocation)
{
	if (IsLocallyControlled()) return;

	PlayMeleeHitFeedback(hitActor, hitLocation);
}

void AFighterCharacter::GrantDefaultAbilities()
{
	UAbilitySystemComponent* abilitySystemComponent = GetAbilitySystemComponent();
	if (abilitySystemComponent == nullptr || HasAuthority() == false)
		return;

	ClearGrantedAbilities();

	for (const TSubclassOf<UFighterGameplayAbility>& abilityClass : DefaultAbilities)
	{
		if (abilityClass == nullptr)
			continue;

		GrantedAbilityHandles.Add(abilitySystemComponent->GiveAbility(FGameplayAbilitySpec(abilityClass, 1, INDEX_NONE, this)));
	}
}

void AFighterCharacter::ClearGrantedAbilities()
{
	UAbilitySystemComponent* abilitySystemComponent = GetAbilitySystemComponent();
	if (abilitySystemComponent != nullptr && HasAuthority())
	{
		for (const FGameplayAbilitySpecHandle& abilityHandle : GrantedAbilityHandles)
		{
			abilitySystemComponent->ClearAbility(abilityHandle);
		}
	}

	GrantedAbilityHandles.Reset();
}
