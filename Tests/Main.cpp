#include "../Source/StoopiRun/Runner.h"
#include <cassert>
#include <cstdio>
using namespace sr;
int main(){
 Game g; g.input('r');g.input('p');g.tick(.1f);assert(g.dist==0);
 g.input('p');for(int i=0;i<200;i++)g.tick(.02f);
 assert(g.phase==Lost);g.input('r');assert(g.stage==1&&g.dist==0);
 g.start(2);g.input('q');assert(g.cool>0);
 g.start(3);g.items={{Shield,1,0},{Wall,3,0},{Magnet,5,0},{Coin,7,1},{Boost,9,0}};
 for(int i=0;i<40;i++)g.tick(.02f);
 assert(!g.shield&&g.mag>0&&g.boost>0&&g.coins==1);
 for(int mode:{1,5}){
  g.start(mode);
  int frame=0;
  for(;frame<18000&&g.phase==Running;frame++){
   int mask=0;Kind center=Coin;
   for(auto a:g.items)if(a.type>=Crate&&a.type!=Lift&&a.d>=g.dist-1&&a.d<g.dist+g.speed()*.55f){
    mask|=1<<(int(a.x)+1);if(!a.x)center=a.type;
   }
   if(mask==7){
    if(center==Gate)g.input('s');else if(g.z==0&&!g.v)g.input('w');
   }else if(mask&(1<<(g.lane+1))){
    int aim=!(mask&2)?0:!(mask&1)?-1:1;
    while(g.lane!=aim)g.input(aim<g.lane?'a':'d');
   }
   g.tick(1.f/60);
   assert(g.items.size()<100);
  }
  printf("mode %d stage %d seconds %.2f distance %.1f coins %d\n",mode,g.stage,frame/60.,g.total,g.coins);
  assert(mode==1?g.phase==Complete:g.phase==Running&&g.best>4000);
 }
}
