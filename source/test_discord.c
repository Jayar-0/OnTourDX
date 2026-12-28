/* Linux-only transport double. Uses no Discord account or network. */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
typedef uint32_t DWORD,U;
typedef uint64_t ULONGLONG;
typedef int HANDLE;
#define INVALID_HANDLE_VALUE -1
#define PIPE_NOWAIT 1
#define PIPE_READMODE_BYTE 0
#define CreateFileW(...) 42
#define SetNamedPipeHandleState(...) 1
#define CloseHandle(x) ((void)0)
#define GetCurrentProcessId() 2026ul
static char sent[4097],incoming[128];
static U avail,op;
static int WriteFile(int h,const void *p,U n,DWORD *done,void*z){
 const U *head=p;op=head[0];assert(n==head[1]+8);
 memcpy(sent,(const char*)p+8,n-8);sent[n-8]=0;*done=n;return 1;
}
static int PeekNamedPipe(int h,void*p,int a,void*q,DWORD*n,void*z){*n=avail;return 1;}
static int ReadFile(int h,void*p,U n,DWORD*done,void*z){
 memcpy(p,incoming,n);*done=n;avail-=n;memmove(incoming,incoming+n,avail);return 1;
}

#include "discord.h"
static void incomingFrame(U code,const char*payload){
 U n=strlen(payload);
 assert(8+n<=sizeof incoming);
 memcpy(incoming,&code,4);memcpy(incoming+4,&n,4);
 memcpy(incoming+8,payload,n);avail=8+n;
}
int main(void){
 assert(!validID(L"not a token")&&!validID(L"1234"));
 assert(discordOn&&!shareTitle);
 char id[24];assert(validID(discordID));snprintf(id,sizeof id,"%ls",discordID);
 pollDX(1000,DX_LAUNCHER);assert(op==0&&strstr(sent,id));
 const char*ready="{\"evt\":\"READY\"}";
 incomingFrame(1,ready);U length=avail;
 avail=4;pollDX(1500,DX_LAUNCHER);assert(!discordReady);
 memmove(incoming,incoming+4,length-4);avail=length-4;pollDX(2000,DX_LAUNCHER);
 assert(discordReady&&!acceptedDX&&op==1&&strstr(sent,"In the launcher"));
 incomingFrame(1,"{\"cmd\":\"SET_ACTIVITY\"}");pollDX(2500,0);assert(acceptedDX&&strstr(sent,"In the launcher"));
 incomingFrame(3,"ping");pollDX(3000,0);assert(op==4&&!strcmp(sent,"ping"));
 pollDX(7100,0);assert(strstr(sent,"In the menus"));
 incomingFrame(1,"{\"cmd\":\"SET_ACTIVITY\"}");pollDX(7500,1);
 pollDX(12500,1);assert(strstr(sent,"Playing a song"));
 incomingFrame(1,"{\"cmd\":\"SET_ACTIVITY\"}");pollDX(13000,1);
 strcpy(discordTitle,"Test title");pollDX(18000,2);assert(strstr(sent,"Test title"));
 incomingFrame(1,"{\"evt\":\"ERROR\"}");pollDX(18500,2);assert(rejectedDX&&pipeDX==-1);
 pollDX(20000,0);assert(pipeDX==-1);
 pollDX(34000,0);assert(op==0);
 incomingFrame(1,ready);pollDX(34500,DX_SETTINGS);assert(strstr(sent,"Adjusting settings"));
 pollDX(45000,DX_SETTINGS);assert(pipeDX==-1);
 pollDX(45500,0);assert(op==0);
 discordOn=0;pollDX(46000,0);assert(pipeDX==-1&&!discordReady&&!acceptedDX);
 puts("PASS Discord launcher, split READY, acknowledgement, ping, menus, song, title, retry, timeout and off");
}
