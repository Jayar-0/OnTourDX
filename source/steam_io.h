/* One producer and one consumer per queue. Publish the length and bytes
   together. The worker never touches game state or emulated memory. */
#include <stdatomic.h>
typedef struct {int n; B data[528];} SteamFrame;
typedef struct {atomic_uint head,tail; SteamFrame packet[128];} SteamQueue;
static SteamQueue txSteam,rxSteam;
static atomic_int ioFailed,ioStopping;
static int enqueueSteam(SteamQueue *q,const B *data,int n){
 U tail=atomic_load(&q->tail);
 if(tail-atomic_load(&q->head)>=128||n<=0||n>528)return 0;
 SteamFrame *f=&q->packet[tail%128];
 f->n=n;memcpy(f->data,data,n);atomic_store(&q->tail,tail+1);return 1;
}
static int dequeueSteam(SteamQueue *q,B *data){
 U head=atomic_load(&q->head);
 if(head==atomic_load(&q->tail))return 0;
 SteamFrame *f=&q->packet[head%128];int n=f->n;
 memcpy(data,f->data,n);atomic_store(&q->head,head+1);return n;
}
static int receiveSteam(B *in){
 DXMessage *m=NULL;
 int got=st.receive(st.messages,DX_CHANNEL,&m,1);
 if(got!=1)return got<0?-1:0;
 int n=m->bytes;
 if(n<16||n>528||st.getID(m->identity)!=st.friendID)n=-2;
 else memcpy(in,m->data,n);
 st.release(m);return n;
}
static int serviceSteam(int callbacks){
 B data[528];int n;
 while((n=dequeueSteam(&txSteam,data)))
  if(st.send(st.messages,st.identity,data,n,9,DX_CHANNEL)!=1)return 0;
 if(callbacks)st.pump();
 for(int i=0;i<16;i++){
  n=receiveSteam(data);
  if(!n)break;
  if(n==-1||(n>0&&!enqueueSteam(&rxSteam,data,n)))return 0;
 }
 return 1;
}
#ifdef _WIN32
static HANDLE ioSteam;
static DWORD WINAPI steamWorker(void *arg){
 U last=GetTickCount()-16;
 while(!atomic_load(&ioStopping)){
  U now=GetTickCount();int callbacks=now-last>=16;
  if(callbacks)last=now;
  if(!serviceSteam(callbacks)){atomic_store(&ioFailed,1);break;}
  Sleep(2);
 }
 return 0;
}
static void startSteamIO(void){
 if(!st.role||!net.ready||ioSteam)return;
 atomic_store(&ioStopping,0);atomic_store(&ioFailed,0);
 atomic_store(&txSteam.head,0);atomic_store(&txSteam.tail,0);
 atomic_store(&rxSteam.head,0);atomic_store(&rxSteam.tail,0);
 ioSteam=CreateThread(NULL,0,steamWorker,NULL,0,NULL);
}
static void stopSteamIO(void){
 if(!ioSteam)return;
 atomic_store(&ioStopping,1);
 WaitForSingleObject(ioSteam,INFINITE);CloseHandle(ioSteam);ioSteam=NULL;
}
#else
static int ioSteam;
static void stopSteamIO(void){ioSteam=0;}
#endif
