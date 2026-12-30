/* Deterministic flat API doubles. No Steam login or SDK needed. */
#include <string.h>
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
typedef unsigned U;
typedef unsigned char B;
static U now;
static U GetTickCount(void){return now;}
#define DX_STEAM_TEST
#include "direct.h"
typedef struct {B data[528];int size;PeerID from;} Frame;
static Frame queue[2][20];static int a[2],b[2],side;
static void pump(void){}
static int sendPacket(void *api,const void *who,const void *data,U n,int flags,int channel){
 assert(n<=528&&channel==DX_CHANNEL&&flags==9);
 int dest=1-side;Frame*f=&queue[dest][b[dest]++];f->from=side+1;f->size=n;memcpy(f->data,data,n);return 1;
}
static int readPacket(void*api,int channel,DXMessage**out,int cap){
 if(a[side]==b[side])return 0;
 Frame*f=&queue[side][a[side]++];static DXMessage msg;
 msg.data=f->data;msg.bytes=f->size;memcpy(msg.identity,&f->from,8);*out=&msg;return 1;
}
static void releasePacket(DXMessage*m){}
static void set(void*p,PeerID id){memcpy(p,&id,8);}
static PeerID get(const void*p){PeerID id;memcpy(&id,p,8);return id;}
static _Bool known(void*p,PeerID id,int flags){return flags==4&&id==(2-side);}
static _Bool finish(void*p,const void*id){return 1;}
static __typeof__(st) steamState[2];static __typeof__(net) netState[2];
static void swap(int n){
 steamState[side]=st;netState[side]=net;side=n;st=steamState[n];net=netState[n];
}
int main(void){
 B buf[520];now=7;
 for(int i=0;i<2;i++){
  swap(i);st.messages=&now;st.pump=pump;st.send=sendPacket;st.receive=readPacket;
  st.setID=set;st.getID=get;st.isFriend=known;st.release=releasePacket;st.close=finish;
  assert(!steamBegin(i+1,9,66));assert(steamBegin(i+1,2-i,66+i));
 }
 swap(0);assert(!netGet(buf)&&!net.ready);
 swap(1);assert(!netGet(buf)&&net.ready);netPut(3,NULL,0);
 swap(0);assert(!netGet(buf)&&net.ready);assert(netGet(buf)==4&&buf[3]==3);
 B data[512];memset(data,72,512);
 for(int round=0;round<4;round++){
  for(int k=0;k<128;k++){data[0]=k;assert(enqueueSteam(&txSteam,data,512));}
  assert(!enqueueSteam(&txSteam,data,512));
  for(int k=0;k<128;k++)assert(dequeueSteam(&txSteam,buf)==512&&buf[0]==k);
  assert(!dequeueSteam(&txSteam,buf));
 }
 ioSteam=1;
 netPut(30,data,512);assert(!netGet(buf));assert(serviceSteam(1));
 swap(1);assert(!netGet(buf));assert(serviceSteam(1));assert(netGet(buf)==516&&!memcmp(buf+4,data,512));
 swap(0);ioSteam=0;
 netPut(30,data,512);queue[1][b[1]-1].from=9;
 netPut(30,data,512);queue[1][b[1]-1].data[8]++;
 netPut(30,data,512);
 swap(1);assert(netGet(buf)==516&&buf[3]==30&&!memcmp(buf+4,data,512));
 assert(!netGet(buf)&&!net.error);netStop();
 swap(0);assert(!netGet(buf)&&net.error);
 puts("PASS Steam API doubles: mutual selection, handshake, first game packet, sender and session checks, disconnect");
}
