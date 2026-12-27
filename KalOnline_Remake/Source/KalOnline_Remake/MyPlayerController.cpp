#include "MyPlayerController.h"

#include "Components/CapsuleComponent.h"
#include "EnemyBaseCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "MyCharacter.h"

namespace
{
	constexpr double ClickMoveArrivalDistance = 10.0;
	constexpr float SteepestCameraPitch = -80.0f;
	constexpr float HighestCameraPitch = 80.0f;
	constexpr float ZoomDistancePerWheelStep = 100.0f;
	constexpr float MinCameraDistance = 300.0f;
	constexpr float MaxCameraDistance = 2500.0f;
}

void AMyPlayerController::BeginPlay()
{
	Super::BeginPlay();

	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (!LocalPlayer)
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (InputSubsystem && DefaultMappingContext)
	{
		InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
	}

	OnPossessedPawnChanged.AddDynamic(this, &AMyPlayerController::HandlePawnChanged);
	HandlePawnChanged(nullptr, GetPawn());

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

	if (!DefaultMappingContext || !LeftClickAction || !RightClickAction || !LookAction || !ZoomAction)
	{
		UE_LOG(LogTemp, Warning, TEXT("Assign the mapping context and all four actions in the player controller's Input defaults."));
		return;
	}

	EnhancedInput->BindAction(LeftClickAction, ETriggerEvent::Started, this, &AMyPlayerController::HandleLeftClick);
	EnhancedInput->BindAction(RightClickAction, ETriggerEvent::Started, this, &AMyPlayerController::BeginOrbit);
	EnhancedInput->BindAction(RightClickAction, ETriggerEvent::Completed, this, &AMyPlayerController::EndOrbit);
	EnhancedInput->BindAction(RightClickAction, ETriggerEvent::Canceled, this, &AMyPlayerController::EndOrbit);
	EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMyPlayerController::Look);
	EnhancedInput->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &AMyPlayerController::Zoom);
}

void AMyPlayerController::HandleLeftClick()
{
	AMyCharacter* ControlledCharacter = GetPawn<AMyCharacter>();
	FVector2D MousePosition;
	if (!ControlledCharacter || !GetMousePosition(MousePosition.X, MousePosition.Y))
	{
		return;
	}

	// Ignore our own character so we can click the ground underneath it.
	const FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(LeftClick), true, ControlledCharacter);
	FHitResult Hit;
	if (!GetHitResultAtScreenPosition(MousePosition, ECC_Visibility, TraceParams, Hit))
	{
		return;
	}

	if (AEnemyBaseCharacter* Enemy = Cast<AEnemyBaseCharacter>(Hit.GetActor()))
	{
		GroundDestination.Reset();
		StopAfterBumpAt.Reset();

		ControlledCharacter->AttackEnemy(Enemy);
		return;
	}

	if (ControlledCharacter->GetCharacterMovement()->IsWalkable(Hit))
	{
		ControlledCharacter->CancelAttack();
		StartGroundMove(Hit.ImpactPoint);
	}
}

void AMyPlayerController::StartGroundMove(const FVector& Destination)
{
	GroundDestination = Destination;
	StopAfterBumpAt.Reset();
}

void AMyPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	UpdateGroundMove(DeltaTime);
}

void AMyPlayerController::UpdateGroundMove(float DeltaTime)
{
	ACharacter* ControlledCharacter = GetCharacter();
	if (!ControlledCharacter || !GroundDestination.IsSet())
	{
		return;
	}

	// Measure horizontal distance since the character's center is above the ground.
	FVector ToDestination = GroundDestination.GetValue() - ControlledCharacter->GetActorLocation();
	ToDestination.Z = 0.0;

	UCharacterMovementComponent* Movement = ControlledCharacter->GetCharacterMovement();
	const bool bArrived = ToDestination.Size() <= ClickMoveArrivalDistance;
	const bool bFinishedPushing = StopAfterBumpAt.IsSet() && GetWorld()->GetTimeSeconds() >= StopAfterBumpAt.GetValue();
	if (bArrived || bFinishedPushing)
	{
		GroundDestination.Reset();
		StopAfterBumpAt.Reset();
		if (Movement->IsMovingOnGround())
		{
			Movement->StopMovementImmediately();
		}
		return;
	}

	if (DeltaTime > 0.0f && !IsMoveInputIgnored())
	{
		// CharacterMovement caps the speed while the remaining distance limits the final step.
		Movement->RequestDirectMove(ToDestination / DeltaTime, false);
	}
}

void AMyPlayerController::HandlePawnChanged(APawn* PreviousPawn, APawn* NewPawn)
{
	// On respawn, forget the old destination and listen only to the new character's collisions.
	GroundDestination.Reset();
	StopAfterBumpAt.Reset();

	if (ACharacter* PreviousCharacter = Cast<ACharacter>(PreviousPawn))
	{
		PreviousCharacter->GetCapsuleComponent()->OnComponentHit.RemoveDynamic(this, &AMyPlayerController::HandleCapsuleHit);
	}
	if (ACharacter* NewCharacter = Cast<ACharacter>(NewPawn))
	{
		NewCharacter->GetCapsuleComponent()->OnComponentHit.AddUniqueDynamic(this, &AMyPlayerController::HandleCapsuleHit);
	}
}

void AMyPlayerController::HandleCapsuleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
	ACharacter* ControlledCharacter = GetCharacter();
	if (!ControlledCharacter || !GroundDestination.IsSet() || StopAfterBumpAt.IsSet())
	{
		return;
	}

	if (!Hit.bBlockingHit || ControlledCharacter->GetCharacterMovement()->IsWalkable(Hit))
	{
		return;
	}

	// Start the countdown only when walking into a wall.
	const FVector MoveDirection = (GroundDestination.GetValue() - ControlledCharacter->GetActorLocation()).GetSafeNormal2D();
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
	AMyCharacter* ControlledCharacter = GetPawn<AMyCharacter>();
	if (!bIsOrbiting || !ControlledCharacter)
	{
		return;
	}

	USpringArmComponent* CameraBoom = ControlledCharacter->GetCameraBoom();
	const FVector2D MouseDelta = Value.Get<FVector2D>();
	FRotator Rotation = CameraBoom->GetRelativeRotation();
	Rotation.Yaw = FRotator::NormalizeAxis(Rotation.Yaw + MouseDelta.X * CameraSensitivity);
	Rotation.Pitch = FMath::Clamp(Rotation.Pitch + MouseDelta.Y * CameraSensitivity,
		SteepestCameraPitch, HighestCameraPitch);
	Rotation.Roll = 0.0f;
	CameraBoom->SetRelativeRotation(Rotation);
}

void AMyPlayerController::Zoom(const FInputActionValue& Value)
{
	AMyCharacter* ControlledCharacter = GetPawn<AMyCharacter>();
	if (!ControlledCharacter)
	{
		return;
	}

	USpringArmComponent* CameraBoom = ControlledCharacter->GetCameraBoom();
	const float WheelDelta = Value.Get<float>();
	CameraBoom->TargetArmLength = FMath::Clamp(CameraBoom->TargetArmLength - WheelDelta * ZoomDistancePerWheelStep,
		MinCameraDistance, MaxCameraDistance);
}
