// Fill out your copyright notice in the Description page of Project Settings.


#include "Samurai.h"
#include "GameFramework/CharacterMovementComponent.h"

ASamurai::ASamurai()
{
	PrimaryActorTick.bCanEverTick = true;
	UE_LOG(LogTemp, Display, TEXT("Samurai was spawned"));

}

//void ASamurai::BeginPlay()
//{
//	Super::BeginPlay();
//
//}

void ASamurai::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateAttackMovement(DeltaTime);

}

void ASamurai::UpdateAttackMovement(float DeltaTime)
{
	if (!IsValid(CurrentTarget))
	{
		CurrentTarget = nullptr;
		return;
	}

	if (DeltaTime <= 0.0f)
	{
		return;
	}

	float Distance = GetHorizontalDistanceTo(CurrentTarget);

	UCharacterMovementComponent* Movement = GetCharacterMovement();

	if (Distance <= AttackRange)
	{
		if (CurrentPlayerState != ESamuraiState::AutoAttacking)
		{
			Movement->StopMovementImmediately();
			CurrentPlayerState = ESamuraiState::AutoAttacking;
		}

		const double CurrentTime = GetWorld()->GetTimeSeconds();

		if (CurrentTime >= NextAttackTime && AttackSpeed > 0.0f)
		{
			NextAttackTime = CurrentTime + AttackSpeed;

			AutoAttack();
		}

		return;
	}

	CurrentPlayerState = ESamuraiState::Chasing;

	FVector Direction = (CurrentTarget->GetActorLocation()
		- GetActorLocation()).GetSafeNormal2D();

	float RemainingDistance = Distance - AttackRange;

	float DesiredSpeed = FMath::Min(
		Movement->MaxWalkSpeed,
		RemainingDistance / DeltaTime
	);

	Movement->RequestDirectMove(Direction * DesiredSpeed, false);
}

void ASamurai::AttackEnemy(AEnemyBaseCharacter* Enemy)
{
	if (!IsValid(Enemy)) {
		return;
	}

	if (CurrentTarget == Enemy)
	{
		return;
	}

	CurrentTarget = Enemy;

	CurrentPlayerState = ESamuraiState::Chasing;
}

void ASamurai::CancelAttack()
{
	CurrentTarget = nullptr;
	CurrentPlayerState = ESamuraiState::Idle;
}

void ASamurai::AutoAttack()
{

	if (!IsValid(CurrentTarget))
	{
		return;
	}

	UE_LOG(LogTemp, Display, TEXT("Auto Attacking"));
}