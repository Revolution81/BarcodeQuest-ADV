#include "engine.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace quest;
int main(){
 key(13);key(13);
 assert(!submitCode((const unsigned char*)"ab\0c",4));
 assert(!submitCode((const unsigned char*)"x",99));
 assert(submitCode((const unsigned char*)"1234\r\n",6));
 assert(team[0].seed==hash("1234"));
 printf("%s %u %d %d\n",team[0].name,team[0].seed,team[0].kind,team[0].hp);
 key(13);key(13);key(13);assert(!submitCode((const unsigned char*)"321",3));
 key(13);assert(submitCode((const unsigned char*)"321",3));
 assert(scene==Fight&&team[1].seed==hash("321"));
 // Long QR codes work, and match hash() at every length
 static char text[8002];
 for(int n:{1,95,96,97,98,99,300,2953,7089,8000}){
  for(int i=0;i<n;i++)text[i]=33+(i*7+n)%90;
  text[n]=0;
  scene=Scan;clearEntry();key(13);assert(submitCode((const unsigned char*)text,n));
  assert(scene==Profile&&team[0].seed==hash(text));
 }
 scene=Scan;clearEntry();key(13);assert(!submitCode((const unsigned char*)text,8001)&&scene==Scan);
}
