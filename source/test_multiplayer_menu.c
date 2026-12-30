#include <wchar.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>
typedef unsigned U,WPARAM,COLORREF;
typedef unsigned char B;
typedef uint64_t PeerID;
typedef int HWND,HDC;
typedef void *HANDLE;
typedef size_t SIZE_T;
typedef struct {long long QuadPart;} LARGE_INTEGER;
#define QueryPerformanceCounter(t) ((t)->QuadPart=333)
#define GetCurrentProcessId() 1
#define OpenClipboard(h) 0
#define GetClipboardData(x) NULL
#define GlobalLock(x) NULL
#define GlobalSize(x) 0
#define GlobalUnlock(x) (void)0
#define CloseClipboard() (void)0
#define CP_UTF8 0
#define MultiByteToWideChar(a,b,s,c,d,n) mbstowcs(d,s,n)
#define WideCharToMultiByte(a,b,s,c,d,n,e,f) wcstombs(d,s,n)
enum {SOFT,WHITEISH,CELL,REDDX,PANEL,MINT,GOLD,EDGE_COL};
#define RGB(r,g,b) 0
#define label(...) (void)0
#define heading(...) (void)0
#define disc(...) (void)0
#define rectFill(...) (void)0
#define focusRing(...) (void)0
static int hot,guest,selected,seen[128];
static void addTarget(int k,int x,int y,int w,int h){
 if(!k)return;
 assert(k>=112&&k<=125&&!seen[k]&&x>=232&&x+w<=1096&&y>=110&&y+h<609);seen[k]=1;
}
#define button(dc,k,x,y,w,h,s,t) addTarget(k,x,y,w,h)
static int count(void*p,int f){return 7;}
static PeerID at(void*p,int i,int f){return i+30;}
static const char*name(void*p,PeerID id){return "guitar";}
static void pump(void){}
static struct {void*friends,*messages;int(*count)(void*,int);PeerID(*at)(void*,int,int);const char*(*name)(void*,PeerID);void(*pump)(void);}st={0,0,count,at,name,pump};
static struct {void *api;int ready,error;}net;
static wchar_t*steamLoad(){st.messages=&net;return NULL;}
static int steamBegin(int r,PeerID id,PeerID t){assert(r==1&&id==35);net.api=&net;return 1;}
static int netStart(int r,char*ip,char*code){assert(r==2&&!strcmp(ip,"10.1.2.3")&&!strcmp(code,"code9876"));net.api=&net;return 1;}
static void netStop(){memset(&net,0,sizeof net);}
static void netGet(B*b){net.ready=1;}
#include "netdialog.h"
static void show(){memset(seen,0,sizeof seen);onlinePage(1);}
int main(){
 show();assert(seen[112]&&seen[114]);onlineAction(112);show();assert(seen[120]&&!seen[119]);
 onlineAction(120);show();assert(!seen[120]&&seen[119]&&!seen[118]);
 onlineAction(116);onlineAction(123);show();assert(seen[125]&&!seen[124]);netTick();assert(net.ready);
 onlineAction(125);onlineAction(114);show();assert(seen[121]&&seen[122]);
 onlineAction(121);for(char*p="10.1.2.3";*p;p++)entryChar(*p);
 onlineAction(122);onlineAction(124);assert(!net.api);
 onlineAction(122);for(char*p="code9876";*p;p++)entryChar(*p);
 onlineAction(124);netTick();assert(net.ready&&guest);onlineAction(125);assert(!room[0]&&!net.api);
 puts("PASS Steam page, friend selection, host, disconnect, Direct IP, short room rejection, join, target bounds");
}
