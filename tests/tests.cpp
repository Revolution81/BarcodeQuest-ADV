#include "engine.h"
#include <cassert>
#include <cstdio>
using namespace quest;
void shot(int id){
 char name[40];sprintf(name,"frame%d.ppm",id);
 FILE* f=fopen(name,"wb");
 fprintf(f,"P6\n%d %d\n255\n",W,H);
 draw();
 for(C p:pixels){putc((p>>11)*255/31,f);putc((p>>5&63)*255/63,f);putc((p&31)*255/31,f);}
 fclose(f);
}
int main(){
 green=false;shot(0);
 for(int j=1;j<=5;j++){
  for(U i=1;;i+=2)if(summon(i).kind==(j==1?0:j==2?1:j==3?4:j==4?7:0)){
   team[0]=summon(i);break;
  }
  tower(j);shot(j);green=true;shot(j+5);green=false;
 }
 for(U i=1;i<=101;i+=2)remember(i);
 assert(book.count==24&&book.seeds[23]==55);remember(55);assert(book.seeds[0]==55);
 scene=Home;key(13);for(int i=0;i<97;i++)key('0');key(13);assert(scene==Scan);key(8);
 for(char k:"1234")if(k)key(k);
 key(13);assert(team[0].rare&&scene==Profile);
 key(13);key('t');key('s');assert(!phase);
 U checksum=0;
 for(int i=1;i<=5000;i++){
  char s[24];sprintf(s,"%d",i);
  auto a=summon(hash(s));
  checksum=checksum*33+a.hp*7+a.sp*13+a.kind+a.at+a.e+a.df+hash(a.name);
  team[0]=a;stage=0;start(hash(s)+532);
  while(scene==Fight){
   move(team[0].gems==3?1:dice.roll(4)?0:2);
   assert(phase);
   U before=dice.s;
   move(0);assert(before==dice.s);
   while(phase)advance();
   assert(turn<1000&&team[0].life>=0&&team[1].life>=0);
  }
  assert(scene==Result&&(!team[0].life!=!team[1].life));
  U before=book.wins;move(0);advance();assert(book.wins==before);
 }
 printf("%u digest, 5000 battles, %u wins\n",checksum,book.wins);
}
