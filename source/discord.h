/* Local desktop IPC only. No login credentials or file paths. */
#include "app_id.h"
static const wchar_t discordID[]=DX_DISCORD_ID;
static int discordOn=1,discordReady,shareTitle,acceptedDX,rejectedDX;
enum { DX_LAUNCHER=-2, DX_SETTINGS=-3 };
static ULONGLONG sentAtDX;
static char discordTitle[64];
static HANDLE pipeDX=INVALID_HANDLE_VALUE;
static ULONGLONG retryDX,nextDX;
static int lastDX=-1;
static U nonceDX;
static int validID(const wchar_t*s){
 int n=0;while(s[n]){if(s[n]<L'0'||s[n]>L'9'||n>=20)return 0;n++;}
 return n>=16;
}
static int sendDX(U op,const char*s,U len){
 struct {U op,n;char data[4096];} msg;
 if(len>sizeof msg.data)return 0;
 msg.op=op;msg.n=len;memcpy(msg.data,s,len);
 DWORD done=0;return WriteFile(pipeDX,&msg,len+8,&done,0)&&done==len+8;
}
static void closeDX(void){
 if(pipeDX!=INVALID_HANDLE_VALUE)CloseHandle(pipeDX);
 pipeDX=INVALID_HANDLE_VALUE;discordReady=acceptedDX=0;sentAtDX=0;lastDX=-1;nextDX=0;
}
static void pollDX(ULONGLONG now,int song){
 static char buf[16384];static U used;static ULONGLONG opened,check;
 if(!discordOn||!validID(discordID)){closeDX();retryDX=0;rejectedDX=0;return;}
 if(now<check)return;
 check=now+250;
 char cmd[512];
 if(pipeDX==INVALID_HANDLE_VALUE){
  if(now<retryDX)return;
  retryDX=now+5000;
  for(int i=0;i<10;i++){
   wchar_t path[64];swprintf(path,64,L"\\\\.\\pipe\\discord-ipc-%d",i);
   pipeDX=CreateFileW(path,GENERIC_READ|GENERIC_WRITE,0,0,OPEN_EXISTING,SECURITY_SQOS_PRESENT|SECURITY_IDENTIFICATION,0);
   if(pipeDX!=INVALID_HANDLE_VALUE)break;
  }
  if(pipeDX==INVALID_HANDLE_VALUE)return;
  DWORD mode=PIPE_READMODE_BYTE|PIPE_NOWAIT;
  if(!SetNamedPipeHandleState(pipeDX,&mode,NULL,NULL)){closeDX();return;}
  used=0;opened=now;
  int n=snprintf(cmd,sizeof cmd,"{\"v\":1,\"client_id\":\"%ls\"}",discordID);
  if(!sendDX(0,cmd,n))closeDX();
  return;
 }
 DWORD have=0,got=0;
 if(!PeekNamedPipe(pipeDX,NULL,0,NULL,&have,NULL)){closeDX();return;}
 if(have){
  U room=sizeof buf-used-1;
  if(!room||!ReadFile(pipeDX,buf+used,have<room?have:room,&got,NULL)){closeDX();return;}
  used+=got;
  while(used>=8){
   U op,len;memcpy(&op,buf,4);memcpy(&len,buf+4,4);
   if(len>sizeof buf-9){closeDX();return;}
   if(used<len+8)break;
   char c=buf[len+8];buf[len+8]=0;
   if(op==3&&!sendDX(4,buf+8,len)){closeDX();return;}
   if(op==2||(op==1&&strstr(buf+8,"\"ERROR\""))){
    rejectedDX=1;closeDX();retryDX=now+15000;return;
   }
   if(op==1&&strstr(buf+8,"\"SET_ACTIVITY\"")&&sentAtDX){
    acceptedDX=1;sentAtDX=0;rejectedDX=0;
   }
   if(op==1&&strstr(buf+8,"\"READY\""))discordReady=1;
   buf[len+8]=c;used-=len+8;memmove(buf,buf+len+8,used);
  }
 }
 if(!discordReady){if(now-opened>8000)closeDX();return;}
 if(sentAtDX&&now-sentAtDX>10000){closeDX();return;}
 if(sentAtDX||now<nextDX||song==lastDX)return;
 const char*state=song==DX_LAUNCHER?"In the launcher":song==DX_SETTINGS?"Adjusting settings":
                   song>1?discordTitle:song?"Playing a song":"In the menus";
 int n=snprintf(cmd,sizeof cmd,"{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu,\"activity\":{\"type\":0,\"details\":\"On Tour DX\",\"state\":\"%s\"}},\"nonce\":\"%u\"}",GetCurrentProcessId(),state,++nonceDX);
 if(!sendDX(1,cmd,n)){closeDX();return;}
 lastDX=song;acceptedDX=0;sentAtDX=now;nextDX=now+5000;
}
