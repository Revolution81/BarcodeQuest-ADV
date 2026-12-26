#pragma once
#include <stdint.h>
#ifdef __wasm__
extern "C" void* memset(void*d,int c,__SIZE_TYPE__ n){for(unsigned i=0;i<n;i++)((char*)d)[i]=c;return d;}
extern "C" void* memcpy(void*d,const void*s,__SIZE_TYPE__ n){for(unsigned i=0;i<n;i++)((char*)d)[i]=((const char*)s)[i];return d;}
#endif
namespace quest {
using U=uint32_t;
using C=uint16_t;
#include "combat.h"
#include "pantry.h"
#include "foodfx.h"
#include "worlds.h"
#include "worldfx.h"
constexpr int worldCount=6;
int world=0,guest=0;
const char* titles[]={"ECLIPSE KEEP","EVERYDAY MAYHEM","FARMAGEDDON","OCEAN ODDITIES","CYBER CITY","JURASSIC CHAOS"};
const C accents[]={0xfe89,0x67f3,0xff86,0x55ff,0xfd1f,0xfc87};
struct SpeciesInfo {const char *type,*name,*move;};
const SpeciesInfo newcomers[]={
 {"ROOSTER","CLUCKOUT","BEAK BARRAGE"},{"TRACTOR","DIESEL","PLOW DRIVER"},
 {"SCARECROW","HAYWIRE","PITCHFORK RUSH"},{"CARROT","ROOTRIOT","ROOT ROCKET"},
 {"BULL","STAMPEDE","HORN QUAKE"},{"PIG KNIGHT","SIR OINK","BACON BASH"},
 {"RAM","RAMBOOM","WOOL WHIRL"},{"CORN","KERNEL","POPCORN VOLLEY"},
 {"SHARK","BITEWAVE","JAW SURGE"},{"CRAB","SNIPTIDE","PINCER PRESS"},
 {"JELLYFISH","JOLTIDE","JELLY JOLT"},{"TURTLE","SHELLRON","SHELL SPIN"},
 {"OCTOPUS","INKBEARD","INK AMBUSH"},{"PUFFER","PUFFPOP","SPIKE SPRAY"},
 {"SEAHORSE","REEFKING","REEF CYCLONE"},{"LOBSTER","CLAWGUARD","CLAW CRUSH"},
 {"BOT","RIVET","PISTON PUNCH"},{"TOASTER","CRISPER","TOAST LAUNCH"},
 {"DRONE","BUZZBYTE","LASER SWARM"},{"MECH WOLF","VOLTFANG","STATIC BITE"},
 {"TERMINAL","GLITCH","SCREEN TEAR"},{"SAW TANK","RIPSAW","CHAIN GRIND"},
 {"VEND BOT","VENDOOM","CAN CANNON"},{"NINJA","NULL","PHASE SLICE"},
 {"T REX","REXRAGE","TYRANT ROAR"},{"TRICERA","TRIHORN","TRIPLE CHARGE"},
 {"RAPTOR","RAZOR","TALON FRENZY"},{"PTERANODON","SKYFANG","DIVE BOMB"},
 {"STEGO","SPINEBACK","PLATE STORM"},{"MAMMOTH","TUSKQUAKE","GLACIER STOMP"},
 {"ANKYLO","CLUBTAIL","BOULDER SWING"},{"SPINOSAUR","SAILJAW","FOSSIL FLOOD"}
};
const char* courses[][5]={
 {"I  BARN","II  MILL","III  HAYLOFT","IV  RODEO","V  HARVEST"},
 {"I  REEF","II  WRECK","III  STORM","IV  PEARL","V  ATLANTIS"},
 {"I  SKYLINE","II  FOUNDRY","III  ARCADE","IV  LAB","V  CORE"},
 {"I  JUNGLE","II  FOSSILS","III  ICE","IV  VOLCANO","V  METEOR"}};
int slotFor(int id,int k){return (id-2)*8+k;}

extern "C" int theme(){return world;}
extern "C" int rivalTheme(){return guest;}
// Capture the cue at resolution. No combat rolls or hidden duel choices are read by the audio backends.
constexpr int sampleCount=sizeof(combatBank[0]);
extern "C" int combatRate(){return 12000;}
extern "C" int combatSize(){return sampleCount;}
extern "C" const int8_t* combatPCM(int cue){
 if(cue==3)return combatBank[14];
 if(cue<0||cue>=worldCount*256)return nullptr;
 int bank=cue/256;cue%=256;
 if(cue<16||cue>=176)return nullptr;
 int id=cue-16, speciesId=id%8, layer=id/8%5;
 // Alternate buffers so the ADV speaker can finish its asynchronous read.
 static int8_t pcm[2][sampleCount];
 static unsigned slot;
 auto out=pcm[(++slot)&1];
 for(int i=0;i<sampleCount;i++){
  int s=bank>=2?worldNoise[slotFor(bank,speciesId)][i]:bank==1?foodNoise[speciesId][i]:combatBank[speciesId][i];
  if(layer)s=s*4/5+combatBank[7+layer][i]*2/3;
  if((id/40)&1)s+=combatBank[12][i]*2/3;
  if(id>=80)s=s/2+combatBank[13][i];
  out[i]=s>124?124:s< -124?-124:s;
 }
 return out;
}
#ifdef ZERO
constexpr int W=320,H=170,S=99,B=137;
#include "art320.h"
#else
constexpr int W=240,H=135,S=76,B=106;
#include "art240.h"
#endif
constexpr int Y=H-B-14, ground=Y+B*85/100;
C pixels[W*H];
struct Random{
 U s;
 U next(){s^=s<<13;s^=s>>17;s^=s<<5;return s;}
 int roll(int n){return next()%n;}
};
U hash(const char* code){
 U h=2166136261u;
 while(*code)h=(h^uint8_t(*code++))*16777619u;
 return h|1;
}
const char *species[]={"KNIGHT","DRAGON","SLIME","GHOST","LION","WYRM","MAW","RAVEN"};
const char *element[]={"FIRE","WATER","WOOD","VOLT"};
const char *spell[]={"HELLFIRE","DELUGE","BRIAR FANG","THUNDER"};
const int prey[]={2,0,3,1};
const char* snacks[]={"COFFEE","BURGER","CHIPS","SODA","MILK","ROLL","HOT SAUCE","BANANA"};
const char* nick[]={"CAFFEIND","BEEHEMOTH","CRUNCHER","FIZZKRIEG","MOOLIGAN","REAPER","INFERNO","PEELZILLA"};
const char* trick[]={"ESPRESSO BLAST","PATTY SLAM","SALT STORM","FIZZ CANNON","CALCIUM CANNON","UNRAVEL","SCOVILLE STRIKE","SLIPSTREAM"};
struct Fighter{
 int worldId;
 U seed;
 char name[10];
 int e,rare,hp,at,df,sp,kind,life,gems;
};
#ifdef ZERO
// Optional product matches are cosmetic only. Key by seed and keep no barcode text.
int online=0;
extern "C" int onlineMode(){return online;}
U knownSeeds[128]; uint8_t knownKinds[128]; int nextKind;
int matched(U seed,int fallback){
 for(int i=0;i<128;i++)if(knownSeeds[i]==seed)return knownKinds[i];
 return fallback;
}
#endif
void dress(Fighter &f,int kind){
 f.kind=kind;
 if(f.worldId){
  const char* n=f.worldId==1?nick[kind]:newcomers[slotFor(f.worldId,kind)].name;
  int j=0;while(j<9&&n[j]){f.name[j]=n[j];j++;}f.name[j]=0;
 }
}
const char* moveName(const Fighter &f){
 return f.worldId>=2?newcomers[slotFor(f.worldId,f.kind)].move:f.worldId==1?trick[f.kind]:spell[f.e];
}
const char* typeName(const Fighter &f){
 return f.worldId>=2?newcomers[slotFor(f.worldId,f.kind)].type:f.worldId==1?snacks[f.kind]:species[f.kind];
}
Fighter summon(U seed,int setting=world){
 Random r{seed};
 Fighter f{};
 f.seed=seed;
 const char *syll[]={"KA","RO","VEN","MI","RA","LO","ZEN","GA","NY","DRA","SOL","FI","LU","KO","VA","TH"};
 int n=2+r.roll(2),j=0;
 while(n--){const char*p=syll[r.roll(16)];while(*p)f.name[j++]=*p++;}
 f.e=r.roll(4);f.rare=r.roll(100)<6;
 int scale=4+f.rare;
 f.life=f.hp=(60+r.roll(81))*scale/4;
 f.at=(8+r.roll(17))*scale/4;
 f.df=(4+r.roll(13))*scale/4;
 f.sp=(1+r.roll(20))*scale/4;
 f.kind=r.roll(4);
 if(r.roll(2)) f.kind+=4;
 f.worldId=setting;
#ifdef ZERO
 if(setting==1)f.kind=matched(seed,f.kind);
#endif
 dress(f,f.kind);
 return f;
}
struct Save{
 U version,wins,best,crowns,count,seeds[24],seen;
};
constexpr U version=0x42510201;
// Keep the legacy save ABI and give every world a separate 120-byte book.
Save book{version},shelf[worldCount]={{version},{version},{version},{version},{version},{version}};
extern "C" Save* worldPtr(int id){
 if(id<0||id>=worldCount)return nullptr;
 return id==world?&book:&shelf[id];
}
extern "C" Save* eclipsePtr(){return worldPtr(0);}
extern "C" Save* pantryPtr(){return worldPtr(1);}
extern "C" void restoreTheme(int mode){
 if(mode<0||mode>=worldCount)mode=0;
 if(mode!=world){shelf[world]=book;book=shelf[mode];world=mode;}
 guest=world;
}
enum Scene{Home,Scan,Album,Profile,Gate,Fight,Result,Help,Picker};
Scene scene=Home,previous=Home;int selection=0;
Fighter team[2];
Random dice{1};
int pos,stage,turn,chosen,phase,age,who,action[2],damage,fx,notice,sound;
bool critical,blocked[2],dirty,green=W==240,reading;
char input[97];int used;bool overflow;
U tick;
// Two players on one keyboard: ASD against JKL, both picks hidden, best of three.
bool duo;int pick[2],score[2],tally[2],bout=1,unready;
int arena(){return duo?(bout-1)*2:stage?stage-1:0;}
void newMatch(){score[0]=score[1]=0;bout=1;}
void remember(U s){
 int i=0;
 while(i<(int)book.count && book.seeds[i]!=s)i++;
 if(i==(int)book.count && i<24)book.count++;
 if(i==24)i--;
 for(;i;i--)book.seeds[i]=book.seeds[i-1];
 book.seeds[0]=s;
 book.seen|=1u<<summon(s).kind;
 dirty=true;
}
void start(U rival){
 team[0]=summon(team[0].seed);team[1]=summon(rival,stage?world:guest);
 if(stage){
  auto &b=team[1];const int ids[]={0,2,6,3,5,7};const int fair[]={0,0,2,4,6,1};const int bosses[][5]={{3,7,5,4,2},{5,4,0,2,7},{1,5,6,3,7},{2,1,5,7,0}};
  dress(b,world>=2?bosses[world-2][stage-1]:world==1?fair[stage]:ids[stage]);
  b.hp=b.life=43+stage*15;b.at=5+stage*3;b.df=2+stage*2;b.sp=stage*3;
  b.rare=0;
 }
 pick[0]=pick[1]=-1;
 turn=1;phase=0;chosen=0;scene=Fight;age=0;fx=0;notice=0;
}
void clearEntry(){overflow=false;used=0;input[0]=0;reading=false;notice=0;}
void accept(U seed){
 bool rival=scene==Gate;clearEntry();sound=2;
 if(rival){stage=0;newMatch();tally[0]=tally[1]=0;start(seed);}
 else{remember(seed);team[0]=summon(seed);scene=Profile;}
}
void tower(int level){
 stage=level;start(hash("NIGHTFALL") + level*102);
}
void hit(){
 Fighter &a=team[who],&b=team[1-who];
 fx=action[who]; critical=false;damage=0;
 if(fx==1)a.gems=0;else if(a.gems<3)a.gems++;
 if(fx==2){blocked[who]=true;sound=3;return;}
 critical=dice.roll(16)==0;
 int strength=prey[a.e]==b.e?150:prey[b.e]==a.e?67:100;
 int base=a.at*(fx==1?4:2)-b.df;
 if(base<2)base=2;
 damage=base*strength*(85+dice.roll(31))*(critical?3:2)/(blocked[1-who]?80000:40000);
 if(damage<1)damage=1;
 if(damage>b.life)damage=b.life;
 b.life-=damage;sound=(a.worldId*256)+16+a.kind+8*(fx==1?a.e+1:0)+40*critical+80*blocked[1-who];
}
void move(int m){
 if(phase||!team[0].life||!team[1].life)return;
 if(m==1&&team[0].gems!=3){notice=30;sound=6;return;}
 auto &b=team[1];
 action[0]=m;
 action[1]=duo?pick[1]:b.gems==3&&dice.roll(10)<7?1:
  b.life*3<b.hp&&dice.roll(10)<3?2:dice.roll(100)<85?0:2;
 blocked[0]=blocked[1]=false;
 who=m==2?0:action[1]==2?1:team[0].sp==b.sp?dice.roll(2):team[1].sp>team[0].sp;
 phase=1;age=notice=chosen=0;hit();
}
void choose(int side,int m){
 if(phase||pick[side]>=0)return;
 if(m==1&&team[side].gems!=3){notice=30;unready=side;sound=6;return;}
 pick[side]=m;
 if(pick[0]>=0&&pick[1]>=0){move(pick[0]);pick[0]=pick[1]=-1;}
}
void advance(){
 tick++;if(notice)notice--;
 if(scene!=Fight||!phase||++age<19)return;
 age=0;
 if(!team[0].life||!team[1].life){
  scene=Result;phase=0;sound=6;
  if(duo){
   int w=team[0].life?0:1;sound=7;
   if(++score[w]==2)tally[w]++;
  }else if(team[0].life){
   book.wins++;sound=7;
   if(stage>(int)book.best)book.best=stage;
   if(stage==5)book.crowns++;
   dirty=true;
  }
 }else if(phase==1){who=1-who;phase=2;hit();}
 else{phase=0;turn++;}
}
#ifdef ZERO
extern "C" void recordGtin(const unsigned char*,int,U);
#endif
void key(int k){
 if(k>='A'&&k<='Z')k+=32;
 if(k==13)k=10;
#ifdef ZERO
 if(scene==Home&&world==1){
  if(online==2){online=(k=='y');return;}
  if(k=='o'){online=online?0:2;return;}
 }
#endif
 if(scene==Picker){
  if(k==27||k==96){scene=previous;return;}
  if(k=='a'||k==','||k==';')selection=(selection+5)%6;
  if(k=='d'||k=='/'||k=='.'||k=='m')selection=(selection+1)%6;
  sound=1;
  if(k==10||(k>='1'&&k<='6')){
   if(k!=10)selection=k-'1';
   if(previous==Home){restoreTheme(selection);dirty=true;}else guest=selection;
   scene=previous;notice=0;sound=2;
  }
  return;
 }
 if(k=='w'&&(scene==Home||(scene==Gate&&!used&&!reading))){
  previous=scene;selection=scene==Home?world:guest;scene=Picker;sound=1;return;
 }
 if(k==27||k==96){
  if(scene==Gate)scene=Profile;
  else if(scene==Fight||scene==Result)scene=Gate;
  else{scene=Home;duo=false;}
  newMatch();clearEntry();stage=phase=0;return;
 }
 if(scene==Fight&&phase)return;
 sound=1;
 switch(scene){
 case Home:
  if(k=='m'){restoreTheme((world+1)%worldCount);dirty=true;notice=0;sound=2;}
  if(k=='c')green=!green;
  if(k=='h')scene=Help;
  if(k==10||k=='2'){guest=world;duo=k=='2';newMatch();clearEntry();scene=Scan;}
  if(k=='r'){if(book.count){pos=0;scene=Album;}else notice=36;}
  break;
 case Help:if(k==10)scene=Home;break;
 case Album:
  if(k=='a'||k==',')pos=(pos+book.count-1)%book.count;
  if(k=='d'||k=='/')pos=(pos+1)%book.count;
  if(k==10)accept(book.seeds[pos]);
  break;
 case Scan:case Gate:
  if(k>='0'&&k<='9'){reading=false;notice=0;if(used<96){input[used++]=k;input[used]=0;}else overflow=true;}
  if(k==8||k==127){if(overflow)clearEntry();else if(used)input[--used]=0;}
  if(overflow)return;
  if(k=='m'&&scene==Gate&&!used&&!reading){guest=(guest+1)%worldCount;sound=2;}
  if(k=='t'&&scene==Gate&&!used&&!duo){clearEntry();tower(1);}
  if(k=='x'&&!used){dice.next();accept(dice.s|1);}
  if(k==10){if(used){
#ifdef ZERO
   if((scene==Gate?guest:world)==1)recordGtin((const unsigned char*)input,used,hash(input));
#endif
   accept(hash(input));}else reading=!reading;}
  break;
 case Profile:if(k==10){clearEntry();scene=Gate;}break;
 case Fight:
  if(duo){
   sound=0;
   const char* keys="asdjkl";
   for(int i=0;i<6;i++)if(k==keys[i]){sound=1;choose(i/3,i%3);}
   break;
  }
  if(k==','||k==';')chosen=(chosen+2)%3;
  if(k=='/'||k=='.')chosen=(chosen+1)%3;
  if(k==10||k=='a'||k=='s'||k=='d')move(k==10?chosen:k=='a'?0:k=='s'?1:2);
  break;
 case Result:
  if(duo){
   bool over=score[0]==2||score[1]==2;
   if(k==10&&over){newMatch();clearEntry();scene=Gate;}
   else if(k==10){bout++;start(team[1].seed);}
   else if(k=='r'&&over){newMatch();start(team[1].seed);}
   break;
  }
  if(k==10){
   if(stage&&stage<5&&team[0].life)tower(stage+1);
   else{stage=0;clearEntry();scene=Gate;}
  }else if(k=='r'){if(stage)tower(1);else start(team[1].seed);}
  break;
 }
}
// Each glyph is five vertical columns, least significant bit at the top.
const uint8_t alphabet[][5]={
{126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
{127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
{0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
{127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
{62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
{63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
{3,4,120,4,3},{97,81,73,69,67},
{62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
{24,20,18,127,16},{39,69,69,69,57},{62,73,73,73,50},{1,113,9,5,3},
{54,73,73,73,54},{38,73,73,73,62},
{64,48,8,6,1},{8,8,8,8,8},{8,8,62,8,8},{0,65,34,20,8},{0,0,95,0,0},
{0,0,0,0,0}};
constexpr C ink=0x0845,cream=0xffdb,gold=0xfe89,red=0xfac9,blue=0x55ff,mint=0x67f3,shade=0x4211;
const C tint[]={0xfa86,0x65df,0x8f49,0xff05};
const C greens[]={0x08e3,0x3349,0x96ed,0xe7f4};
int length(const char*s){int i=0;while(s[i])i++;return i;}
int glyph(char ch){
 if(ch>='A'&&ch<='Z')return ch-'A';
 if(ch>='0'&&ch<='9')return ch-'0'+26;
 return ch=='/'?36:ch=='-'?37:ch=='+'?38:ch=='>'?39:ch=='!'?40:41;
}
void dot(int x,int y,C c){if(unsigned(x)<W&&unsigned(y)<H)pixels[y*W+x]=c;}
void rect(int x,int y,int w,int h,C c){
 for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)dot(i,j,c);
}
void print(int x,int y,const char*s,C c=cream,int scale=1){
 for(;*s;s++,x+=6*scale)for(int i=0;i<5;i++)for(int j=0;j<7;j++)
  if(alphabet[glyph(*s)][i]>>j&1)rect(x+i*scale,y+j*scale,scale,scale,c);
}
void center(int x,int y,const char*s,C c=cream,int z=1){print(x-(length(s)*6-1)*z/2,y,s,c,z);}
const char* num(U v){
 static char str[11];int i=10;
 do{str[--i]='0'+v%10;v/=10;}while(v);
 return str+i;
}
void box(int x,int y,int w,int h){
 rect(x-1,y-1,w+2,h+2,ink);rect(x,y,w,h,gold);rect(x+1,y+1,w-2,h-2,ink);
 rect(x+3,y+3,w-6,h-6,shade);rect(x+4,y+4,w-8,h-8,ink);
 for(int dx=0;dx<w;dx+=w-3)for(int dy=0;dy<h;dy+=h-3)rect(x+dx,y+dy,3,3,cream);
}
void spark(int x,int y,int r,C c){
 rect(x-r,y,r*2+1,1,c);rect(x,y-r,1,r*2+1,c);dot(x,y,cream);
}
void sprite(int k,int x,int foot,bool flip,bool flash=false,int setting=world){
 bool food=setting!=0;
 auto src=beast+S*S*k;
 auto index=foodIdx+S*S*k;
 auto pixel=[&](int offset){
  if(setting>=2){int id=slotFor(setting,k);return guestsPal[id*256+guestsIdx[id*S*S+offset]];}
  return food?foodPal[k*256+index[offset]]:src[offset];};
 if(food||green||arena())for(int j=0;j<S;j++)for(int i=0;i<S;i++)if(pixel(j*S+i)){int u=x-S/2+(flip?S-1-i:i),v=foot-S+j;rect(u-1,v-1,3,3,green?cream:food?cream:0xe619);}
 for(int j=0;j<S;j++)for(int i=0;i<S;i++){
  C p=pixel(j*S+i);if(p){if(green){int l=(p>>11)*6+((p>>5)&63)*5+(p&31)*2;p=l<144?ink:l<215?shade:l<315?mint:cream;}dot(x-S/2+(flip?S-1-i:i),foot-S+j,flash?cream:p);}
 }
}
void logo(const char*s,int mid,int y,int z){
 int x=mid-(length(s)*(6*z+1)-z-1)/2;
 for(int pass=0;pass<3;pass++)
 for(int a=0;s[a];a++)for(int i=0;i<5;i++)for(int j=0;j<7;j++)
 if(alphabet[glyph(s[a])][i]>>j&1){
  int u=x+a+(6*a+i)*z+(6-j)/2,v=y+j*z;
  if(pass==0)rect(u-2,v-2,z+5,z+7,ink);
  if(pass==1)rect(u,v+2,z,z+1,0xa186);
  if(pass==2){rect(u,v,z,z,j<3?cream:j<5?gold:0xfbe8);
   if(j==0||!(alphabet[glyph(s[a])][i]>>(j-1)&1))rect(u,v,z,1,0xffff);}
 }
}
void hud(int side){
 Fighter &f=team[side];int w=W/2-12,x=side?W-w-5:5;
 if(duo)print(x,2,side?"P2":"P1",gold);
 print(x+18*duo,2,f.name);print(x+w-30,2,element[f.e],tint[f.e]);
 rect(x,11,w-42,4,shade);rect(x,11,(w-42)*f.life/f.hp,4,f.life*3<f.hp?red:mint);
 for(int j=0;j<3;j++)spark(x+w-39+6*j,13,2,j<f.gems?gold:shade);
 print(x+w-18,10,num(f.life));
}
void fight(){
 hud(0);hud(1);int mid=W/2;
 rect(mid-1,1,2,15,shade);
 for(int i=0;i<2;i++){
  int x=i?W*3/4:W/4,d=i?-1:1;
  bool impact=phase&&fx!=2&&age>=4&&age<10;
  if(phase&&fx!=2&&i==who&&age<10)x+=d*(age<5?age:10-age)*5;
  if(impact&&i!=who)x-=d*6;
  rect(x-S/3,ground-1,S*2/3,3,ink);
  int hop=team[i].worldId&&phase&&i==who&&fx!=2&&age<10?age*(10-age)/3:0;
  sprite(team[i].kind,x,ground-((tick/9+i)%2)-hop,i,impact&&i!=who&&age<6,team[i].worldId);
  if(team[who].worldId&&phase&&fx!=2&&i!=who&&age>=4&&age<14){
   const C crumb[]={0x92c5,gold,0xff47,blue,cream,cream,red,0xff43};
   for(int j=0;j<9;j++){
    int u=x+(j-4)*(age-2),v=ground-S/2-(age-4)*(14-age)*(1+j%3)/2;
    rect(u,v,4,4,ink);rect(u,v,3,3,team[who].worldId==1?crumb[team[who].kind]:accents[team[who].worldId]);
   }
  }
  if(phase&&blocked[i]){
   for(int j=-19;j<=19;j++){
    int u=x+d*(S/2+2-j*j/38);
    rect(u,ground-28+j,3,1,blue);dot(u+1,ground-28+j,cream);
   }
  }
  if(phase&&fx!=2&&i!=who&&age>=4){
   int cy=ground-S/2;
   C c=fx?tint[team[who].e]:gold;
   if(fx&&age<15){
    int e=team[who].e;
    for(int n=-3;n<=3;n++){
     int reach=(age-3)*(5+(n*n%5));
     if(reach>S-1)reach=S-1;
     for(int j=0;j<reach;j++){
      int u=x+n*9,v=ground-j;
      if(e==0)u+=(j/5+age+n*8)%5-2;
      if(e==1){u+=(j/3+age)%9-4;v=ground-S+j;}
      if(e==2){u-=n*j/32;if(j%9==4)rect(u-4,v,9,2,c);}
      if(e==3){u+=((j/6*31+age/2)%15)-7;v=ground-S+j;}
      rect(u-2,v,4,1,c);dot(u,v,cream);
     }
    }
   }
   if(age<12){
    for(int j=-24;j<=24;j++){
     int dx=j*d,dy=j;
     if(fx&&team[who].e==3)dx=(j*7&15)-8;
     rect(x+dx,cy+dy,4,1,c);dot(x+dx+1,cy+dy,cream);
    }
    for(int j=0;j<16;j++)spark(x+(int(j*43%17)-8)*(age-3)/2,cy+(j*29%19-9)*(age-3)/2,2,c);
   }
   int y=cy-age;
   rect(x-21,y-2,42,11,ink);center(x,y,num(damage),critical?gold:cream);
  }
 }
 if(stage){
  const char* places[]={"","I  MOON GATE","II  CLOISTER","III  CRYPT","IV  FROST","V  ECLIPSE"};
  rect(mid-41,H-25,82,10,ink);const char* stops[]={"","I  DINER","II  ORCHARD","III  STORE","IV  SUNSET","V  FAIR"};
  center(mid,H-24,world>=2?courses[world-2][stage-1]:world==1?stops[stage]:places[stage],gold);
 }
 if(duo){
  char s[]="ROUND 1  0-0";s[6]+=bout-1;s[9]+=score[0];s[11]+=score[1];
  rect(mid-41,H-25,82,10,ink);center(mid,H-24,s,gold);
 }
 int y=H-10;
 if(!phase&&duo){
  rect(mid-1,H-12,2,11,shade);
  for(int i=0;i<2;i++){
   int x=W*(2*i+1)/4;
   if(pick[i]>=0){rect(x-30,H-13,60,12,mint);center(x,y,"READY!",ink);}
   else if(notice&&unready==i)center(x,y,"NEEDS 3 GEMS",gold);
   else if(W==240)center(x,y,i?"J HIT K SPC L GRD":"A HIT S SPC D GRD",cream);
   else center(x,y,i?"J HIT  K SPCL  L GUARD":"A HIT  S SPCL  D GUARD",cream);
  }
 }else if(!phase){
  if(notice)center(mid,y,"SPECIAL NEEDS 3 GEMS",gold);
  else for(int j=0;j<3;j++){
   int x=W*(2*j+1)/6;
   const char* labels[]={"A HIT","S SPECIAL","D GUARD"};
   if(chosen==j)rect(x-W/6+2,H-13,W/3-4,12,gold);
   center(x,y,labels[j],chosen==j?ink:j==1&&team[0].gems<3?blue:cream);
  }
 }else{
  print(5,y,team[who].name,gold);center(mid,y,fx==1?(moveName(team[who])):fx==2?"GUARD":"STRIKE");
  if(critical)print(W-36,y,"CRIT!",red);else if(fx!=2&&blocked[1-who])print(W-36,y,"BLOCK",blue);
 }
}
void draw(){
 int m=W/2,h=H/2;
 rect(0,0,W,H,ink);
 int a=arena();
 int shown=scene==Picker?selection:world;
 if(shown>=2){
  int stageMap[]={0,1,2,4,3};
  int bg=(shown-2)*5+(shown==5?a:stageMap[a]);
  for(int i=0;i<B*W;i++)pixels[Y*W+i]=sceneryPal[bg*256+sceneryIdx[bg*W*B+i]];
 }else if(shown==1){
  const int scenes[]={0,1,2,1,3};
  int p=scene==Home?1:scenes[a];
  for(int i=0;i<B*W;i++){
   C color=countryPal[p*256+countryIdx[p*B*W+i]];
   if(a==3)color=(color&0xf800)|((color&0x7c0)>>1)|((color&30)>>1);
   pixels[Y*W+i]=color;
  }
 }else for(int i=0;i<B*W;i++)pixels[Y*W+i]=keep[a*B*W+i];
 if(scene==Fight)rect(0,0,W,18,ink);
 // Reserve the darkest and brightest greens for the duellists.
 if(green&&(scene==Fight||scene==Profile||scene==Album||scene==Result)){
  for(int y=Y+4;y<ground;y++)for(int x=W/12;x<W-W/12;x++){
   int d=x>m?x-m:m-x;
   if(d<W/12)continue;
   C &p=pixels[y*W+x];
   int l=(p>>11)*6+((p>>5)&63)*5+(p&31)*2;
   if(d<W/8||d>W*3/8){if(l<50||l>455)continue;}
   p=l<194?shade:0x9670;
  }
 }
 for(int i=0;i<25;i++){
  int x=(i*73+tick/3)%W,y=ground-(tick/2+i*47)%(B*3/4);
  if((tick+i*17)%45<4)spark(x,y,2,gold);else dot(x,y,gold);
 }
 int bob=(tick/9)%2;
 if(scene==Picker){
  center(m,4,previous==Home?"CHOOSE YOUR WORLD":"CHOOSE RIVAL WORLD",accents[selection]);
  int bx=W-132;
  box(bx,h-46,125,92);
  for(int j=0;j<6;j++){
   int y=h-38+14*j;
   if(j==selection)rect(bx+5,y-2,115,11,accents[j]);
   print(bx+9,y,num(j+1),j==selection?ink:accents[j]);
   print(bx+22,y,titles[j],j==selection?ink:cream);
  }
  sprite((tick/40)%8,bx/2,ground-bob,false,false,selection);
  center(m,H-10,"1-6 PICK    A/D VIEW    ENTER CHOOSE");
 }else if(scene==Home){
  center(m,4,titles[world],accents[world]);
  sprite(0,S/2+2,ground-bob,false);sprite(1,W-S/2-2,ground-1+bob,true);
  logo("BARCODE",m,Y+9,W==240?3:4);logo("QUEST",m,Y+(W==240?36:43),W==240?4:5);
  box(m-48,ground-7,96,19);center(m,ground-1,notice?"ROSTER EMPTY":"> ENTER START",bob?cream:gold);
  center(m,H-10,"W WORLDS  2 DUEL  R LIST  H HELP  C RGB",mint);
#ifdef ZERO
  if(world==1){
   print(5,4,online==1?"O NET ON":"O NET OFF",gold);
   if(online==2){
    box(m-139,h-33,278,66);
    center(m,h-22,"SEND PRODUCT CODES TO OPEN FOOD FACTS",gold);
    center(m,h-7,"FOR FOOD MATCHES THIS SESSION");
    center(m,h+10,"Y ENABLE    N STAY OFFLINE",mint);
   }
  }
#endif
 }else if(scene==Scan||scene==Gate){
  center(m,4,duo?scene==Scan?"- PLAYER 1 SUMMON -":"- PLAYER 2 SUMMON -":scene==Scan?"- SUMMON CHAMPION -":"- SUMMON RIVAL -",gold);
  box(m-87,h-30,174,58);
  if(!used){
   for(int i=0;i<115;i++)if(((i*i*17+i*3)>>2)&4)rect(m-57+i,h-21,1,20,cream);
   rect(m-67,h-21+tick%19,134,2,red);
  }else center(m,h-15,input+(used>26?used-26:0));
  const char* prompt=W==240?"ENTER SCAN U173":"ENTER OPEN CAMERA";
  const char* err=W==240?"CHECK U173 / I2C OR CODE":"CHECK CAMERA OR CODE";
  center(m,h+8,overflow?"TOO LONG - DEL TO CLEAR":notice?err:reading?(W==240?"U173 SCANNING":"OPENING CAMERA"):used?"ENTER TO SUMMON":prompt,gold);
  rect(m-79,h+31,158,13,ink);
  if(scene==Gate&&!reading&&!used){
   print(m-74,h+34,"W RIVAL",accents[guest]);print(m-20,h+34,titles[guest]);
  }else center(m,h+34,reading?"ENTER CANCEL":"OR TYPE DIGITS",cream);
  center(m,H-10,scene==Gate&&!duo?"T TOWER     X RANDOM":"X RANDOM    ESC BACK",mint);
 }else if(scene==Profile||scene==Album){
  Fighter f=scene==Album?summon(book.seeds[pos]):team[0];
  center(m,4,scene==Album?"- ROSTER -":duo?"- PLAYER 1 -":"- CHAMPION -",gold);
  if(scene==Album){print(5,4,num(pos+1));print(24,4,"/");print(32,4,num(book.count));}
  sprite(f.kind,W/4-3,ground-bob,false);
  int x=m-10;box(x,h-42,124,87);
  center(x+62,h-34,f.name,f.rare?gold:cream,2);
  print(x+9,h-14,typeName(f),mint);print(x+78,h-14,element[f.e],tint[f.e]);
  rect(x+9,h-4,106,1,shade);
  print(x+9,h+2,"HP    AT   DF   SP",gold);
  print(x+9,h+13,num(f.hp));print(x+45,h+13,num(f.at));print(x+75,h+13,num(f.df));print(x+105,h+13,num(f.sp));
  center(x+62,h+29,moveName(f),tint[f.e]);
  if(f.rare){rect(W/4-24,ground,43,10,ink);center(W/4-3,ground+1,"RARE!",gold);}
  center(m,H-10,scene==Album?"A/D BROWSE    ENTER PICK":duo?"ENTER THEN PASS TO PLAYER 2":"ENTER CHALLENGE    ESC HOME");
 }else if(scene==Fight)fight();
 else if(scene==Result&&duo){
  int w=score[0]+score[1]&&team[1].life?1:0;bool over=score[w]==2;
  center(m,4,"- DUEL -",gold);
  sprite(team[w].kind,W/4-4,ground-bob,false,false,team[w].worldId);
  box(m-12,h-36,126,76);int x=m+51;
  center(x,h-26,w?"PLAYER 2":"PLAYER 1",gold,2);
  char s[]="WINS ROUND 1",t[]="ROUNDS  0-0";
  s[11]+=bout-1;t[8]+=score[0];t[10]+=score[1];
  center(x,h-3,over?"WINS THE DUEL!":s);
  center(x,h+10,t);
  if(over){
   int n=length(num(tally[0]));
   print(x-42,h+25,"DUELS WON",mint);print(x+18,h+25,num(tally[0]),mint);
   print(x+18+6*n,h+25,"-",mint);print(x+24+6*n,h+25,num(tally[1]),mint);
  }
  center(m,H-10,over?"R REMATCH    ENTER NEW PLAYER 2":"ENTER NEXT ROUND");
 }else if(scene==Result){
  bool won=team[0].life;
  center(m,4,stage?titles[world]:"- DUEL -",gold);
  sprite(team[!won].kind,W/4-4,ground-bob,false,false,team[!won].worldId);
  box(m-12,h-36,126,76);int x=m+51;
  center(x,h-26,won?(stage==5?"CROWNED":"VICTORY"):"DEFEAT",won?gold:red,2);
  print(x-46,h-3,"WINS");print(x-9,h-3,num(book.wins));
  print(x-46,h+9,stage?"FLOOR":"LEVEL");print(x-9,h+9,num(stage?stage:1+book.wins/3));
  center(x,h+24,stage?"R RESTART":"R REMATCH",mint);
  center(m,H-10,stage&&stage<5&&won?"ENTER NEXT FLOOR":"ENTER NEW RIVAL");
 }else{
  center(m,4,"- FIELD GUIDE -",gold);box(m-109,h-46,218,94);
  center(m,h-38,"FIRE > WOOD > VOLT > WATER > FIRE",mint);
  center(m,h-27,"A HIT   D GUARD   BOTH +1 GEM");
  center(m,h-16,"S SPECIAL   3 GEMS   DOUBLE HIT");
  center(m,h-5,"GUARD FIRST   TAKE HALF DAMAGE");
  center(m,h+6,"BEAT FIVE FLOORS FOR A CROWN",gold);
  center(m,h+17,"2P DUEL   ASD / JKL   BEST OF 3",blue);
  print(m-77,h+32,"BEST");print(m-45,h+32,num(book.best));print(m+6,h+32,"CROWNS");print(m+52,h+32,num(book.crowns));
  center(m,H-10,"ENTER RETURN");
 }
 if(green)for(int i=0;i<W*H;i++){
  C c=pixels[i];int l=(c>>11)*6+((c>>5)&63)*5+(c&31)*2;
  pixels[i]=greens[(l>104)+(l>226)+(l>388)];
 }
}
extern "C" {
C* render(){draw();return pixels;}
void step(){advance();}
void press(int k){key(k);}
void palette(int g){green=g;}
void randomize(U s){dice.s=s|1;}
int scanning(){return reading;}
int audioEvent(){int i=sound;sound=0;return i;}
int submitCode(const unsigned char* bytes,int n){
 if(!reading||!bytes||n<1||n>8000)return 0; // the largest QR code holds 7089 digits
 while(n&&(bytes[n-1]==13||bytes[n-1]==10))--n;
 if(!n)return 0;
 U h=2166136261u; // same result as hash(), without copying the text
 for(int i=0;i<n;i++){if(!bytes[i])return 0;h=(h^bytes[i])*16777619u;}
#ifdef ZERO
 if((scene==Gate?guest:world)==1)recordGtin(bytes,n,h|1);
#endif
 accept(h|1);return 1;
}
void failed(){reading=false;notice=45;}
Save* dataPtr(){return &book;}
int dataSize(){return sizeof(book);}
void validate(){
 for(int j=0;j<worldCount;j++){
  Save &b=*worldPtr(j);
  if(b.version!=version||b.count>24)b=Save{version};
  for(unsigned i=0;i<b.count;i++)if(!(b.seeds[i]&1)){b=Save{version};break;}
 }
}
#ifdef ZERO
U lastGtinSeed;
char lastGtin[15];
void recordGtin(const unsigned char* bytes,int n,U seed){
 if(n!=8&&n!=12&&n!=13&&n!=14)return;
 for(int i=0;i<n;i++)if(bytes[i]<'0'||bytes[i]>'9')return;
 for(int i=0;i<n;i++)lastGtin[i]=bytes[i];
 lastGtin[n]=0;lastGtinSeed=seed;
}
const char* pendingGtin(){return lastGtin;}
U takeSeed(){U s=lastGtinSeed;lastGtinSeed=0;return s;}
void applyMatch(U seed,int k){
 if(!seed||k<0||k>=8)return;
 int j=nextKind++%128;
 knownSeeds[j]=seed;knownKinds[j]=k;
 if(scene==Profile||scene==Gate){
  if(team[0].worldId==1&&team[0].seed==seed)dress(team[0],k);
 }
}
#endif
int changed(){int res=dirty;dirty=false;return res;}
int state(){return scene;}
}
}
