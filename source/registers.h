#include "card.h"
#include "eeprom.h"
static U onAux,replyCount,reply,auxTrace[45000],auxUsed;
static unsigned char aux[0x287f4];
static U lastPC,collect,events[6000000],used;
static U trace[1092],traceCount,recording;
static U timer[2];
static U postFlag,postStop;
static U dma[3]={1,2,0xffffffff},wram;
static U exmem;
static U irqMask,ie,flags=0x40000,fifo,exchanges;
static uint64_t history;
#include "peer.h"
static int silent;
static U gripInstalled,liveInput;
static U gripByte=0xff,dsButtons=0x3ff;
static const U slotID=0xf9ffu;
static U load(unsigned char*m,U a,U n){
 if(gripInstalled){
  if(a==0x0a000000&&n==1)return gripByte;
  if(liveInput&&a==0x04000130&&n==2)return dsButtons;
  if(a==0x80000b2&&n==1)return 0;
  if(a==0x801fffe&&n==2)return slotID;
  if(a==0x80000ac&&n==4)return 0;
 }
 if(onAux){
  if(a-0x37f8000u<=0x108d4u-n){
   U v=0;memcpy(&v,aux+0x1b0+(a-0x37f8000u),n);return v;
  }
  if(a==0x4000184&&n==2)return 0x8101;
  if(a==0x40001a0&&n==2)return spiCtl;
  if(a==0x40001a2&&n==2)return spiData;
  if(a>=0x4000000){fault=1;return 0;}
 }
 if(cart&&((a>=0x4000000&&a<0x4002000)||a==0x4100010))return portRead(a,n);
 if(n==1&&a!=0x4000247)return addr(a&~3u)[a&3];
 if(a==0x4000006)return scanline();
 if(a==0x4000300)return postFlag;
 if(a==0x4000247)return wram;
 if(a==0x40000ba)return dma[2]>>16;
 if(a-0x40000b0u<12)return dma[(a-0x40000b0)/4];
 if(a==0x4000180)return silent?0:peer;
 if(a==0x4000204)return exmem;
 if(a==0x4000208)return ime;
 if(a==0x4000210)return ie;
 if(a==0x4000214)return flags;
 if(n==2)return (load(m,a&~3u,4)>>((a&2)*8))&65535;
 U v;memcpy(&v,addr(a),4);return v;
}
static void store(unsigned char*m,U a,U n,U v){
 if(onAux){
  if(auxUsed+3>sizeof auxTrace/sizeof *auxTrace){fault=1;return;}
  auxTrace[auxUsed++]=a;auxTrace[auxUsed++]=n;
  auxTrace[auxUsed++]=v&(n==1?255:n==2?65535:~0u);
  if(a==0x4000188&&n==4){reply=v;replyCount++;return;}
  if(a==0x40001a0&&n==2){spiCtl=v&65535;return;}
  if(a==0x40001a2&&n==2){spiByte(v&255);return;}
  if(a>=0x4000000||a-0x37f8000u<0x108d4u){fault=1;return;}
 }
 if(!onAux&&collect&&!(a>=0x27e2000&&a<0x27e4000)){if(used>=6000000){fault=1;return;}events[used++]=a;events[used++]=n;events[used++]=v&(n==1?255:n==2?65535:~0u);}
 if(cart&&a>=0x4000000&&a<0x4002000){portWrite(a,n,v);return;}
 if(n==1&&a!=0x4000247){addr(a&~3u)[a&3]=v;return;}
 if(recording){if(traceCount>=1092||n!=4){fault=1;return;}trace[traceCount++]=a;trace[traceCount++]=v;}
 if(a==0x4000100||a==0x4000102){timer[(a-0x4000100)/2]=v&65535;return;}
 if(a==0x4000247){wram=v&255;return;}
 if(a==0x40000ba){dma[2]=(dma[2]&65535)|(v<<16);return;}
 if(a-0x40000b0u<12){dma[(a-0x40000b0)/4]=v;return;}
 if(a==0x4000180){
  if(!silent){
   if((v>>8)!=peer)fault=1;
   history=(history<<4)|((v>>8)&15);exchanges++;
   step7((v>>8)&15);
  }
  return;
 }
 if(a==0x4000204){exmem=v&65535;return;}
 if(a==0x4000208){ime=v&1;return;}
 if(a==0x4000210){ie=v;return;}
 if(a==0x4000214){flags&=~v;return;}
 if(a==0x4000184){fifo=v&65535;return;}
 if(n==2){unsigned char*p=addr(a&~3u);memcpy(p+(a&2),&v,2);return;}
 memcpy(addr(a),&v,4);
}
