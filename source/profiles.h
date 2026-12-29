/* Save only a complete verified transaction. Bootstrap runs its own
   blank EEPROM test first. The live YGHE save mirror follows it. */
#include <errno.h>
#include <stdlib.h>
#include <wchar.h>
extern B saveMemory[512];
static int profile,unlockAll,noFail,autoMode,soloView,flipFrets,delayIndex;
static int autoPower,practiceSpeed,customStage,streakHUD;
static const int speedPercent[]={100,90,80,75,60,50};
static int volume[3]={4,4,4};
static int assisted(void){return unlockAll||noFail||autoMode||practiceSpeed||autoPower;}
static int diskEnabled,saveWarning,saveValid,saveDirty;
static U saveDue;
static B verifiedSave[512];
/* A later EEPROM write may start before we can get the last one on disk.
   Only replace this snapshot after the game finishes verification. */
static void queueSave(U now){
 memcpy(verifiedSave,saveMemory,sizeof verifiedSave);
 saveDirty=1;saveDue=now+2;
}
typedef struct {char magic[8];U sum;B data[512];} Record;
static Record previous;
static U saveSum(const B*p){
 U v=2166136261u;for(int i=0;i<512;i++)v=(v^p[i])*16777619u;return v;
}
#ifdef _WIN32
typedef wchar_t Path[640];
static HANDLE profileLock=INVALID_HANDLE_VALUE;
static int pathFor(Path path,int mod,int kind){
 DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",path,530);
 if(!n||n>=530)return 0;
 wcscat(path,L"\\OnTourPC");CreateDirectoryW(path,NULL);
 wcscat(path,L"\\Saves");CreateDirectoryW(path,NULL);
 const wchar_t *ext[]={L"sav",L"bak",L"tmp",L"lock"};
 return swprintf(path+wcslen(path),80,L"\\YGHE-%d%ls.%ls",profile+1,mod?L"-mods":L"",ext[kind])>0;
}
#define diskOpen(p,m) _wfopen(p,L##m)
#define replaceFile(a,b) MoveFileExW(a,b,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)
#else
typedef char Path[640];
static int pathFor(Path path,int mod,int kind){
 return snprintf(path,640,"YGHE-%d%s.%s",profile+1,mod?"-mods":"",((const char*[]){"sav","bak","tmp","lock"})[kind])>0;
}
#define diskOpen(p,m) fopen(p,m)
#define replaceFile(a,b) (rename(a,b)==0)
#endif
static int readRecord(int mod,int kind,Record*r){
 Path p;if(!pathFor(p,mod,kind))return -1;
 FILE*f=diskOpen(p,"rb");if(!f)return errno==ENOENT?0:-1;
 int ok=fread(r,1,sizeof *r,f)==sizeof *r&&fgetc(f)==EOF&&!ferror(f);
 fclose(f);return ok&&!memcmp(r->magic,"DX31YGHE",8)&&r->sum==saveSum(r->data)?1:-1;
}
static int commitRecord(const Record*r,int kind){
 Path p,tmp;if(!pathFor(p,assisted(),kind)||!pathFor(tmp,assisted(),2))return 0;
 FILE*f=diskOpen(tmp,"wb");if(!f)return 0;
 int ok=fwrite(r,1,sizeof *r,f)==sizeof *r&&fflush(f)==0;
 if(fclose(f))ok=0;
 return ok&&replaceFile(tmp,p);
}
static int storeSave(const B *data){
 if(!diskEnabled)return 0;
 Record next={{'D','X','3','1','Y','G','H','E'},0,{0}};
 memcpy(next.data,data,512);next.sum=saveSum(next.data);
 if(saveValid&&memcmp(&previous,&next,sizeof next)==0)return 1;
 if(!commitRecord(saveValid?&previous:&next,1)||!commitRecord(&next,0))return 0;
 previous=next;saveValid=1;return 1;
}
static int loadSave(void){
#ifdef _WIN32
 Path p;if(!pathFor(p,assisted(),3))return 0;
 profileLock=CreateFileW(p,GENERIC_WRITE,0,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 if(profileLock==INVALID_HANDLE_VALUE)return 0;
#endif
 int mod=assisted(),r=readRecord(mod,0,&previous);
 if(r!=1){
  int b=readRecord(mod,1,&previous);
  if(b==1){
   r=1;saveWarning=2;
   /* Restore only the primary under the profile lock. Keep the backup. */
   commitRecord(&previous,0);
  }
  else if(r<0||b<0)return 0;
 }
 if(!r&&mod){
  r=readRecord(0,0,&previous);
  if(r!=1){int backup=readRecord(0,1,&previous);if(backup==1)r=1;else if(r<0||backup<0)return 0;}
 }
 if(r==1){memcpy(saveMemory,previous.data,512);memcpy(ram+0xf3794,previous.data,512);saveValid=1;}
 diskEnabled=1;return 1;
}
static void flushSave(void){
 if(!saveDirty||!diskEnabled)return;
 if(!storeSave(verifiedSave)){saveWarning=1;return;}
 saveDirty=0;
 if(saveWarning==1)saveWarning=0;
}
static void checkPendingSave(U now){
 if(saveDirty&&(int32_t)(now-saveDue)>=0){
  flushSave();
  if(saveDirty)saveDue=now+120;
 }
}
