// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MyCharacter.h"
#include "EnemyBaseCharacter.h"
#include "Samurai.generated.h"

UENUM(BlueprintType)
enum class ESamuraiState : uint8 {
	Idle,
	Chasing,
	AutoAttacking
};

UCLASS()
class KALONLINE_REMAKE_API ASamurai : public AMyCharacter
{
	GENERATED_BODY()

protected:
	//virtual void BeginPlay() override;

private:
	void UpdateAttackMovement(float DeltaTime);

	void AutoAttack();

	double NextAttackTime = 0.0;

public:
	ASamurai();

	virtual void Tick(float DeltaTime) override;

	void AttackEnemy(AEnemyBaseCharacter* Enemy) override;
	void CancelAttack() override;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	AEnemyBaseCharacter* CurrentTarget = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	float AttackRange = 150.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	float AttackSpeed = 3.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Player|State")
	ESamuraiState CurrentPlayerState = ESamuraiState::Idle;
};
