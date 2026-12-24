#include "engine.h"
#include <cassert>
#include <cstdio>
using namespace quest;
void shot(const char*n){draw();char f[60];sprintf(f,"%s-%d.ppm",n,W);FILE*o=fopen(f,"wb");fprintf(o,"P6 %d %d 255\n",W,H);for(C c:pixels){unsigned char b[]={(unsigned char)((c>>11)*255/31),(unsigned char)(((c>>5)&63)*255/63),(unsigned char)((c&31)*255/31)};fwrite(b,1,3,o);}fclose(o);}
void type(const char*s){while(*s)key(*s++);}
void settle(){for(int i=0;i<60&&phase;i++)advance();assert(!phase);}
int main(){
 randomize(7);green=false;shot("home");
 type("2");assert(duo&&scene==Scan);shot("scan1");type("1234\n");assert(scene==Profile);shot("p1");
 type("\n");assert(scene==Gate);type("t");assert(scene==Gate);shot("scan2");type("321\n");assert(scene==Fight&&!phase);shot("fight");
 // the first pick stays hidden, cannot be changed, and does not start the turn
 type("a");C before[W*H];tick=0;draw();for(int i=0;i<W*H;i++)before[i]=pixels[i];
 type("dd\n,");assert(!phase&&pick[0]==0);shot("ready");
 pick[0]=2;draw();for(int i=0;i<W*H;i++)assert(before[i]==pixels[i]);pick[0]=0;
 type("k");assert(pick[1]<0&&notice&&!phase);shot("gems");
 type("l");assert(phase&&action[0]==0&&action[1]==2&&who==1);settle();
 assert(team[0].gems==1&&team[1].gems==1&&pick[0]<0&&pick[1]<0);
 U wins=book.wins;int wonBy[2]={},rounds=0,seen=0;Random rnd{99};
 for(int match=0;match<2000;match++){
  while(true){
   int guard=0;
   while(scene==Fight){
    assert(guard++<500);bool first=rnd.roll(2);char k[2]={"asd"[rnd.roll(3)],"jkl"[rnd.roll(3)]};
    key(k[first]);key(k[!first]);settle();
   }
   assert(scene==Result&&bool(team[0].life)!=bool(team[1].life));rounds++;
   assert(score[0]+score[1]==bout);
   if(!(seen&1)&&score[0]<2&&score[1]<2){seen|=1;shot("round");}
   if(score[0]==2||score[1]==2)break;
   key('r');assert(scene==Result);key('\n');assert(scene==Fight&&team[0].life==team[0].hp&&!team[0].gems&&!team[1].gems);
   if(bout==3&&!(seen&4)){seen|=4;shot("round3");}
  }
  wonBy[score[1]==2]++;
  if(!(seen&2)){seen|=2;shot("match");}
  if(match%5==4){key('\n');assert(scene==Gate&&duo);key('x');assert(scene==Fight&&bout==1&&!tally[0]&&!tally[1]);}
  else{key('r');assert(scene==Fight&&bout==1&&!score[0]&&!score[1]);}
 }
 assert(seen==7&&book.wins==wins);
 // Leaving the duel puts the one player game back
 key(27);assert(scene==Gate&&bout==1);key(27);key(27);assert(scene==Home&&!duo);
 type("h");shot("guide");type("\n");
 type("\n55\n\n66\n");assert(scene==Fight&&!duo);type("j");assert(!phase);type("a");assert(phase);
 // Neither seat may have an advantage: swap the same two fighters
 int seat=0;const int N=20000;
 for(int i=0;i<N;i++){
  U x=dice.next()|1;duo=true;newMatch();team[0].seed=x;start(x);
  while(scene==Fight){key("asd"[rnd.roll(3)]);key("jkl"[rnd.roll(3)]);settle();}
  seat+=team[0].life>0;
 }
 printf("2P duel OK: 2000 matches, %d rounds, equal fighters give player 1 %.1f%%\n",rounds,100.*seat/N);
 assert(seat>N*.48&&seat<N*.52);
}
