// Fill out your copyright notice in the Description page of Project Settings.


#include "EnemyBaseCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "AIController.h"
#include "Navigation/PathFollowingComponent.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"

// Sets default values
AEnemyBaseCharacter::AEnemyBaseCharacter()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AEnemyBaseCharacter::BeginPlay()
{
	Super::BeginPlay();



	PlayerCharacter = UGameplayStatics::GetPlayerPawn(this, 0);

	GetWorldTimerManager().SetTimer(DistanceTimerHandle, this, &AEnemyBaseCharacter::CheckPlayerDistance, 0.5f, true);
}

// Called every frame
void AEnemyBaseCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void AEnemyBaseCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}


void AEnemyBaseCharacter::CheckPlayerDistance()
{
	if (!PlayerCharacter.IsValid())
	{
		PlayerCharacter = UGameplayStatics::GetPlayerPawn(this, 0);
	}

	APawn* Player = PlayerCharacter.Get();

	AAIController* AIController = Cast<AAIController>(GetController());

	if (!AIController)
	{
		return;
	}

	if (!Player)
	{
		AIController->StopMovement();
		return;
	}

	const float Distance = GetDistanceTo(Player);
	//UE_LOG(LogTemp, Warning, TEXT("%s | Distance to player: %.2f cm"), *GetName(), Distance);

	if (Distance <= AggroRange)
	{
		CurrentState = EEnemyState::Chasing;
		if (AIController->GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			AIController->MoveToActor(Player, AttackRange);
		}
	}

	else if (Distance >= LoseAggroRange) {
		AIController->StopMovement();
		CurrentState = EEnemyState::Idle;
	}

}