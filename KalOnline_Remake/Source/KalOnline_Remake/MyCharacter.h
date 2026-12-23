#pragma once

#include "CoreMinimal.h"

#include "EnemyBaseCharacter.h"

#include "GameFramework/Character.h"
#include "MyCharacter.generated.h"


class UCameraComponent;
class USpringArmComponent;

UCLASS()
class KALONLINE_REMAKE_API AMyCharacter : public ACharacter
{
	GENERATED_BODY()

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	AMyCharacter();

	void OrbitCamera(const FVector2D& MouseDelta);
	void ZoomCamera(float WheelDelta);

private:
	UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "0.0"))
	float CameraSensitivity = 5.0f;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

};
