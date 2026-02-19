// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "Blueprint/UserWidget.h"
#include "CosmoBocciaCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class ACosmoBocciaCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;
	
protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

	//---追加変数
	//ボール
	UPROPERTY(VisibleAnywhere, Category="Ball")
	TSubclassOf<class ABallActor> CurrentBall;

	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* ThrowAction;

	//UPROPERTY(EditAnywhere, Category="Team")
	//FGameplayTag Team;

	//---追加変数
	
	//---ボール投げパワーチャージ変数
	//最大のパワー
	UPROPERTY(EditAnywhere, Category="Throw")
	float MinThrowPower = 100.f;
	UPROPERTY(EditAnywhere, Category="Throw")
	float MaxThrowPower = 2000.f;
	
	
	//チャージスピード
	UPROPERTY(EditAnywhere, Category="Throw")
	float ThrowChargeSpeed = 1000.f;

	//現在のパワー
	float CurrentThrowPower = 0.f;
	//チャージ中？
	bool IsCharging = false;
	//チャージ方向（増やす・減る）
	bool IsChargingUp = true;
	//チャージのパーセンテージ
	float ChargePercentage = 0.01f;

	//---ボール投げパワーチャージ変数



	FTimerHandle ResetTimer;
	float ResetTime = 0.1f;

	//---追加関数
	//ボールを投げる
	void ThrowBall();

	//プレイヤーを再生成
	void RecreateSelf();

	//チャージ開始
	void StartThrowCharge();

	//チャージ完了
	void ReleaseThrow();

//UI
protected:
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> ChargeBarWidgetClass;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> GameUIWidgetClass;

	UPROPERTY()
	UUserWidget* ChargeBarWidgetInstance;

	UPROPERTY()
	UUserWidget* GameUIWidgetInstance;


public:

	/** Constructor */
	ACosmoBocciaCharacter();	

	//プレイヤーの持ってるボール
	UPROPERTY(EditAnywhere, Category = "Ball")
	TArray<TSubclassOf<class ABallActor>> Balls;

	//ターンの切り替え
	void SwitchTurn(FName _whosTurn);

	//プレイヤーリセット
	void ResetPlayer();

	//現在のパワーをゲット
	UFUNCTION(BlueprintCallable, Category = "UI")
	float GetPowerPercentage() const
	{
		return ChargePercentage;
	}


protected:

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	virtual void Tick(float DeltaTime) override;

	virtual void BeginPlay() override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
};

