/* Run in a new isolated directory. */
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <unistd.h>
#include <sys/stat.h>
typedef uint32_t U;
typedef unsigned char B;
static B ram[4194304]; B saveMemory[512];
#include "profiles.h"
int main(void){
 char work[]="/tmp/otdx-test-XXXXXX";assert(mkdtemp(work)&&chdir(work)==0);
 assert(loadSave());saveMemory[17]=17;assert(storeSave(saveMemory));
 saveMemory[17]=23;assert(storeSave(saveMemory));memset(saveMemory,0,512);
 assert(loadSave()&&saveMemory[17]==23&&ram[0xf3794+17]==23);
 unlockAll=1;assert(loadSave()&&saveMemory[17]==23);
 saveMemory[17]=56;assert(storeSave(saveMemory));
 unlockAll=0;assert(loadSave()&&saveMemory[17]==23);
 FILE*f=fopen("YGHE-1.sav","wb");assert(f);fputc(1,f);fclose(f);
 assert(loadSave()&&saveMemory[17]==17&&saveWarning==2);
 Record restored;
 assert(readRecord(0,0,&restored)==1&&restored.data[17]==17);
 assert(readRecord(0,1,&restored)==1&&restored.data[17]==17);
 assert(mkdir("YGHE-1.tmp",0700)==0);
 saveMemory[17]=30;queueSave(100);checkPendingSave(102);
 assert(saveDirty&&saveWarning==1&&saveDue==222);
 assert(rmdir("YGHE-1.tmp")==0);
 saveMemory[17]=99; /* partial, unverified next transaction */
 checkPendingSave(221);assert(saveDirty);
 checkPendingSave(222);assert(!saveDirty&&!saveWarning);
 assert(readRecord(0,0,&restored)==1&&restored.data[17]==30);
 queueSave(UINT32_MAX);checkPendingSave(0);assert(saveDirty);
 checkPendingSave(1);assert(!saveDirty);
 unlockAll=1;assert(loadSave()&&saveMemory[17]==56);
 f=fopen("YGHE-1-mods.sav","wb");assert(f);fclose(f);
 f=fopen("YGHE-1-mods.bak","wb");assert(f);fclose(f);
 assert(!loadSave());
 for(int m=0;m<2;m++)for(int k=0;k<2;k++){Path p;pathFor(p,m,k);remove(p);}
 assert(chdir("/tmp")==0&&rmdir(work)==0);
 puts("PASS verified retry after blocked writes, timer wrap, reload, game mirror, profile isolation, corrupt primary recovery, dual corruption refusal");
}
