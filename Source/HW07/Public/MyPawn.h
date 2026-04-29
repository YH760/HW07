// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "MyPawn.generated.h"

class UBoxComponent;
class USpringArmComponent;
class UCameraComponent;
class UFloatingPawnMovement;
struct FInputActionValue;

UCLASS()
class HW07_API AMyPawn : public APawn
{
	GENERATED_BODY()

public:
	// Sets default values for this pawn's properties
	AMyPawn();

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Move")
	float CurrentMoveSpeed;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Move")
	float LookSpeed;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Camera")
	float ZoomStep;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Camera")
	float MinZoomLength;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Camera")
	float MaxZoomLength;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float FlightMaxSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float GroundMaxSpeed;


	// Z축 속도 변수 선언
	float VerticalVelocity;
	// 중력 가속도 변수 선언
	float GravityZ;
	// 상하강 입력
	float MoveInputZ;
	// 지면 충돌 결과 저장 변수 선언
	bool bIsGrounded;
	float GroundCheckDistance;
	float GroundSweepRadius;

	// 비행 on/off 스위치
	bool bIsFlightMode;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* BoxCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USkeletalMeshComponent* SkeletalMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* StaticMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	USpringArmComponent* ArmComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	UCameraComponent* CameraComp;

	

	// UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	// UFloatingPawnMovement* MovementComp;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION()
	void CheckGround();

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION()
	void Move(const FInputActionValue& value);

	UFUNCTION()
	void Look(const FInputActionValue& value);

	UFUNCTION()
	void MoveVertical(const FInputActionValue& value);

	UFUNCTION()
	void StopVertical(const FInputActionValue& value);

	UFUNCTION()
	void Zoom(const FInputActionValue& value);

	UFUNCTION()
	void FlightToggle(const FInputActionValue& value);
};
