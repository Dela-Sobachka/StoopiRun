#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Runner.h"
#include "RunMode.generated.h"

UCLASS()
class ARunMode : public AGameModeBase {
 GENERATED_BODY()
public:
 ARunMode();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 sr::Game Sim;
private:
 UPROPERTY() TObjectPtr<UStaticMesh> Cube;
 UPROPERTY() TObjectPtr<UStaticMesh> Ball;
 UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pool;
 UPROPERTY() TMap<int32,TObjectPtr<UMaterialInstanceDynamic>> Paint;
 int32 Used=0; bool Captured=false;
 void Scene();
 void Box(float D,float Y,float Z,float Length,float Width,float Height,int32 RGB,bool Round=false);
 void SaveBest();
};
UCLASS()
class ARunDisplay : public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
