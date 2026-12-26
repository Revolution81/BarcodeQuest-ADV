#include "engine.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <cstring>
using namespace quest;
void type(const char* s){while(*s)key(*s++);}
void pickWorld(int i){key('w');assert(scene==Picker);draw();key('1'+i);}
void shot(int w,int i){
 draw();
 if(W!=320)return;
 char name[70];sprintf(name,"world-%d-%d.ppm",w,i);
 auto f=fopen(name,"wb");fprintf(f,"P6 %d %d 255\n",W,H);
 for(C p:pixels){putc((p>>11)*255/31,f);putc((p>>5&63)*255/63,f);putc((p&31)*255/31,f);}
 fclose(f);
}
int main(){
 const char *codes[]={"1007","1001","1005","1003","1002","1000","1015","1011"};
 std::set<U> sounds;
 for(int id=0;id<6;id++){
  pickWorld(id);assert(theme()==id&&book.count==0);book.wins=100+id;
  shot(id,0);
  for(int k=0;k<8;k++){
   auto a=summon(hash(codes[k])),b=summon(a.seed,0);
   assert(a.worldId==id&&a.kind==k&&a.e==b.e&&a.hp==b.hp&&a.at==b.at&&a.df==b.df&&a.sp==b.sp&&a.rare==b.rare);
   assert(strlen(a.name)<=9&&strlen(moveName(a))<=16);
   auto x=combatPCM(id*256+16+k);assert(x);U digest=0;
   for(int i=0;i<combatSize();i++)digest=33*digest+uint8_t(x[i]);
   sounds.insert(digest);
  }
  for(int opponent=0;opponent<6;opponent++){
   key('2');type("1007\r\r");pickWorld(opponent);type("1001\r");
   assert(duo&&scene==Fight&&team[0].worldId==id&&team[1].worldId==opponent);
   key('a');assert(!phase);key('j');assert(phase);
   assert(audioEvent()/256==team[who].worldId);draw();
   key(27);key(27);key(27);assert(scene==Home);
  }
  key(13);type("1007\r\rt");
  for(int st=1;st<=5;st++){
   tower(st);assert(team[1].worldId==id);
   if(st<5){team[0]=summon(hash(codes[2*(st-1)]));team[1]=summon(hash(codes[2*st-1]));}
   shot(id,st);green=true;draw();green=false;
  }
  key(27);key(27);key(27);
 }
 assert(sounds.size()==48);
 for(int i=0;i<6;i++)assert(worldPtr(i)->wins==100u+i&&worldPtr(i)->count==1);
 assert(!worldPtr(-1)&&!worldPtr(6));
 restoreTheme(3);key('w');key('d');key(27);assert(theme()==3&&scene==Home);
#ifdef ZERO
 for(int id=0;id<6;id++){
  restoreTheme(id);type("\r5449000000996\r");assert(bool(takeSeed())==(id==1));key(27);
 }
#endif
 puts("All six rosters, 48 unique sound cues, 30 stages and 36 matchups OK");
}
