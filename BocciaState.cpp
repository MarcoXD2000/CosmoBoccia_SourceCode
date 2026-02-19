// Fill out your copyright notice in the Description page of Project Settings.


#include "BocciaState.h"
#include "BallActor.h"
#include "BocciaCourt_Basic.h"
#include "CosmoBocciaCharacter.h"

//ボール距離の判定していますか
bool ABocciaState::IsBallMoveMentChecking() const {
	return BallMovementCheckTimer.IsValid();
}

//現在のターンを取得
int32 ABocciaState::GetCurrentTurn() const {
	return CurrentTurn;
}

FString ABocciaState::GetCurrentTurnString() const {
	if (CurrentTurn == PlayerTurn::Red) {
		return TEXT("Red");
	}
	else if (CurrentTurn == PlayerTurn::Blue) {
		return TEXT("Blue");
	}

	return TEXT("");
}

//ゲームセットしましたか？
bool ABocciaState::IsGameSet() const {
	return FinishedEnds >= 4;
}

//ボールをリストに登録する
void ABocciaState::RegisterBall(ABallActor* _Ball) {
	if (_Ball) {
		if (_Ball->Tags.Contains(FName("White"))) {
			ThrownBalls.Insert(_Ball, 0);
		}
		else if (_Ball->Tags.Contains(FName("Red"))) {
			RedBallCount += 1;
			ThrownBalls.Add(_Ball);
		}
		else if (_Ball->Tags.Contains(FName("Blue"))) {
			BlueBallCount += 1;
			ThrownBalls.Add(_Ball);
		}
	}

	//デバッグ
	if (GEngine) {
		FString ballName = _Ball->GetName();
		uint8 ballCount = ThrownBalls.Num();
		
		FString debugString = FString::Printf(TEXT("ボール登録: %s \n ボールの数: \n Red:%d Blue: %d Total: %d"), *ballName, RedBallCount, BlueBallCount, ballCount);

		GEngine->AddOnScreenDebugMessage(
			1,		//上書きする
			60.f,	//秒数
			FColor::Magenta,
			debugString
		);
	}

	//SortBallsByDistance();
}

//ボールをリストから外れる
void ABocciaState::UnRegisterBall(ABallActor* _Ball) {
	ThrownBalls.Remove(_Ball);
	//x秒後ボールを破壊
	FTimerHandle newTimer;
	//BallDestroyTimer.Add(newTimer);
	GetWorld()->GetTimerManager().SetTimer(
		newTimer,
		_Ball,
		&ABallActor::DestoryBall,
		BallDestoryTime,
		false
	);
}

//ボールを最初のボール（ジャックボール）との距離順ソートする。
void ABocciaState::SortBallsByDistance() {

	//ジャックボールしかいないときは
	if (ThrownBalls.Num() < 2) { return; }

	//ジャックボールの位置を取得
	FVector jackLocation = ThrownBalls[0]->GetActorLocation();

	//ジャックボール以外のボールを元のリストから新しいリストに移動
	TArray<ABallActor*> tempList;
	while (ThrownBalls.IsValidIndex(1)){
		tempList.Add(ThrownBalls[1]);
		ThrownBalls.RemoveAt(1);
	}

	//ソート
	tempList.Sort([jackLocation](const ABallActor& a, const ABallActor& b) {

		//ジャックボールとの距離を比較する
		float distA = FVector::DistSquared(jackLocation, a.GetActorLocation());
		float distB = FVector::DistSquared(jackLocation, b.GetActorLocation());
		return distA < distB;

		}
	);

	//ソートしたリストを元のリストに移動
	for (int i = 0; i < tempList.Num(); i++) {
		ThrownBalls.Add(tempList[i]);
	}

	//デバッグ
	if (GEngine) {

		FString msg = "ThrownBalls[]: \n";

		for (int i = 0; i < ThrownBalls.Num(); i++) {
			msg += ThrownBalls[i]->GetName() + "\n";
		}

		GEngine->AddOnScreenDebugMessage(
			2, //上書きする
			120.f,
			FColor::Cyan,
			msg
		);
	}
}

//ボールを投げた後、ボールの静止状態をチェック
void ABocciaState::BeginCheckBallMovement() {

	//チェック開始タイム
	BallMovementStartTime = GetWorld()->GetTimeSeconds();

	//定時的チェックする
	GetWorld()->GetTimerManager().SetTimer(
		BallMovementCheckTimer, 
		this,
		&ABocciaState::CheckBallMovement,
		BallMovementCheckInterval,
		true
	);
}

//ボールの静止状態をチェックする
void ABocciaState::CheckBallMovement() {

	//チェック開始経過時間
	float ElapsedTime = GetWorld()->GetTimeSeconds() - BallMovementStartTime;

	if (GEngine) {
		FString msg = FString::Printf(TEXT("静止チェックからの経過時間: %.1f"), ElapsedTime);

		GEngine->AddOnScreenDebugMessage(
			4,
			120.f,
			FColor::Magenta,
			msg
		);
	}

	for (ABallActor* Ball : ThrownBalls) {
		//タイムアウト
		if (ElapsedTime > MaxWaitTime) {
			break;
		}

		//一つでも静止じゃないボールがあるとき、return
		if (Ball && !Ball->IsStationary()) {
			return;
		}
	}

	//チェックタイマーを停止
	GetWorld()->GetTimerManager().ClearTimer(BallMovementCheckTimer);

	//無効のボールをチェック
	CheckOverlapWithInvalidZone();

	if (ThrownBalls.Num() < 2 && ThrownBalls.Num() > 0) {
		SwitchTurn(FName("White"));
		return;
	}

	//if (ThrownBalls.Num() < 2 && ThrownBalls.Num() > 0){
	//	CurrentTurn = PlayerTurn::Red;
	//	Player->SwitchTurn(FName("Red"));
	//	return;
	//}

	//リストをソート
	SortBallsByDistance();

	//スコアの計算
	CalculateScore();


	//ボールをハイライト
	HighlightBalls(Score);

	//ターンを切り替え
	SwitchTurn(FName(LeadingTeam));
}

//ボールをハイライト
void ABocciaState::HighlightBalls(int8 _index) {
	//現在のハイライトを消す
	for (ABallActor* Ball : ThrownBalls) {
		if (Ball) {
			Ball->SetHighlight(false);
		}
	}

	//_indexまでのボールをハイライトする
	for (int8 i = 1; i <= _index && i < ThrownBalls.Num(); i++) {
		if (ThrownBalls[i]) {
			ThrownBalls[i]->SetHighlight(true);

			if (GEngine) {
				GEngine->AddOnScreenDebugMessage(
					5,
					120.f,
					FColor::Cyan,
					TEXT("Highlighted Ball")
				);
			}
		}
	}
}

//ジャックボールに一番近いカラーのボール、別のカラーの一番近いボールより近いボールの数
int8 ABocciaState::FindNumberOfClosestBalls() {

	if (ThrownBalls.Num() < 2) {
		return 0;
	}

	FName closestBallTag = ThrownBalls[1]->Tags[0];
	LeadingTeam = closestBallTag.ToString();

	int8 numOfClosestBalls = 1;
	
	for (int i = 2; i < ThrownBalls.Num(); i++) {
		if (ThrownBalls[i]->Tags.Contains(closestBallTag)) {
			numOfClosestBalls += 1;
		}
		else {
			break;
		}
	}

	return numOfClosestBalls;
}

//プレイヤーターンのスイッチ
void ABocciaState::SwitchTurn(FName _whosTurn) {

	if (ThrownBalls.Num() > 0) {
		CurrentTurnNum += 1;
	}

	//ゲームオーバー
	if (CurrentTurnNum >= 13) { 

		EndOver();
		return;
	}
	else {
		//デバッグ
		if (GEngine) {
			FString msg = FString::Printf(TEXT("Current turn: %d"), CurrentTurnNum);

			GEngine->AddOnScreenDebugMessage(
				8,
				120.f,
				FColor::Green,
				msg
			);
		}
	}

	//　ターン切り替えルール
	//　ルール優先度順
	// 
	
	
	//１．あるチームが6つのボールを投げ終わったとき
	if (RedBallCount >= 6) {
		CurrentTurn = PlayerTurn::Blue;
		if (Player) {
			Player->SwitchTurn(FName("Blue"));
		}
		return;
	}
	else if (BlueBallCount >= 6) {
		CurrentTurn = PlayerTurn::Red;
		if (Player) {
			Player->SwitchTurn(FName("Red"));
		}
		return;
	}

	//２．現在のプレイヤーターンの切り替え
	if ((_whosTurn == FName("Red") && CurrentTurn == PlayerTurn::Red)) {
		CurrentTurn = PlayerTurn::Blue;
		if (Player) {
			Player->SwitchTurn(FName("Blue"));
		}
		return;
	}
	else if ((_whosTurn == FName("Blue") && CurrentTurn == PlayerTurn::Blue)) {
		CurrentTurn = PlayerTurn::Red;
		if (Player) {
			Player->SwitchTurn(FName("Red"));
		}
		return;
	}

	//３．ジャックボール投げ
	if (_whosTurn == FName("White")) {
		CurrentTurn = PlayerTurn::Red;
		if (Player) {
			Player->SwitchTurn(FName("Red"));
		}
		return;
	}
}

//スコアを計算
void ABocciaState::CalculateScore() {
	//一番近いカラーのボードの数
	int8 numClosestBall = FindNumberOfClosestBalls();
	Score = numClosestBall;

	//デバッグ
	if (GEngine) {
		FString msg = FString::Printf(TEXT("スコア：%d \n チーム："), Score);
		msg += LeadingTeam;

		GEngine->AddOnScreenDebugMessage(
			7,
			120.f,
			FColor::Green,
			msg
		);
	}
}

//エンドオーバー
void ABocciaState::EndOver() {
	//デバッグ
	if (GEngine) {
		GEngine->AddOnScreenDebugMessage(
			8,
			120.f,
			FColor::Green,
			TEXT("END OVER!")
		);
	}

	//完成したエンド数を一つ増やす
	FinishedEnds += 1;

	//このエンドのスコアを勝利チームに加算
	if (LeadingTeam == FString("Red")) {
		RedScore += Score;
	}
	else if (LeadingTeam == FString("Blue")) {
		BlueScore += Score;
	}

	//デバッグ
	if (GEngine) {
		FString msg = FString::Printf(TEXT("---End %d Result---\nRedScore: %d, BlueScore: %d"), FinishedEnds, RedScore, BlueScore);
		GEngine->AddOnScreenDebugMessage(
			9,
			120.f,
			FColor::Green,
			msg
		);
	}

	if (FinishedEnds < 4) {
		NewEnd();
	}
	else
	{
		GameSet();
	}
}

//次のエンドへ進行する(エンドのデータをリセット)
void ABocciaState::NewEnd() {
	
	//ボールをすべて破壊
	while (ThrownBalls.IsValidIndex(0)) {
		UnRegisterBall(ThrownBalls[0]);
	}

	//現在エンドの点数
	Score = 0;

	//現在誰のターン
	CurrentTurn = PlayerTurn::Red;

	//現在のターン数
	CurrentTurnNum = 0;

	//各チームのボール数のカウント
	RedBallCount = 0;
	BlueBallCount = 0;

	//プレイヤーをリセット
	Player->ResetPlayer();

	//デバッグ
	if (GEngine) {
		GEngine->AddOnScreenDebugMessage(
			10,
			120.f,
			FColor::Green,
			TEXT("New End Starts")
		);
	}

}

//ゲームセット
void ABocciaState::GameSet() {
	//デバッグ
	if (RedScore == BlueScore) {
		Winner = "Both";
	}
	else {
		Winner = RedScore > BlueScore ? TEXT("Red") : TEXT("Blue");
	}

	if (GEngine) {
		GEngine->AddOnScreenDebugMessage(
			8,
			120.f,
			FColor::Green,
			TEXT("GAME SET! \nWinner:" + Winner)
		);
	}
}

//ボールは無効エリアとオーバーラップしていますか
void ABocciaState::CheckOverlapWithInvalidZone() {
	TArray<ABallActor*> BallsToUnregister;

	for (ABallActor* Ball : ThrownBalls) {
		if (Court->IsBallOverlappingInvalidZone(Ball)) {
			BallsToUnregister.Add(Ball);
		}
	}
	for (ABallActor* Ball : BallsToUnregister) {
		OnBallExit(Ball);
	}
}

//ボールフィールドアウト処理
void ABocciaState::OnBallExit(ABallActor* _Ball) {

	
	//ジャックボールフィールドアウト処理
	if (_Ball->Tags.Contains("White") && ThrownBalls.Num() > 1) {

		//デバッグ
		if (GEngine) {
			GEngine->AddOnScreenDebugMessage(
				13,
				10.f,
				FColor::Red,
				TEXT("Jack ball out of field")
			);
		}

		TSubclassOf<ABallActor> jackBall = Player->Balls[0];
		UWorld* const World = GetWorld();
		FVector spawnLocation = Court->GetCenterCrossLocation();
		spawnLocation.Z = 21.f;
		FRotator spawnRotation = Player->GetControlRotation();
		FActorSpawnParameters actorSpawnParams;
		actorSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		actorSpawnParams.Owner = Player;


		ABallActor* newJackBall = World->SpawnActor<ABallActor>(jackBall, spawnLocation, spawnRotation, actorSpawnParams);

		RegisterBall(newJackBall);
		GetWorld()->GetTimerManager().ClearTimer(BallMovementCheckTimer);
		BeginCheckBallMovement();
	}

	UnRegisterBall(_Ball);
}