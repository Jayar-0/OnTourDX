/* Run in a new isolated directory. */
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <unistd.h>
typedef uint32_t U;
typedef unsigned char B;
static B ram[4194304]; B saveMemory[512];
#include "profiles.h"
int main(void){
 char work[]="/tmp/otdx-test-XXXXXX";assert(mkdtemp(work)&&chdir(work)==0);
 assert(loadSave());saveMemory[17]=17;assert(storeSave());
 saveMemory[17]=23;assert(storeSave());memset(saveMemory,0,512);
 assert(loadSave()&&saveMemory[17]==23&&ram[0xf3794+17]==23);
 unlockAll=1;assert(loadSave()&&saveMemory[17]==23);
 saveMemory[17]=56;assert(storeSave());
 unlockAll=0;assert(loadSave()&&saveMemory[17]==23);
 FILE*f=fopen("YGHE-1.sav","wb");assert(f);fputc(1,f);fclose(f);
 assert(loadSave()&&saveMemory[17]==17&&saveWarning==2);
 unlockAll=1;assert(loadSave()&&saveMemory[17]==56);
 f=fopen("YGHE-1-mods.sav","wb");assert(f);fclose(f);
 f=fopen("YGHE-1-mods.bak","wb");assert(f);fclose(f);
 assert(!loadSave());
 for(int m=0;m<2;m++)for(int k=0;k<2;k++){Path p;pathFor(p,m,k);remove(p);}
 assert(chdir("/tmp")==0&&rmdir(work)==0);
 puts("PASS reload, game mirror, profile isolation, corrupt primary recovery, dual corruption refusal");
}
