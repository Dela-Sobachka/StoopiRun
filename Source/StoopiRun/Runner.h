#pragma once
#include <vector>
#include <algorithm>
#include <cmath>
#include <random>
namespace sr {
enum Phase { Menu, Running, Paused, Lost, Complete };
enum Kind { Coin, Magnet, Shield, Boost, Crate, Gate, Wall, Enemy, Spikes, Lift };
struct Item { Kind type; float d,x; bool gone=false; };
struct Game {
 Phase phase=Menu;
 int stage=1,lane=0,coins=0,best=0,row=0;
 float x=0,z=0,v=0,slide=0,mag=0,boost=0,cool=0,flash=0,dist=0,total=0,next=24,elapsed=0;
 bool shield=false;
 std::vector<Item> items;
 std::mt19937 rng{17};
 float speed()const{return stage==5?std::min(21.f,14+dist/400):8.f+stage*1.6f;}
 float finish()const{return stage==5?1.e9f:speed()*35;}
 float height(const Item& a)const{return .55f+.4f*std::sin(elapsed*3+a.d);}
 void fill(){
  while(next<dist+85 && next<finish()-10){
   int safe=int(rng()%3)-1;
   bool lesson=stage==1 && row%3==0;
   bool duck=stage==2 && row%4==0;
   for(int k=-1;k<=1;k++){
    if(!lesson&&!duck&&(k==safe||(stage<4&&k==(safe+2)%3-1&&row%2)))continue;
    Kind t=Crate;
    if(duck)t=Gate;
    else if(stage>1){
     const Kind choices[]={Crate,Gate,Wall,Spikes,Enemy,Lift};
     t=choices[rng()%(stage>=3?6:4)];
    }
    items.push_back({t,next,float(k)});
   }
   for(int j=1;j<=4;j++)items.push_back({Coin,next-j*2.f,float(safe)});
   if(row%3==1)items.push_back({Kind(1+(row/3)%(stage>=4?3:2)),next+4,float(safe)});
   next+=speed()*(stage==1?2.45f:stage==2?2.f:stage==3?1.8f:1.55f);
   row++;
  }
 }
 void start(int level,unsigned seed=17){
  int record=best;
  *this=Game{};
  best=record;stage=level;phase=Running;rng.seed(seed);fill();
 }
 void input(char key,unsigned seed=17){
  if(key=='m'){phase=Menu;return;}
  if(key=='p'){if(phase==Running)phase=Paused;else if(phase==Paused)phase=Running;return;}
  if(phase==Menu||phase==Complete||phase==Lost){
   if(key=='e')start(5,seed);
   if(key=='r')start(phase==Lost?stage:1,phase==Lost&&stage==5?seed:17);
   return;
  }
  if(phase!=Running)return;
  if(key=='a'||key=='d')lane=std::clamp(lane+(key=='a'?-1:1),-1,1);
  if(key=='w'&&z<=.001f&&slide<=0)v=9;
  if(stage<2)return;
  if(key=='s'){slide=.72f;v=-14;}
  if(key=='q'&&cool<=0){
   Item* target=nullptr;
   for(auto& a:items)if(!a.gone&&a.type>=Crate&&a.type!=Lift&&a.x==lane&&a.d>=dist&&a.d<dist+30&&(!target||target->d>a.d))target=&a;
   if(target){target->gone=true;cool=4;flash=.18f;}
  }
 }
 void step(float dt){
  if(phase!=Running)return;
  for(float* timer:{&slide,&cool,&mag,&boost,&flash})*timer=std::max(0.f,*timer-dt);
  elapsed+=dt;
  x+=std::clamp(lane-x,-6*dt,6*dt);
  v-=22*dt;z=std::max(0.f,z+v*dt);if(!z)v=0;
  float travel=speed()*(boost>0?1.32f:1)*dt;
  total+=travel;dist+=travel;
  if(stage==5)best=std::max(best,int(dist));
  fill();
  for(auto& a:items){
   float gap=a.d-dist;
   if(a.gone||std::abs(gap)>(a.type==Lift?2.f:.65f))continue;
   if(std::abs(a.x-x)>.46f&&!(a.type==Coin&&mag>0))continue;
   if(a.type==Lift){if(z<height(a)){z=height(a);v=0;}continue;}
   if(a.type==Coin)coins++;
   else if(a.type==Shield)shield=true;
   else if(a.type==Magnet)mag=8;
   else if(a.type==Boost)boost=5;
   else {
    if(a.type==Gate?slide>0&&z<.1f:a.type!=Wall&&z>1.05f)continue;
    if(boost<=0&&!shield){phase=Lost;return;}
    if(boost<=0)shield=false;
   }
   a.gone=true;
  }
  items.erase(std::remove_if(items.begin(),items.end(),[this](const Item& a){return a.gone||a.d<dist-9;}),items.end());
  if(stage<5&&dist>=finish()){
   if(stage==4){phase=Complete;return;}
   ++stage;dist=0;next=24;row=0;items.clear();fill();
  }
 }
 void tick(float dt){for(float left=std::min(.2f,dt);left>0;left-=.008f)step(std::min(left,.008f));}
};
}
