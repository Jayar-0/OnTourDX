/* GameNetworkingSockets flat C API, LibV12, x64. Optional, loaded on demand. */
#ifdef _WIN32
static HMODULE netLib;
#define NETSYM(s) GetProcAddress(netLib,s)
#else
#include <dlfcn.h>
static void *netLib;
#define NETSYM(s) dlsym(netLib,s)
#endif
typedef struct {U key,type;void (*fn)(void*);} NetOption;
typedef struct {void *data;int size;} NetMessage;
static struct {
 void *api;U listen,conn,role,up,error,ready,sent,received;
 char key[32];
 _Bool (*init)(void*,char*);
 void (*kill)(void);
 void *(*lib)(void);
 U (*listenIP)(void*,void*,int,NetOption*);
 U (*connectIP)(void*,void*,int,NetOption*);
 int (*accept)(void*,U);
 _Bool (*close)(void*,U,int,const char*,_Bool);
 _Bool (*endListen)(void*,U);
 void (*poll)(void*);
 int (*send)(void*,U,const void*,U,int,void*);
 int (*recv)(void*,U,NetMessage**,int);
 void (*release)(NetMessage*);
 _Bool (*info)(void*,U,void*);
} net;
#if defined(_WIN32) || defined(DX_STEAM_TEST)
#include "steam_peer.h"
#endif
static void netStop(void){
#if defined(_WIN32) || defined(DX_STEAM_TEST)
 if(st.role){stopSteamIO();if(net.ready)steamSend(255,NULL,0);steamReset();memset(&net,0,sizeof net);return;}
#endif
 if(net.api){
  if(net.conn)net.close(net.api,net.conn,1000,"Exit",0);
  if(net.listen)net.endListen(net.api,net.listen);
  net.kill();
 }
 memset(&net,0,sizeof net);
}
static void netEvent(void *event){
 U id;memcpy(&id,event,4);
 if(!net.api||!net.listen||net.conn==id)return;
 U info[256]={0};
 if(net.info(net.api,id,info)&&info[44]==1){
  if(!net.conn&&net.accept(net.api,id)==1)net.conn=id;
  else net.close(net.api,id,1001,"Busy",0);
 }
}
static int netStart(int role,const char *ip,const char *key){
 netStop();
 if(!key||strlen(key)<8||strlen(key)>30)return 0;
 unsigned a,b,c,d;char extra;
 if(role==2&&(sscanf(ip,"%3u.%3u.%3u.%3u%c",&a,&b,&c,&d,&extra)!=4||a>223||!a||b>255||c>255||d>255))return 0;
 if(!netLib){
#ifdef _WIN32
 wchar_t file[1024];DWORD len=GetModuleFileNameW(NULL,file,980);
 if(!len||len>=980||!wcsrchr(file,L'\\'))return 0;
 wcscpy(wcsrchr(file,L'\\')+1,L"network\\GameNetworkingSockets.dll");
 netLib=LoadLibraryExW(file,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
#else
 netLib=dlopen("libGameNetworkingSockets.so",RTLD_NOW);
#endif
 }
 if(!netLib)return 0;
#define LOOK(f,s) if(!(net.f=(void*)NETSYM(s)))return 0
#define API(f,s) LOOK(f,"SteamAPI_ISteamNetworkingSockets_" #s)
 LOOK(init,"GameNetworkingSockets_Init");LOOK(kill,"GameNetworkingSockets_Kill");
 LOOK(lib,"SteamNetworkingSockets_LibV12");LOOK(release,"SteamAPI_SteamNetworkingMessage_t_Release");
 API(listenIP,CreateListenSocketIP);API(connectIP,ConnectByIPAddress);API(accept,AcceptConnection);
 API(close,CloseConnection);API(endListen,CloseListenSocket);API(poll,RunCallbacks);
 API(send,SendMessageToConnection);API(recv,ReceiveMessagesOnConnection);API(info,GetConnectionInfo);
#undef LOOK
#undef API
 char err[1024]={0};if(!net.init(NULL,err))return 0;
 net.api=net.lib();if(!net.api){net.kill();return 0;}
 net.role=role;strcpy(net.key,key);
 B addr[18]={[10]=255,[11]=255,[16]=0x56,[17]=0x6a};
 NetOption opt={201,5,netEvent};
 if(role==1)net.listen=net.listenIP(net.api,addr,1,&opt);
 else{addr[12]=a;addr[13]=b;addr[14]=c;addr[15]=d;net.conn=net.connectIP(net.api,addr,1,&opt);}
 if(!net.conn&&!net.listen){netStop();return 0;}
 return 1;
}
static void netPut(U type,const void *data,U n){
#if defined(_WIN32) || defined(DX_STEAM_TEST)
 if(st.role){steamSend(type,data,n);return;}
#endif
 if(!net.up||net.error||n>512)return;
 B buf[520]={'D','X',1,type};if(n)memcpy(buf+4,data,n);
 if(net.send(net.api,net.conn,buf,n+4,9,NULL)!=1)net.error=1;
 else net.sent++;
}
static int netGet(B *buf){
 if(!net.api||net.error)return 0;
#if defined(_WIN32) || defined(DX_STEAM_TEST)
 if(st.role)return steamRead(buf);
#endif
 net.poll(net.api);
 if(!net.conn)return 0;
 U info[256]={0};
 if(!net.info(net.api,net.conn,info)||info[44]>=4){net.error=1;return 0;}
 if(info[44]!=3)return 0;
 if(!net.up){net.up=1;if(net.role==2)netPut(1,net.key,32);}
 NetMessage *msg=NULL;
 if(net.recv(net.api,net.conn,&msg,1)!=1)return 0;
 int n=msg->size;
 if(n>=4&&n<=516)memcpy(buf,msg->data,n);else net.error=1;
 net.release(msg);
 if(net.error||memcmp(buf,"DX\1",3)){net.error=1;return 0;}
 net.received++;
 if(!net.ready){
  if(net.role==1&&n==36&&buf[3]==1&&!memcmp(buf+4,net.key,32)){net.ready=1;netPut(2,NULL,0);}
  else if(net.role==2&&n==4&&buf[3]==2)net.ready=1;
  else net.error=1;
  return 0;
 }
 return n;
}
