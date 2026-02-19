// Fill out your copyright notice in the Description page of Project Settings.


/*
*　ゲームのステート
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "BocciaState.generated.h"

enum PlayerTurn {
	Red,
	Blue
};

UCLASS()
class COSMOBOCCIA_API ABocciaState : public AGameStateBase
{
	GENERATED_BODY()

public:
	//ボールのリスト
	UPROPERTY(BlueprintReadOnly, Category = "Ball")
	TArray<class ABallActor*> ThrownBalls;

	UPROPERTY(BlueprintReadOnly, Category = "Player")
	class ACosmoBocciaCharacter* Player;

	UPROPERTY(BlueprintReadOnly, Category = "Court")
	class ABocciaCourt_Basic* Court;

	//ボールをリストに登録する
	void RegisterBall(ABallActor* _Ball);

	//ボールをリストから外れる
	void UnRegisterBall(ABallActor* _Ball);

	//ボールを投げた後、ボールの静止状態をチェック
	void BeginCheckBallMovement();

	//ボール距離の判定していますか
	bool IsBallMoveMentChecking() const;

	//現在のターンを取得

	//ゲームセットしましたか？
	bool IsGameSet() const;

	//ボールは無効エリアとオーバーラップしていますか
	void CheckOverlapWithInvalidZone();

	//ボールフィールドアウト処理
	void OnBallExit(ABallActor* _Ball);

	//---変数
	// 
	//現在エンドの点数
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GameState")
	int32 Score = 0;


	//試合の点数
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GameState")
	int32 RedScore = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GameState")
	int32 BlueScore = 0;
	
	//現在のエンドのリーディングチーム
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GameState")
	FString LeadingTeam;

	//現在誰のターン
	PlayerTurn CurrentTurn = PlayerTurn::Red;
	int32 GetCurrentTurn() const;
	UFUNCTION(BlueprintPure, Category = "GameState")
	FString GetCurrentTurnString() const;


	//現在のターン数
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GameState")
	int32 CurrentTurnNum = 0;
	//各チームのボール数のカウント
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GameState")
	int32 RedBallCount = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GameState")
	int32 BlueBallCount = 0;

	//完成したエンド数
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GameState")
	int32 FinishedEnds = 0;

	//最終の勝者
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GameState")
	FString Winner;
protected:
	//---変数
	// 
	//ボールの静止状態をチェックするタイマー
	FTimerHandle BallMovementCheckTimer;
	float BallMovementCheckInterval = 0.2f;

	//ボール消滅タイマー
	//TArray<FTimerHandle> BallDestroyTimer;
	float BallDestoryTime = 2.0f;

	//タイムアウト処理用変数
	float BallMovementStartTime;
	float MaxWaitTime = 10.0f;


	//---関数メソッド
	// 
	//ボールを最初のボール（ジャックボール）との距離順ソートする。
	void SortBallsByDistance();

	//ボールの静止状態をチェックする
	void CheckBallMovement();

	//ボールをハイライト
	void HighlightBalls(int8 _index);

	//ジャックボールに一番近いカラーのボール、別のカラーの一番近いボールより近いボールの数
	int8 FindNumberOfClosestBalls();

	//プレイヤーターンのスイッチ
	void SwitchTurn(FName _whosTurn);

	//スコアを計算
	void CalculateScore();

	//エンドオーバー
	void EndOver();

	//次のエンドへ進行する
	void NewEnd();

	//ゲームセット
	void GameSet();
};


