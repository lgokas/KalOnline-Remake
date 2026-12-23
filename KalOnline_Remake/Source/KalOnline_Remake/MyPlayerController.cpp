#include "MyPlayerController.h"

#include "Components/CapsuleComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "MyCharacter.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr double ClickMoveArrivalDistance = 10.0;
}

AMyPlayerController::AMyPlayerController()
{
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> Mapping(TEXT("/Game/Input/IMC_Default.IMC_Default"));
	static ConstructorHelpers::FObjectFinder<UInputAction> LeftClick(TEXT("/Game/Input/Actions/IA_LeftClick.IA_LeftClick"));
	static ConstructorHelpers::FObjectFinder<UInputAction> RightClick(TEXT("/Game/Input/Actions/IA_RightClick.IA_RightClick"));
	static ConstructorHelpers::FObjectFinder<UInputAction> LookInput(TEXT("/Game/Input/Actions/IA_Look.IA_Look"));
	static ConstructorHelpers::FObjectFinder<UInputAction> ZoomInput(TEXT("/Game/Input/Actions/IA_Zoom.IA_Zoom"));

	DefaultMappingContext = Mapping.Object;
	LeftClickAction = LeftClick.Object;
	RightClickAction = RightClick.Object;
	LookAction = LookInput.Object;
	ZoomAction = ZoomInput.Object;
}

void AMyPlayerController::BeginPlay()
{
	Super::BeginPlay();

	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (!LocalPlayer)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
	{
		InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
	}

	OnPossessedPawnChanged.AddDynamic(this, &AMyPlayerController::HandlePossessedPawnChanged);
	HandlePossessedPawnChanged(nullptr, GetPawn());

	bShowMouseCursor = true;
	// GameAndUI captures on either mouse button, so left presses reach Enhanced Input as well.
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockOnCapture);
	SetInputMode(InputMode);
}

void AMyPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
	if (!ensure(EnhancedInput))
	{
		return;
	}

	EnhancedInput->BindAction(LeftClickAction, ETriggerEvent::Started, this, &AMyPlayerController::MoveToCursor);
	EnhancedInput->BindAction(RightClickAction, ETriggerEvent::Started, this, &AMyPlayerController::BeginOrbit);
	EnhancedInput->BindAction(RightClickAction, ETriggerEvent::Completed, this, &AMyPlayerController::EndOrbit);
	EnhancedInput->BindAction(RightClickAction, ETriggerEvent::Canceled, this, &AMyPlayerController::EndOrbit);
	EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMyPlayerController::Look);
	EnhancedInput->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &AMyPlayerController::Zoom);
}

void AMyPlayerController::MoveToCursor()
{
	const ACharacter* ControlledCharacter = GetCharacter();
	FVector RayOrigin;
	FVector RayDirection;
	if (!ControlledCharacter || !DeprojectMousePositionToWorld(RayOrigin, RayDirection))
	{
		return;
	}

	FHitResult Hit;
	const FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(ClickToMove), true, ControlledCharacter);
	if (!GetWorld()->LineTraceSingleByChannel(Hit, RayOrigin, RayOrigin + RayDirection * HitResultTraceDistance,
		ECC_Visibility, TraceParams))
	{
		return;
	}

	ClickMoveDestination = Hit.ImpactPoint;
	StopAfterBumpAt.Reset();
}

void AMyPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	ACharacter* ControlledCharacter = GetCharacter();
	if (!ControlledCharacter || !ClickMoveDestination.IsSet())
	{
		return;
	}

	FVector ToDestination = ClickMoveDestination.GetValue() - ControlledCharacter->GetActorLocation();
	ToDestination.Z = 0.0;
	const double Distance = ToDestination.Size();
	UCharacterMovementComponent* Movement = ControlledCharacter->GetCharacterMovement();
	const bool bBumpDurationElapsed = StopAfterBumpAt.IsSet() && GetWorld()->GetTimeSeconds() >= StopAfterBumpAt.GetValue();
	if (Distance <= ClickMoveArrivalDistance || bBumpDurationElapsed)
	{
		ClickMoveDestination.Reset();
		StopAfterBumpAt.Reset();

		if (Movement->IsMovingOnGround())
		{
			Movement->StopMovementImmediately();
		}
		return;
	}

	if (DeltaTime > 0.0f && !IsMoveInputIgnored())
	{
		// The movement component caps the speed while the remaining distance limits the final step.
		Movement->RequestDirectMove(ToDestination / DeltaTime, false);
	}
}

void AMyPlayerController::HandlePossessedPawnChanged(APawn* PreviousPawn, APawn* NewPawn)
{
	ClickMoveDestination.Reset();
	StopAfterBumpAt.Reset();

	if (ACharacter* OldCharacter = Cast<ACharacter>(PreviousPawn))
	{
		OldCharacter->GetCapsuleComponent()->OnComponentHit.RemoveDynamic(this, &AMyPlayerController::HandleCapsuleHit);
	}
	if (ACharacter* NewCharacter = Cast<ACharacter>(NewPawn))
	{
		NewCharacter->GetCapsuleComponent()->OnComponentHit.AddUniqueDynamic(this, &AMyPlayerController::HandleCapsuleHit);
	}
}

void AMyPlayerController::HandleCapsuleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
	const ACharacter* ControlledCharacter = GetCharacter();
	if (!ControlledCharacter || HitComponent != ControlledCharacter->GetCapsuleComponent() ||
		!ClickMoveDestination.IsSet() || StopAfterBumpAt.IsSet() ||
		!Hit.bBlockingHit || ControlledCharacter->GetCharacterMovement()->IsWalkable(Hit))
	{
		return;
	}

	const FVector MoveDirection = (ClickMoveDestination.GetValue() - ControlledCharacter->GetActorLocation()).GetSafeNormal2D();
	if (FVector::DotProduct(MoveDirection, Hit.ImpactNormal) < -KINDA_SMALL_NUMBER)
	{
		StopAfterBumpAt = GetWorld()->GetTimeSeconds() + BumpPushDuration;
	}
}

void AMyPlayerController::BeginOrbit()
{
	bIsOrbiting = true;
}

void AMyPlayerController::EndOrbit()
{
	bIsOrbiting = false;
}

void AMyPlayerController::Look(const FInputActionValue& Value)
{
	if (AMyCharacter* BoxCharacter = Cast<AMyCharacter>(GetPawn()); bIsOrbiting && BoxCharacter)
	{
		BoxCharacter->OrbitCamera(Value.Get<FVector2D>());
	}
}

void AMyPlayerController::Zoom(const FInputActionValue& Value)
{
	if (AMyCharacter* BoxCharacter = Cast<AMyCharacter>(GetPawn()))
	{
		BoxCharacter->ZoomCamera(Value.Get<float>());
	}
}
