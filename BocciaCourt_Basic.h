// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/BoxComponent.h"
#include "Components/DecalComponent.h"
#include "BallActor.h"
#include "BocciaCourt_Basic.generated.h"

UCLASS()
class COSMOBOCCIA_API ABocciaCourt_Basic : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ABocciaCourt_Basic();

	//センタークロスの位置を取得
	FVector GetCenterCrossLocation()const;

	//ボールは無効エリアと重なっていますか
	bool IsBallOverlappingInvalidZone(ABallActor* _Ball);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	//フロアのメッシュ
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Court")
	UStaticMeshComponent* CourtFloor;

	//バウンドボックス
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Court")
	UBoxComponent* BoundaryVolume;

	//ジャックボールの初期位置（落ちたとき）
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Court")
	UDecalComponent* CenterCross;

	//ボール投げ範囲を示す線
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Court")
	UDecalComponent* ThrowingLine;

	//プレイヤーのバリア
	UPROPERTY(VisibleAnywhere, Category = "Collision")
	UBoxComponent* PlayerBarrier[4];

	//ボール投げ無効エリア
	UPROPERTY(VisibleAnywhere, Category = "Rules")
	UBoxComponent* InvalidThrowZone;


	//バウンドチェック
	UFUNCTION()
	void OnBallExitCourt(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	/*UFUNCTION()
	void OnBallLandInThrowZone(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);*/
	


private:
	const float CourtLength = 1250.f;
	const float CourtWidth = 600.f;



public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
