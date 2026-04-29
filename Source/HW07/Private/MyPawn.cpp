// Fill out your copyright notice in the Description page of Project Settings.


#include "MyPawn.h"
#include "Components/BoxComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/SceneComponent.h"
#include "EnhancedInputComponent.h"
#include "MyPlayerController.h"
#include "GameFramework/FloatingPawnMovement.h"


// Sets default values
AMyPawn::AMyPawn()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	BoxCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxCollosoppn"));
	RootComponent = BoxCollision;
	BoxCollision->SetSimulatePhysics(false);
	// 충돌 설정
	BoxCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	BoxCollision->SetCollisionObjectType(ECC_Pawn);
	BoxCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	BoxCollision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);

	SkeletalMeshComp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMesh"));
	SkeletalMeshComp->SetupAttachment(RootComponent);
	SkeletalMeshComp->SetSimulatePhysics(false);

	StaticMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	StaticMeshComp->SetupAttachment(RootComponent);
	StaticMeshComp->SetSimulatePhysics(false);

	ArmComp = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	ArmComp->SetupAttachment(RootComponent);
	ArmComp->TargetArmLength = 300.0f;
	ArmComp->bUsePawnControlRotation = false;

	CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	CameraComp->SetupAttachment(ArmComp, USpringArmComponent::SocketName);
	CameraComp->bUsePawnControlRotation = false;

	LookSpeed = 60.0f;
	ZoomStep = 50.0f;
	MinZoomLength = 200.0f;
	MaxZoomLength = 600.0f;
	MoveInputZ = 0.0f;
	bIsGrounded = false;
	// 센서 아래 세로 길이
	GroundCheckDistance = 2.0f;
	// 센서 원 크기
	GroundSweepRadius = 2.0f;

	bIsFlightMode = false;

	GroundMaxSpeed = 600.0f;
	FlightMaxSpeed = 300.0f;
	CurrentMoveSpeed = 0.0f; // 정지 상태에서 시작
}

void AMyPawn::BeginPlay()
{
	Super::BeginPlay();
	
	VerticalVelocity = 0.0f;
}

void AMyPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	CheckGround();

	CurrentMoveSpeed = bIsFlightMode ? FlightMaxSpeed : GroundMaxSpeed;
	if (bIsFlightMode)
	{
		const float SpeedMultiplier = 0.7f;

		if (FMath::IsNearlyZero(MoveInputZ))
		{
			VerticalVelocity = 0.0f;
		}
		else
		{
			VerticalVelocity = MoveInputZ * CurrentMoveSpeed * SpeedMultiplier;
		}

	}
	else
	{
		if (bIsGrounded)
		{
			VerticalVelocity = 0.0f;
		}
		else
		{
			// 비비행 모드 + 공중
			float GravityAcceleration = -980.0f;
			VerticalVelocity += GravityAcceleration * DeltaTime;
		}
	}
	
	// 지상 모드
	if (bIsGrounded && VerticalVelocity < 0.0f)
	{
		VerticalVelocity = 0.0f;
	}

	FVector DeltaMove = FVector::ZeroVector;
	
	// 속도 -> 거리
	DeltaMove.Z = VerticalVelocity * DeltaTime;
	AddActorWorldOffset(DeltaMove, true);
}

void AMyPawn::CheckGround()
{
	FHitResult Hit;

	FVector BoxLocation = BoxCollision->GetComponentLocation();
	FVector BoxExtent = BoxCollision->GetScaledBoxExtent();

	FVector Start = BoxLocation - FVector(0.f, 0.f, BoxExtent.Z);
	FVector End = Start - FVector(0.0f, 0.0f, GroundCheckDistance);

	FCollisionShape SweepShape = FCollisionShape::MakeSphere(GroundSweepRadius);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	
	// SweepTrace 호출 위치
	bool bHit = false;
	
	bHit = GetWorld()->SweepSingleByChannel(
		Hit,
		Start,
		End,
		FQuat::Identity,
		ECC_WorldStatic,
		SweepShape,
		Params
	);
	
	// 지면 판정 결과 저장
	bIsGrounded = bHit;
}

void AMyPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (AMyPlayerController* PlayerController = Cast<AMyPlayerController>(GetController()))
		{
			// Player Controller에 MoveAction이 있는 지 확인
			if (PlayerController->MoveAction)
			{
				// EnhancedInputComponent에 어떤 액션과 함수를 바인딩 할 지 정함
				EnhancedInput->BindAction(
					// 어떤 입력 액션을 바인딩 할 지 지정
					PlayerController->MoveAction,
					// 입력동안 계속
					ETriggerEvent::Triggered,
					// 함수를 가진 대상 객체
					this,
					// 입력이 들어왔을 때 실행 할 함수 주소
					&AMyPawn::Move
				);
			}

			if (PlayerController->LookAction)
			{
				EnhancedInput->BindAction(
					PlayerController->LookAction,
					ETriggerEvent::Triggered,
					this,
					&AMyPawn::Look
				);
			}

			// 상하 이동
			if (PlayerController->MoveVerticalAction)
			{
				EnhancedInput->BindAction(
					PlayerController->MoveVerticalAction,
					ETriggerEvent::Triggered,
					this,
					&AMyPawn::MoveVertical
				);

				EnhancedInput->BindAction(
					PlayerController->MoveVerticalAction,
					ETriggerEvent::Completed,
					this,
					&AMyPawn::StopVertical
				);

				EnhancedInput->BindAction(
					PlayerController->MoveVerticalAction,
					ETriggerEvent::Canceled,
					this,
					&AMyPawn::StopVertical
				);
			}

			// zoomin, zoomout
			if (PlayerController->ZoomAction)
			{
				EnhancedInput->BindAction(
					PlayerController->ZoomAction,
					ETriggerEvent::Triggered,
					this,
					&AMyPawn::Zoom
				);
			}

			if (PlayerController->FlightToggleAction)
			{
				UE_LOG(LogTemp, Warning, TEXT("FlightToggleAction Exists"));
				EnhancedInput->BindAction(
					PlayerController->FlightToggleAction,
					ETriggerEvent::Started,
					this,
					&AMyPawn::FlightToggle
				);
			}
		}
	}

}

void AMyPawn::Move(const FInputActionValue& value)
{
	const float DeltaTime = GetWorld()->GetDeltaSeconds();

	const FVector2D MoveInput = value.Get<FVector2D>();
	
	const float SpeedMultiplier = bIsFlightMode ? 0.7f : 1.0f;

	// 로컬 기준 이동
	if (!FMath::IsNearlyZero(MoveInput.X))
	{
		FVector MoveDelta(MoveInput.X * CurrentMoveSpeed * SpeedMultiplier * DeltaTime, 0.0f, 0.0f);
		AddActorLocalOffset(MoveDelta, true);
	}

	if (!FMath::IsNearlyZero(MoveInput.Y))
	{
		FVector MoveDelta(0.0f, MoveInput.Y * CurrentMoveSpeed * SpeedMultiplier * DeltaTime, 0.0f);
		AddActorLocalOffset(MoveDelta, true);
	}
}

void AMyPawn::Look(const FInputActionValue& value)
{
	const float DeltaTime = GetWorld()->GetDeltaSeconds();

	FVector2D LookInput = value.Get<FVector2D>();

	FRotator YawDelta = FRotator(0.0f, LookInput.X * DeltaTime * LookSpeed, 0.0f);
	FRotator PitchDelta = FRotator(LookInput.Y * DeltaTime * LookSpeed, 0.0f, 0.0f);

	AddActorLocalRotation(YawDelta, true);
	ArmComp->AddLocalRotation(PitchDelta);
}

void AMyPawn::MoveVertical(const FInputActionValue& value)
{
	const float DeltaTime = GetWorld()->GetDeltaSeconds();

	// 입력 값
	MoveInputZ = value.Get<float>();
}

void AMyPawn::StopVertical(const FInputActionValue& Value)
{
	MoveInputZ = 0.f;
}

void AMyPawn::Zoom(const FInputActionValue& value)
{
	// 유효성 검사
	if (!ArmComp) return;
	if (MinZoomLength > MaxZoomLength) return;

	const float ZoomInput = value.Get<float>();

	const float CurrentArmLength = ArmComp->TargetArmLength;

	if (!FMath::IsNearlyZero(ZoomInput))
	{
		float TargetArmLength = CurrentArmLength + ZoomInput * ZoomStep;
		TargetArmLength = FMath::Clamp(TargetArmLength, MinZoomLength, MaxZoomLength);
		ArmComp->TargetArmLength = TargetArmLength;
	}
}

void AMyPawn::FlightToggle(const FInputActionValue& value)
{
	UE_LOG(LogTemp, Warning, TEXT("FlightToggle Called"));
	bIsFlightMode = !bIsFlightMode;
}

