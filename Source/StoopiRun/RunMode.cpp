#include "RunMode.h"
#include "Engine/GameViewportClient.h"
#include "Misc/CommandLine.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

ARunMode::ARunMode(){
 PrimaryActorTick.bCanEverTick=true;
 DefaultPawnClass=nullptr;
 HUDClass=ARunDisplay::StaticClass();
}
static FString RecordFile(){return FPaths::ProjectSavedDir()/TEXT("StoopiBest.txt");}
void ARunMode::SaveBest(){
 FFileHelper::SaveStringToFile(FString::FromInt(Sim.best),*RecordFile());
}
void ARunMode::EndPlay(const EEndPlayReason::Type Reason){
 SaveBest();Super::EndPlay(Reason);
}
void ARunMode::BeginPlay(){
 Super::BeginPlay();
 SetActorHiddenInGame(false);
 FString Value;
 if(FFileHelper::LoadFileToString(Value,*RecordFile()))Sim.best=FCString::Atoi(*Value);
 Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 auto* Cam=GetWorld()->SpawnActor<ACameraActor>(FVector(-640,0,350),FRotator(-13,0,0));
 Cam->GetCameraComponent()->bConstrainAspectRatio=false;
 Cam->GetCameraComponent()->SetFieldOfView(78);
 if(auto* PC=GetWorld()->GetFirstPlayerController()){
  PC->bAutoManageActiveCameraTarget=false;
  PC->SetViewTarget(Cam);

 }
 for(int I:{-1,1}){
  auto* Light=GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(I==-1?-45:12,I*37,0));
  auto* L=CastChecked<UDirectionalLightComponent>(Light->GetLightComponent());
  L->SetMobility(EComponentMobility::Movable);
  Light->SetActorRotation(FRotator(I==-1?-45:12,I*37,0));
  L->SetForwardShadingPriority(I==-1?1:0);
  L->SetIntensity(I==-1?3.f:1.75f);L->SetCastShadows(false);
 }
 Sim.fill();Scene();
 UE_LOG(LogTemp,Display,TEXT("StoopiRun ready: %d meshes"),Used);
}
void ARunMode::Tick(float Dt){
 Super::Tick(Dt);
 auto* PC=GetWorld()->GetFirstPlayerController();
 if(!PC||!Cube||!Ball)return;
 if(!PC->PlayerInput)return;
 if(FParse::Param(FCommandLine::Get(),TEXT("RunCapture"))){
  if(GetWorld()->TimeSeconds>10&&Sim.phase==sr::Menu)Sim.start(1);
  if(GetWorld()->TimeSeconds>11&&!Captured){
   FScreenshotRequest::RequestScreenshot(FString(TEXT("Track.png")),false,false);
   Captured=true;
  }
  if(GetWorld()->TimeSeconds>12)FPlatformMisc::RequestExit(false);
 }
 auto Old=Sim.phase;
 auto Key=[&](FKey K,char C){if(PC->WasInputKeyJustPressed(K))Sim.input(C,FPlatformTime::Cycles());};
 Key(EKeys::Enter,'r');Key(EKeys::R,'r');Key(EKeys::E,'e');Key(EKeys::M,'m');
 Key(EKeys::Escape,'p');Key(EKeys::P,'p');
 Key(EKeys::A,'a');Key(EKeys::D,'d');Key(EKeys::W,'w');Key(EKeys::SpaceBar,'w');Key(EKeys::S,'s');Key(EKeys::Q,'q');
 Sim.tick(Dt);
 if(Old!=Sim.phase)SaveBest();
 if(Old!=Sim.phase||Sim.phase==sr::Running)Scene();
}
void ARunMode::Box(float D,float Y,float Z,float Length,float Width,float Height,int32 RGB,bool Round){
 if(Used==Pool.Num()){
  auto* C=NewObject<UStaticMeshComponent>(this);
  C->SetMobility(EComponentMobility::Movable);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetCastShadow(false);C->RegisterComponent();Pool.Add(C);
 }
 auto* C=Pool[Used++].Get();
 C->SetVisibility(true);
 C->SetStaticMesh(Round?Ball.Get():Cube.Get());
 if(!Paint.Contains(RGB)){
  auto* M=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")),this);
  M->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(FColor((RGB>>16)&255,(RGB>>8)&255,RGB&255)));
  Paint.Add(RGB,M);
 }
 C->SetMaterial(0,Paint[RGB]);
 C->SetWorldTransform(FTransform(FQuat::Identity,FVector(D,Y,Z+Height*.5f)*100,FVector(Length,Width,Height)));
}
void ARunMode::Scene(){
 Used=0;
 constexpr int Gold=0xffbc22,Dark=0x192644,Blue=0x30dcff,Red=0xff415d;
 Box(84,0,-12,1,170,75,0x93dfff);
 Box(35,0,-.55f,94,160,.35f,0x62c992);
 Box(35,0,-.2f,90,6.6f,.2f,0x465678);
 for(int I:{-1,1}){
  Box(35,I*3.2f,0,90,.16f,.09f,Blue);
  // Keep each tree on its own component until it passes behind the camera.
  constexpr int Count=24;
  const int First=FMath::FloorToInt(Sim.total/4.f)-2;
  for(int Slot=0;Slot<Count;Slot++){
   const int N=First+(Slot-First%Count+Count)%Count;
   const float D=N*4.f-Sim.total;
   Box(D,I,.01f,2,.07f,.015f,0xefffff);
   float Y=I*(5.f+N%3);
   Box(D,Y,-.2f,.46f,.46f,2,0x865342);
   Box(D,Y,1,2.7f,2.7f,3+N%4,0x119879,true);
   Box(D*1.6f,I*13,0,6,6,8+N%5,0x407c88,true);
  }
 }
 float End=Sim.finish()-Sim.dist;
 if(End<78){
  for(int I:{-1,1})Box(End,3*I,0,.5f,.5f,5,Blue);
  Box(End,0,5,.5f,6.5f,.5f,Gold);
 }
 for(const auto& A:Sim.items){
  float D=A.d-Sim.dist,Y=A.x*2;
  if(D< -4||D>76)continue;
  switch(A.type){
   case sr::Coin:Box(D,Y,.7f,.21f,.53f,.53f,Gold,true);break;
   case sr::Gate:Box(D,Y,.93f,.6f,1.96f,2,Red);Box(D-.32f,Y,.93f,.05f,1.96f,.14f,Gold);break;
   case sr::Wall:Box(D,Y,0,.8f,1.96f,3,Dark);Box(D-.42f,Y,1.35f,.05f,1.8f,.22f,Red);break;
   case sr::Crate:Box(D,Y,0,.9f,1.65f,1,0xe47531);Box(D-.46f,Y,0,.04f,.22f,1,Gold);break;
   case sr::Spikes:for(int I=-2;I<=2;I++)Box(D,Y+.31f*I,0,.45f,.17f,.91f,Red);break;
   case sr::Lift:Box(D,Y,0,4,1.95f,Sim.height(A),0x38efa9);break;
   case sr::Enemy:
    Box(D,Y,0,1,1.5f,1.12f,Red,true);
    for(int I:{-1,1})Box(D-.47f,Y+I*.24f,.56f,.14f,.18f,.2f,Dark,true);
    break;
   default:Box(D,Y,.58f,.85f,.85f,.85f,A.type==sr::Shield?Blue:A.type==sr::Boost?0x65ff68:0xdc55ff,true);break;
  }
 }
 float Y=Sim.x*2,Z=Sim.z,H=Sim.slide>0?.43f:1.f;
 Box(0,Y,.02f,1,.95f,.03f,Dark,true);
 Box(0,Y,Z+.25f*H,.68f,.76f,H,Sim.shield?Blue:Sim.boost>0?0x65ff68:0xff5e43);
 Box(0,Y,Z+1.14f*H,.78f,.88f,.68f*H,0xffefbf,true);
 for(int I:{-1,1}){
  Box(.06f,Y+.28f*I,Z+1.61f*H,.2f,.17f,.33f*H,Gold);
  Box(.24f*I*FMath::Sin(Sim.dist*2),Y+.22f*I,Z,.51f,.31f,.32f*H,Dark);
 }
 if(Sim.flash>0)Box(14,Sim.lane*2,1,28,.15f,.15f,Blue);
 for(int I=Used;I<Pool.Num();I++)Pool[I]->SetVisibility(false);
}
void ARunDisplay::DrawHUD(){
 Super::DrawHUD();
 auto* Mode=GetWorld()->GetAuthGameMode<ARunMode>();
 if(!Mode||!Canvas)return;
 const auto& G=Mode->Sim;
 float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Min(W/1280,H/720);
 FLinearColor Ink(.008f,.015f,.045f,.91f),Mint(.23f,1,.78f),Sun(1,.68f,.12f);
 auto Line=[&](FString T,float Y,float Scale,FLinearColor Color){
  float TW,TH;GetTextSize(T,TW,TH,nullptr,S*Scale);
  DrawText(T,Color,(W-TW)/2,H*.5f+Y*S,nullptr,S*Scale);
 };
 if(G.phase!=sr::Running){
  DrawRect(Ink,W/2-430*S,H/2-215*S,860*S,430*S);
  Line(G.phase==sr::Menu?TEXT("STOOPI RUN"):G.phase==sr::Paused?TEXT("ПАУЗА"):G.phase==sr::Lost?TEXT("СТОЛКНОВЕНИЕ"):TEXT("ФИНИШ!"),-181,3.8f,Sun);
  Line(FString::Printf(TEXT("%d м    /    Монеты %d    /    Рекорд бесконечного забега %d м"),int(G.total),G.coins,G.best),-100,1.65f,FLinearColor::White);
  Line(G.phase==sr::Paused?TEXT("P   Продолжить       M   Меню"):G.phase==sr::Lost?TEXT("R   Повторить этап       M   Меню"):TEXT("ENTER   Четыре этапа       E   Бесконечный бег"),-38,2,Mint);
  Line(TEXT("A / D   Полоса       W   Прыжок       S   Подкат"),31,1.7f,FLinearColor::White);
  Line(TEXT("Q   Разбить преграду со второго этапа       P / Esc   Пауза"),82,1.55f,FLinearColor::White);
  Line(TEXT("Фиолетовый • магнит      Голубой • щит      Зелёный • разгон"),142,1.45f,Sun);
  return;
 }
 DrawRect(Ink,0,0,W,82*S);
 DrawText(FString::Printf(TEXT("%s     %d м     Монеты  %d"),G.stage==5?TEXT("∞"):*FString::Printf(TEXT("Этап %d / 4"),G.stage),int(G.total),G.coins),Sun,24*S,10*S,nullptr,2*S);
 DrawText(FString::Printf(TEXT("Q  %s      Щит  %s      Магнит  %.0f      Разгон  %.0f"),G.stage<2?TEXT("—"):G.cool>0?*FString::Printf(TEXT("%.1f"),G.cool):TEXT("готов"),G.shield?TEXT("+"):TEXT("—"),G.mag,G.boost),Mint,24*S,48*S,nullptr,1.45f*S);
 if(G.stage<5)DrawRect(Mint,0,79*S,W*G.dist/G.finish(),3*S);
 if(G.dist<55)Line(G.stage==1?TEXT("W   Перепрыгни ящик"):G.stage==2?TEXT("S   Подкат под красной балкой"):TEXT("Q   Удар по ближайшей преграде"),-200,2,FLinearColor::White);
}
