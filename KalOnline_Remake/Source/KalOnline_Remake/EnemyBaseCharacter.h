// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "EnemyBaseCharacter.generated.h"

UENUM(BlueprintType)
enum class EEnemyState : uint8
{
	Idle,
	Chasing,
	Attacking,
	Returning,
	Dead
};

UCLASS()
class KALONLINE_REMAKE_API AEnemyBaseCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AEnemyBaseCharacter();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Aggro")
	float AggroRange = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Aggro")
	float LoseAggroRange = 700.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Range")
	float AttackRange = 50.0f;

private:

	TWeakObjectPtr<APawn> PlayerCharacter;

	FTimerHandle DistanceTimerHandle;

	void CheckPlayerDistance();

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleInstanceOnly, Category = "Enemy|State")
	EEnemyState CurrentState = EEnemyState::Idle;
};
