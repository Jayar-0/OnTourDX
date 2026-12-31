/* Optional private two-person test. SteamNetworkingMessages flat x64 API.
   Each side explicitly selects the other. No public lobbies or discovery. */
typedef uint64_t PeerID;
enum { DX_CHANNEL=27222, DX_TEST_APP=480 };
typedef struct {void *data;int bytes;U conn;unsigned char identity[136];} DXMessage;
static struct {
 void *friends,*messages;
 PeerID friendID,localToken,remoteToken;
 U role,start,lastIn,lastOut;
 B identity[136];
 int (*init)(char*);
 void (*shutdown)(void),(*pump)(void);
 void *(*getFriends)(void),*(*getMessages)(void),*(*getUtils)(void);
 U (*appID)(void*);
 int (*count)(void*,int);
 PeerID (*at)(void*,int,int);
 const char *(*name)(void*,PeerID);
 _Bool (*isFriend)(void*,PeerID,int);
 void (*setID)(void*,PeerID);
 PeerID (*getID)(const void*);
 int (*send)(void*,const void*,const void*,U,int,int);
 int (*receive)(void*,int,DXMessage**,int);
 void (*release)(DXMessage*);
 _Bool (*close)(void*,const void*);
} st;
#include "steam_io.h"
static void steamReset(void){
 stopSteamIO();
 if(st.friendID)st.close(st.messages,st.identity);
 st.role=0;st.friendID=0;st.remoteToken=0;
}
static void steamQuit(void){
 steamReset();
 if(st.messages)st.shutdown();
 memset(&st,0,sizeof st);
}
#ifndef DX_STEAM_TEST
static const wchar_t *steamLoad(void){
 if(st.messages)return NULL;
 static HMODULE mod;
 if(!mod){
  wchar_t file[1024];DWORD n=GetModuleFileNameW(NULL,file,980);
  if(!n||n>=980||!wcsrchr(file,L'\\'))return L"Launcher path is too long.";
  wcscpy(wcsrchr(file,L'\\')+1,L"network\\steam_api64.dll");
  mod=LoadLibraryExW(file,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
 }
 if(!mod)return L"Steam runtime missing. Install the complete v1.4.2 update and reopen the launcher.";
#define DX_IMPORT(f,s) if(!(st.f=(void*)GetProcAddress(mod,"SteamAPI_" #s)))return L"Steam runtime mismatch. Reinstall the v1.4.2 update."
 DX_IMPORT(init,InitFlat);DX_IMPORT(shutdown,Shutdown);DX_IMPORT(pump,RunCallbacks);
 DX_IMPORT(getFriends,SteamFriends_v018);DX_IMPORT(getMessages,SteamNetworkingMessages_SteamAPI_v002);
 DX_IMPORT(getUtils,SteamUtils_v011);DX_IMPORT(appID,ISteamUtils_GetAppID);
 DX_IMPORT(count,ISteamFriends_GetFriendCount);DX_IMPORT(at,ISteamFriends_GetFriendByIndex);
 DX_IMPORT(name,ISteamFriends_GetFriendPersonaName);DX_IMPORT(isFriend,ISteamFriends_HasFriend);
 DX_IMPORT(setID,SteamNetworkingIdentity_SetSteamID64);DX_IMPORT(getID,SteamNetworkingIdentity_GetSteamID64);
 DX_IMPORT(send,ISteamNetworkingMessages_SendMessageToUser);
 DX_IMPORT(receive,ISteamNetworkingMessages_ReceiveMessagesOnChannel);
 DX_IMPORT(release,SteamNetworkingMessage_t_Release);DX_IMPORT(close,ISteamNetworkingMessages_CloseSessionWithUser);
#undef DX_IMPORT
 /* Local developer session only. No steam_appid.txt in distributed files. */
 SetEnvironmentVariableW(L"SteamAppId",L"480");
 char err[1024]={0};
 if(st.init(err))return L"Steam did not start. Sign in to desktop Steam, then reopen On Tour DX at the same permission level.";
 void *utils=st.getUtils();
 if(!utils||st.appID(utils)!=DX_TEST_APP||!(st.friends=st.getFriends())||!(st.messages=st.getMessages())){
  st.shutdown();st.messages=NULL;st.friends=NULL;return L"Steam test ID unavailable. Try opening OnTourDX.exe directly while Steam is running.";
 }
 return NULL;
}
#endif
static void steamSend(B type,const void *data,U n){
 if(!st.role||net.error||n>512)return;
 B out[532]={'O','T','D','X',2,type,(B)st.role,0};
 memcpy(out+8,&st.localToken,8);
 if(n)memcpy(out+16,data,n);
 if(ioSteam?!enqueueSteam(&txSteam,out,n+16):st.send(st.messages,st.identity,out,n+16,9,DX_CHANNEL)!=1)net.error=1;
 else{st.lastOut=GetTickCount();net.sent++;}
}
static int steamBegin(U role,PeerID peer,PeerID token){
 if(!st.messages||!peer||!token||!st.isFriend(st.friends,peer,4))return 0;
 st.friendID=peer;st.role=role;st.localToken=token;st.start=st.lastIn=GetTickCount();
 memset(st.identity,0,sizeof st.identity);st.setID(st.identity,peer);
 net.api=st.messages;net.role=role;
 steamSend(1,NULL,0);
 return !net.error;
}
static int steamRead(B *buf){
 if(!ioSteam)st.pump();
 else if(atomic_load(&ioFailed)){net.error=1;return 0;}
 U now=GetTickCount();
 if((!net.ready&&now-st.start>90000)||(net.ready&&now-st.lastIn>60000)){net.error=1;return 0;}
 if(!net.ready&&now-st.lastOut>=1500)steamSend(1,NULL,0);
 if(net.ready&&now-st.lastOut>=3000)steamSend(0,NULL,0);
 for(int tries=0;tries<16;tries++){
  B in[528];int n=ioSteam?dequeueSteam(&rxSteam,in):receiveSteam(in);
  if(n==-2)continue;
  if(n<=0){if(n<0)net.error=1;return 0;}
  if(memcmp(in,"OTDX\2",5)||in[6]!=3-st.role)continue;
  PeerID remote;memcpy(&remote,in+8,8);
  if(!remote||(st.remoteToken&&st.remoteToken!=remote))continue;
  B t=in[5];
  if(t==1&&n==16){
   st.remoteToken=remote;steamSend(2,&remote,8);st.lastIn=now;continue;
  }
  if(t==2&&n==24&&!memcmp(in+16,&st.localToken,8)){
   st.remoteToken=remote;net.ready=net.up=1;st.lastIn=now;return 0;
  }
  if(!net.ready||remote!=st.remoteToken)continue;
  st.lastIn=now;
  if(t==0)continue;
  if(t==255){net.error=1;return 0;}
  if(t!=3&&t!=4&&t!=28&&t!=30)continue;
  memcpy(buf,"DX\1",3);buf[3]=t;memcpy(buf+4,in+16,n-16);net.received++;return n-12;
 }
 return 0;
}
