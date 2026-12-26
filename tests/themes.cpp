#include "engine.h"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace quest;
void enter(const char* p){while(*p)key(*p++);}
int main(){
 assert(sizeof(Save)==120);
 enter("\r1234\r");book.wins=41;Save before=book;
 key(27);key('m');assert(theme()&&book.count==0);
 assert(!memcmp(&before,eclipsePtr(),sizeof(Save)));
 const char *codes[]={"1007","1001","1005","1003","1002","1000","1015","1011"};
 for(int k=0;k<8;k++){
  Fighter a=summon(hash(codes[k])),b=summon(a.seed,false);
  assert(a.kind==k&&a.worldId&&!b.worldId&&a.e==b.e&&a.hp==b.hp&&a.df==b.df&&a.at==b.at&&a.rare==b.rare&&a.sp==b.sp);
  assert(combatPCM(272+k));
 }
 enter("\r1007\r\rw1321\r");assert(scene==Fight&&team[0].worldId&&!team[1].worldId);
 assert(team[1].kind==1);draw();
 for(int i=1;i<=5;i++){tower(i);assert(team[1].worldId);draw();}
 key(27);key(27);key(27);assert(scene==Home);enter("w1");assert(!memcmp(&before,&book,sizeof(Save)));
 key('m');assert(book.count==1&&book.seeds[0]==hash("1007"));
 enter("21001\r\r1005\r");assert(duo&&team[0].worldId&&team[1].worldId);
 key('a');assert(!phase);key('j');assert(phase&&audioEvent()>=272);
#ifdef ZERO
 applyMatch(hash("1007"),2);assert(summon(hash("1007")).kind==2);
 assert(summon(hash("1007"),false).kind==0);
#endif
 puts("Theme saves, cross-theme duel, stats, sounds and arenas OK");
}
