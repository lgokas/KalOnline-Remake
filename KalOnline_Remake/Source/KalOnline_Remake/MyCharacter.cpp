#include "MyCharacter.h"

#include "Camera/CameraComponent.h"
#include "EnemyBaseCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"

AMyCharacter::AMyCharacter()
{
	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.0f, 2540.0f, 0.0f);
	Movement->MaxWalkSpeed = WalkSpeed;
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

void AMyCharacter::AttackEnemy(AEnemyBaseCharacter* Enemy)
{
}

void AMyCharacter::CancelAttack()
{
}

void AMyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (SkillAction1)
		{
			EIC->BindAction(SkillAction1, ETriggerEvent::Started, this, &AMyCharacter::UseSkill1);
		}
	}
}

void AMyCharacter::UseSkill1()
{
	UE_LOG(LogTemp, Display, TEXT("Skill 1 pressed!"));
}
