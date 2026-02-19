// Fill out your copyright notice in the Description page of Project Settings.


#include "BallActor.h"
#include "BocciaState.h"
#include "GameFramework/ProjectileMovementComponent.h"

// Sets default values
ABallActor::ABallActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	//コライダー
	{
		CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComp"));
		CollisionComp->InitSphereRadius(15.0f);
		CollisionComp->SetGenerateOverlapEvents(true);
		//CollisionComp->SetLinearDamping(0.1f);
		//CollisionComp->SetAngularDamping(0.95f);
		CollisionComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		RootComponent = CollisionComp;
	}

	//メッシュ
	{
		BallMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BallMesh"));
		//BallMesh->SetCustomDepthStencilValue(1);
		//BallMesh->SetRenderCustomDepth(false);
		BallMesh->SetupAttachment(RootComponent);
		//BallMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		//BallMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	}

	//動き
	{
		//ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileComp"));
		//ProjectileMovement->UpdatedComponent = CollisionComp;;
		//ProjectileMovement->bRotationFollowsVelocity = true;
		//ProjectileMovement->bShouldBounce = true;
		//ProjectileMovement->InitialSpeed = 0.f;
		//ProjectileMovement->MaxSpeed = 5000.f;
		////ProjectileMovement->BounceVelocityStopSimulatingThreshold = 10.f;
		//ProjectileMovement->bAutoActivate = false;
		////ProjectileMovement->Bounciness = 0.2f;
		////ProjectileMovement->Friction = 0.7f;
	}


	//(仮)自動消滅
	//InitialLifeSpan = 5.0f;
}

void ABallActor::OnConstruction(const FTransform& _Transform) {
	Super::OnConstruction(_Transform);

	//---メッシュの半径を調整---
	
	//コライダーの半径を取得
	float TargetRadius = CollisionComp->GetUnscaledSphereRadius();
	//スケールの計算
	float MeshBaseRadius = 50.0f;
	float NewScale = TargetRadius / MeshBaseRadius;

	//スケールを代入
	BallMesh->SetRelativeScale3D(FVector(NewScale));

}

// Called when the game starts or when spawned
void ABallActor::BeginPlay()
{
	Super::BeginPlay();

	//ボールを投げたキャラを無視する
	if (this->GetOwner()) {
		CollisionComp->IgnoreActorWhenMoving(GetOwner(), true);
		CollisionComp->MoveIgnoreActors.Add(this->GetOwner());
	}

	//タグ
	AActor* MyOwner = GetOwner();
	if (MyOwner) {
		if (GEngine) {
			FString msg = FString::Printf(TEXT("Owner:"));

			msg += MyOwner->GetName();

			GEngine->AddOnScreenDebugMessage(
				6,
				120.f,
				FColor::Magenta,
				msg
			);
		}

		ABocciaState* GS = GetWorld()->GetGameState<ABocciaState>();

		if (GS && GS->ThrownBalls.Num() < 1) {
			//this->Tags.Add(FName("White"));
		}
		else if (MyOwner->Tags.Contains(FName("Red"))) {
			this->Tags.Add(FName("Red"));
		}
		else if (MyOwner->Tags.Contains(FName("Blue"))) {
			this->Tags.Add(FName("Blue"));
		}
	}
	else {
		if (GEngine) {
			FString msg = FString::Printf(TEXT("No Owner"));


			GEngine->AddOnScreenDebugMessage(
				6,
				120.f,
				FColor::Magenta,
				msg
			);
		}
	}
	
}

// Called every frame
void ABallActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsStationary()) {
		//CollisionComp->PutRigidBodyToSleep();
	}

}

//ボールは静止していますか？
bool ABallActor:: IsStationary() const {
	return GetVelocity().Size() < 4.0f;
}

//ボールをハイライトする
void ABallActor::SetHighlight(bool _isHighlighted) {

	if (_isHighlighted) {
		BallMesh->SetOverlayMaterial(HighlightMaterial);
	}
	else {
		BallMesh->SetOverlayMaterial(nullptr);
	}
}

//ボールを発射
void ABallActor:: Launch(FVector _direction , float _power) {

	//ProjectileMovement->Velocity = FVector(1.f, 0.f, 0.f) * _power;
	//ProjectileMovement->Activate();
	CollisionComp->AddImpulse(_direction * _power, NAME_None, true);
}

//ボールを破壊
void ABallActor::DestoryBall() {
	this->Destroy();
}
