// Copyright Epic Games, Inc. All Rights Reserved.

#include "CosmoBocciaCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "CosmoBoccia.h"
#include "BallActor.h"
#include "BocciaState.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/UserWidget.h"

ACosmoBocciaCharacter::ACosmoBocciaCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)

	////追加
	//this->Tags.Add(Team);
}

void ACosmoBocciaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ACosmoBocciaCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ACosmoBocciaCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ACosmoBocciaCharacter::Look);

		//ボールなげ
		//EnhancedInputComponent->BindAction(ThrowAction, ETriggerEvent::Triggered, this, &ACosmoBocciaCharacter::ThrowBall);
		EnhancedInputComponent->BindAction(ThrowAction, ETriggerEvent::Started, this, &ACosmoBocciaCharacter::StartThrowCharge);
		EnhancedInputComponent->BindAction(ThrowAction, ETriggerEvent::Completed, this, &ACosmoBocciaCharacter::ReleaseThrow);
		EnhancedInputComponent->BindAction(ThrowAction, ETriggerEvent::Canceled, this, &ACosmoBocciaCharacter::ReleaseThrow);
	}
	else
	{
		UE_LOG(LogCosmoBoccia, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void ACosmoBocciaCharacter::Tick(float deltaTime) {
	Super::Tick(deltaTime);

	ABocciaState* GS = GetWorld()->GetGameState<ABocciaState>();
	//ボールをチャージ
	if (IsCharging) {
		if (IsChargingUp) {
			CurrentThrowPower += ThrowChargeSpeed * deltaTime;

			if (CurrentThrowPower >= MaxThrowPower) {
				CurrentThrowPower = MaxThrowPower;
				IsChargingUp = false;
			}
		}
		else {
			CurrentThrowPower -= ThrowChargeSpeed * deltaTime;

			if (CurrentThrowPower <= MinThrowPower) {
				CurrentThrowPower = MinThrowPower;
				IsChargingUp = true;
			}
		}

		ChargePercentage = FMath::Clamp((CurrentThrowPower - MinThrowPower) / (MaxThrowPower - MinThrowPower), 0.0f, 1.0f);

		if (GEngine) {
			GEngine->AddOnScreenDebugMessage(
				12,
				10.f,
				FColor::Cyan,
				FString::Printf(TEXT("Power: %.2f"), ChargePercentage)
			);
		}
	}


	else if (!GS->IsBallMoveMentChecking()) {
		//UI
		if (ChargeBarWidgetInstance)
		{
			ChargeBarWidgetInstance->SetVisibility(ESlateVisibility::Hidden);
		}
	}


}

void ACosmoBocciaCharacter::BeginPlay() {

	Super::BeginPlay();
	ABocciaState* GS = GetWorld()->GetGameState<ABocciaState>();
	if (GS) {
		GS->Player = this;
	}

	if (Balls[0] != nullptr) {
		CurrentBall = Balls[0];
	}

	//UI
	//チャージバー
	if (ChargeBarWidgetClass){
		
		ChargeBarWidgetInstance = CreateWidget<UUserWidget>(GetWorld(), ChargeBarWidgetClass);

		if (ChargeBarWidgetInstance)
		{
			ChargeBarWidgetInstance->AddToViewport(9999);
			ChargeBarWidgetInstance->SetVisibility(ESlateVisibility::Hidden);

			//デバッグ
			if (GEngine) {
				GEngine->AddOnScreenDebugMessage(
					15,
					60.f,
					FColor::Green,
					TEXT("Added ChargeBar to Viewport")
				);
			}

		}
	}

	//ゲームUI
	if (GameUIWidgetClass) {
		GameUIWidgetInstance = CreateWidget<UUserWidget>(GetWorld(), GameUIWidgetClass);

		if (GameUIWidgetInstance)
		{
			GameUIWidgetInstance->AddToViewport(9999);

			//デバッグ
			if (GEngine) {
				GEngine->AddOnScreenDebugMessage(
					16,
					60.f,
					FColor::Green,
					TEXT("Added GameUI to Viewport")
				);
			}

		}
	}
}

void ACosmoBocciaCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void ACosmoBocciaCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void ACosmoBocciaCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void ACosmoBocciaCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void ACosmoBocciaCharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void ACosmoBocciaCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

//---ボール投げチャージ

//チャージ開始
void ACosmoBocciaCharacter::StartThrowCharge() {

	//---ボール投げ禁止状態
	if (CurrentBall == nullptr) {
		return;
	}

	ABocciaState* GS = GetWorld()->GetGameState<ABocciaState>();

	//ボールは完全静止になってない
	if (GS->IsBallMoveMentChecking()) {
		return;
	}

	//このエンドすべてのターンは終わった
	if (GS->GetCurrentTurn() >= 13) {
		return;
	}

	//ゲーム終了
	if (GS->IsGameSet()) {
		return;
	}
	//---ボール投げ禁止状態


	IsCharging = true;
	IsChargingUp = true;
	CurrentThrowPower = MinThrowPower;

	//UI
	if (ChargeBarWidgetInstance)
	{
		ChargeBarWidgetInstance->SetVisibility(ESlateVisibility::Visible);

		if (GEngine) {
			GEngine->AddOnScreenDebugMessage(
				14,
				60.f,
				FColor::Green,
				TEXT("ChargeBarVisible")
			);
		}
	}
}

//チャージ完了
void ACosmoBocciaCharacter::ReleaseThrow() {
	if (IsCharging) {
		IsCharging = false;

		ThrowBall();

		CurrentThrowPower = 0.f;

		////UI
		//if (ChargeBarWidgetInstance)
		//{
		//	ChargeBarWidgetInstance->SetVisibility(ESlateVisibility::Hidden);
		//}
	}
}

void ACosmoBocciaCharacter::ThrowBall() {
	UWorld* const World = GetWorld();
	if (World != nullptr) {
		//カメラ位置と回転を取得する。
		
		FVector spawnLocation = GetPawnViewLocation();
		FRotator spawnRotation = GetControlRotation();

		//ボール生成のルール
		FActorSpawnParameters actorSpawnParams;
		actorSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
	
		actorSpawnParams.Owner = this;

		//ボール生成
		ABallActor* newBall = World->SpawnActor<ABallActor>(CurrentBall, spawnLocation, spawnRotation, actorSpawnParams);
		if (APlayerController* PC = Cast<APlayerController>(GetController())) {
			if (APlayerCameraManager* cameraManager = PC->PlayerCameraManager)
			{
				FVector forward = cameraManager->GetCameraRotation().Vector();
				newBall->Launch(forward, CurrentThrowPower);
				
			}
		}
		//接触を無視
		//UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(GetRootComponent());
		//if (RootPrim) {
		//	RootPrim->IgnoreActorWhenMoving(newBall, true);
		//	RootPrim->MoveIgnoreActors.Add(newBall);
		//}


		//ボールをゲームステートに登録
		if (newBall) {
			ABocciaState* GS = GetWorld()->GetGameState<ABocciaState>();

			if (GS) {
				GS->RegisterBall(newBall);
				GS->BeginCheckBallMovement();
			}
		}
	}
}

//ターンの切り替え
void ACosmoBocciaCharacter::SwitchTurn(FName _whosTurn) {
	this->Tags.Empty();
	this->Tags.Add(_whosTurn);
	if (_whosTurn == FName("Red")) {
		this->CurrentBall = Balls[1];
	}
	else if(_whosTurn == FName("Blue"))
		this->CurrentBall = Balls[2];
	{
		
	}
}

//プレイヤーリセット
void ACosmoBocciaCharacter::ResetPlayer() {
	AController* controller = GetController();
	auto MyMesh = GetMesh();

	if (MyMesh) {
		MyMesh->SetHiddenInGame(true);
		MyMesh->SetCastShadow(false);
	}


	GetWorld()->GetTimerManager().SetTimer(
		ResetTimer,
		this,
		&ACosmoBocciaCharacter::RecreateSelf,
		ResetTime,
		false
	);
}



void ACosmoBocciaCharacter::RecreateSelf(){

	//新しいプレイヤーを生成
	AController* controller = GetController();

	DetachFromControllerPendingDestroy();


	//現在のプレイヤーを破壊
	this->Destroy();

	if (controller) {
		auto GameMode = GetWorld()->GetAuthGameMode();
		if (GameMode) {
			GameMode->RestartPlayer(controller);


			if (GEngine) {
				GEngine->AddOnScreenDebugMessage(
					11,
					60.f,
					FColor::Green,
					TEXT("Player Reset!")
				);
			}
		}
		else {
			if (GEngine) {
				GEngine->AddOnScreenDebugMessage(
					11,
					60.f,
					FColor::Green,
					TEXT("No GameMode found")
				);
			}
		}

	}
	else {
		if (GEngine) {
			GEngine->AddOnScreenDebugMessage(
				11,
				60.f,
				FColor::Green,
				TEXT("No Controller found")
			);
		}
	}


}
