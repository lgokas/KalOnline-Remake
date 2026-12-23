#include "MyCharacter.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"

namespace
{
	constexpr float SteepestCameraPitch = -80.0f;
	constexpr float HighestCameraPitch = 80.0f;
	constexpr float ZoomDistancePerWheelStep = 100.0f;
	constexpr float MinCameraDistance = 300.0f;
	constexpr float MaxCameraDistance = 2500.0f;
}

void AMyCharacter::BeginPlay()
{
	Super::BeginPlay();

}

void AMyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

AMyCharacter::AMyCharacter()
{
	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.0f, 2540.0f, 0.0f);
	Movement->MaxWalkSpeed = 700.0f;
	Movement->GetNavMovementProperties()->bUseAccelerationForPaths = false;
	Movement->bRequestedMoveUseAcceleration = false;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetRootComponent());
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->SetRelativeRotation(FRotator(-50.0f, 0.0f, 0.0f));
	CameraBoom->TargetArmLength = 744.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
}

void AMyCharacter::OrbitCamera(const FVector2D& MouseDelta)
{
	FRotator Rotation = CameraBoom->GetRelativeRotation();
	Rotation.Yaw = FRotator::NormalizeAxis(Rotation.Yaw + MouseDelta.X * CameraSensitivity);
	Rotation.Pitch = FMath::Clamp(Rotation.Pitch + MouseDelta.Y * CameraSensitivity,
		SteepestCameraPitch, HighestCameraPitch);
	Rotation.Roll = 0.0f;
	CameraBoom->SetRelativeRotation(Rotation);
}

void AMyCharacter::ZoomCamera(float WheelDelta)
{
	CameraBoom->TargetArmLength = FMath::Clamp(CameraBoom->TargetArmLength - WheelDelta * ZoomDistancePerWheelStep,
		MinCameraDistance, MaxCameraDistance);
}
