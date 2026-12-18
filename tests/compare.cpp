#include "engine.h"
#include <cassert>
#include <cstdio>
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
}
