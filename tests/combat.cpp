#include "engine.h"
#include <cassert>
#include <cstdio>
#include <set>
using namespace quest;
int main(){
 assert(!combatPCM(0)&&!combatPCM(176)&&combatPCM(3));
 std::set<U> clips;
 for(int cue=16;cue<176;++cue){
  U digest=0;auto p=combatPCM(cue);int peak=0;
  assert(p&&!p[0]&&!p[combatSize()-1]);
  for(int j=0;j<combatSize();++j){
   digest=33*digest+uint8_t(p[j]);
   int v=p[j]<0?-p[j]:p[j];if(v>peak)peak=v;
  }
  assert(peak>30&&peak<125);clips.insert(digest);
 }
 assert(clips.size()==160);
 for(int side=0;side<2;++side)for(int k=0;k<8;k++)for(int e=0;e<4;e++)for(int m=0;m<2;m++){
  team[0]=summon(123);team[1]=summon(321);
  who=side;team[side].kind=k;team[side].e=e;action[side]=m;hit();
  assert(audioEvent()==16+k+8*(m?e+1:0)+40*critical);assert(audioEvent()==0);
 }
 puts("Audio OK: 160 combat mixes, both sides");
}
