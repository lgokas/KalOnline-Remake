#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Optional.h"
#include "MyPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class UPrimitiveComponent;
struct FInputActionValue;

UCLASS()
class KALONLINE_REMAKE_API AMyPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

private:
	void HandleLeftClick();
	void StartGroundMove(const FVector& Destination);
	void UpdateGroundMove(float DeltaTime);

	UFUNCTION()
	void HandlePawnChanged(APawn* PreviousPawn, APawn* NewPawn);

	UFUNCTION()
	void HandleCapsuleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);

	void BeginOrbit();
	void EndOrbit();
	void Look(const FInputActionValue& Value);
	void Zoom(const FInputActionValue& Value);

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LeftClickAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> RightClickAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ZoomAction;

	UPROPERTY(EditDefaultsOnly, Category = "Click To Move", meta = (ClampMin = "0.0", Units = "s"))
	float BumpPushDuration = 0.25f;

	TOptional<FVector> GroundDestination;
	TOptional<double> StopAfterBumpAt;

	UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "0.0"))
	float CameraSensitivity = 5.0f;

	bool bIsOrbiting = false;
};
