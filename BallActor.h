// Fill out your copyright notice in the Description page of Project Settings.

/*
*　基本ボールのアクター
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "BallActor.generated.h"

UCLASS()
class COSMOBOCCIA_API ABallActor : public AActor
{
	GENERATED_BODY()
	

public:	
	// Sets default values for this actor's properties
	ABallActor();

	//コライダー
	UPROPERTY(VisibleAnywhere, Category = "Components")
	class USphereComponent* CollisionComp;

	//メッシュ
	UPROPERTY(VisibleAnywhere, Category = "Components")
	class UStaticMeshComponent* BallMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	class UProjectileMovementComponent* ProjectileMovement;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& _Transform) override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	//ボールは静止していますか？
	bool IsStationary() const;

	//ボールをハイライトする
	void SetHighlight(bool _isHighlighted);

	//ボールを発射
	void Launch(FVector _direction, float _power);

	//ボールを破壊
	void DestoryBall();
protected:
	//ハイライトのマテリアル
	UPROPERTY(EditAnywhere, Category = "Effects")
	UMaterialInterface* HighlightMaterial;
};
