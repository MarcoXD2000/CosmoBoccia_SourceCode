// Fill out your copyright notice in the Description page of Project Settings.


#include "BocciaCourt_Basic.h"
#include "CosmoBocciaCharacter.h"
#include "BocciaState.h"


// Sets default values
ABocciaCourt_Basic::ABocciaCourt_Basic()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

    //地面を作る
    {
        CourtFloor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CourtFloor"));
        //メッシュをロード
        static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube"));
        if (CubeMesh.Succeeded())
        {
            CourtFloor->SetStaticMesh(CubeMesh.Object);
        }
        //X=12.5 (1250cm), Y=6.0 (600cm), Z=0.1 (10cm thick)
        CourtFloor->SetRelativeScale3D(FVector(CourtLength / 100.f, CourtWidth / 100.f, 0.1f));
        RootComponent = CourtFloor;
    }

    //バウンドボックス
    {
        BoundaryVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("BoundaryVolume"));
        BoundaryVolume->SetGenerateOverlapEvents(true);
        BoundaryVolume->SetupAttachment(RootComponent);
        BoundaryVolume->SetUsingAbsoluteScale(true);
        //ボックスのサイズ（半分）
        BoundaryVolume->SetBoxExtent(FVector(625.0f, 300.0f, 200.0f));
        BoundaryVolume->SetRelativeLocation(FVector(0.0f, 0.0f, 100.0f));
        BoundaryVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        BoundaryVolume->SetCollisionObjectType(ECC_WorldDynamic);
        BoundaryVolume->SetCollisionResponseToAllChannels(ECR_Overlap);

    }

    //センタークロス
    {
        CenterCross = CreateDefaultSubobject<UDecalComponent>(TEXT("CenterCross"));
        CenterCross->SetupAttachment(RootComponent);
        CenterCross->SetUsingAbsoluteScale(true);
        //CenterCross->SetWorldLocation(FVector(125.0f, 0.0f, -100.0f));
        CenterCross->SetRelativeLocation(FVector(10.f, 0.0f, 0.0f));
        CenterCross->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
        CenterCross->DecalSize = FVector(20.0f, 12.5f, 12.5f);

    }

    //スローイングライン
    {
        ThrowingLine = CreateDefaultSubobject<UDecalComponent>(TEXT("ThrowingLine"));
        ThrowingLine->SetupAttachment(RootComponent);
        ThrowingLine->SetUsingAbsoluteScale(true);
        //ThrowingLine->SetWorldLocation(FVector(CourtLength /-375.0f, 0.0f, -100.0f));
        ThrowingLine->SetRelativeLocation(FVector(-30.f, 0.0f, 0.0f));
        ThrowingLine->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
        ThrowingLine->DecalSize = FVector(20.0f, 300.0f, 5.0f);
    }

    //プレイヤーバリア
    {
        FVector WallSizes[] = {
            FVector(5.f, 300.f, 200.f),  // 前
            FVector(5.f, 300.f, 200.f),  // 後
            FVector(300.f, 5.f, 200.f),  // 左
            FVector(300.f, 5.f, 200.f)   // 右
        };

        FVector WallLocations[] = {
            FVector(-30.f, 0.f, 100.f),   // 前
            FVector(-50.f, 0.f, 100.f),   // 後
            FVector(-40.f, 50.f, 100.f),  // 左
            FVector(-40.f, -50.f, 100.f)  // 右
        };

        for (int32 i = 0; i < 4; i++)
        {
            FString WallName = FString::Printf(TEXT("PlayerWall_%d"), i);
            PlayerBarrier[i] = CreateDefaultSubobject<UBoxComponent>(*WallName);
            PlayerBarrier[i]->SetupAttachment(RootComponent);

            PlayerBarrier[i]->SetUsingAbsoluteScale(true);
            PlayerBarrier[i]->SetBoxExtent(WallSizes[i]);
            PlayerBarrier[i]->SetRelativeLocation(WallLocations[i]);

            PlayerBarrier[i]->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            PlayerBarrier[i]->SetCollisionResponseToAllChannels(ECR_Ignore);
            PlayerBarrier[i]->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
            PlayerBarrier[i]->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Ignore);

            PlayerBarrier[i]->SetHiddenInGame(true);
        }

    }

    //ボール投げ無効エリア
    {
        InvalidThrowZone = CreateDefaultSubobject<UBoxComponent>(TEXT("InvalidThrowZone"));
        InvalidThrowZone->SetupAttachment(RootComponent);

        InvalidThrowZone->SetUsingAbsoluteScale(true);
        InvalidThrowZone->SetBoxExtent(FVector(125.0f, 300.0f, 200.0f));

        InvalidThrowZone->SetRelativeLocation(FVector(-40.0f, 0.0f, 100.0f));

        InvalidThrowZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        InvalidThrowZone->SetCollisionResponseToAllChannels(ECR_Overlap);
        //InvalidThrowZone->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap)

        //InvalidThrowZone->OnComponentBeginOverlap.AddDynamic(this, &ABocciaCourt_Basic::OnBallLandInThrowZone);
    }
}

// Called when the game starts or when spawned
void ABocciaCourt_Basic::BeginPlay()
{
	Super::BeginPlay();

    ABocciaState* GS = GetWorld()->GetGameState<ABocciaState>();
    if (GS) {
        GS->Court = this;
    }

    //バウンド外処理
    BoundaryVolume->OnComponentEndOverlap.AddDynamic(this, &ABocciaCourt_Basic::OnBallExitCourt);
	
}

// Called every frame
void ABocciaCourt_Basic::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

//バウンドチェック
//フィールドアウトしたボールの処理
void ABocciaCourt_Basic::OnBallExitCourt(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
    //デバッグ
    if (GEngine) {
        GEngine->AddOnScreenDebugMessage(
            -1,
            20.f,
            FColor::Red,
            TEXT("Something Out of Bounds!"));
    }

    if (ABallActor* Ball = Cast<ABallActor>(OtherActor))
    {
        //デバッグ
        if (GEngine) {
            GEngine->AddOnScreenDebugMessage(
                -1,
                20.f,
                FColor::Red,
                TEXT("Ball Out of Bounds!"));
        }
        
        //ボールを除外
        ABocciaState* GS = GetWorld()->GetGameState<ABocciaState>();
        if (GS) {
            GS->OnBallExit(Ball);
        }
    }
}

//void ABocciaCourt_Basic::OnBallLandInThrowZone(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) {
//    if (ABallActor* Ball = Cast<ABallActor>(OtherActor))
//    {
//        //デバッグ
//        if (GEngine) {
//            GEngine->AddOnScreenDebugMessage(
//                -1,
//                20.f,
//                FColor::Red,
//                TEXT("Ball land on invalid area!"));
//        }
//
//        //ボールを除外
//        ABocciaState* GS = GetWorld()->GetGameState<ABocciaState>();
//        if (GS) {
//            GS->OnBallExit(Ball);
//        }
//    }
//}

//センタークロスの位置を取得
FVector ABocciaCourt_Basic::GetCenterCrossLocation()const {
    return CenterCross->GetComponentLocation();
}

//ボールは無効エリアと重なっていますか
bool ABocciaCourt_Basic::IsBallOverlappingInvalidZone(ABallActor* _Ball) {
    return InvalidThrowZone->IsOverlappingActor(_Ball);
}


