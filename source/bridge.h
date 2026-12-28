/* Channel 11 test scheduler. Invoke the actual registered functions at
   explicit yield points. There is no general ARM7 or interrupt scheduler. */
static U servicePC,workerEntry,workerSP,workerRegs[16],workerPS,accepted,replyHandled;
#include "service.h"

static int callService(unsigned char *mem,int is7,U *regs,U entry,U stop,U *state){
 onAux=is7;
 int ok=run_service(regs,mem,entry,stop,state);
 onAux=0;
 return ok;
}
static int startService(unsigned char *mem){
 U regs[16]={0},state=31;
 regs[13]=0x380f000;regs[14]=0x38036c0;
 if(!callService(mem,1,regs,0x3804140,regs[14],&state))return 0;
 /* Capture the thread arguments at the call to OS_CreateThread. */
 workerEntry=regs[1];workerSP=regs[3];
 if(workerEntry!=0x3804284||workerSP!=0x380aa40)return 0;
 memset(regs,0,sizeof regs);
 regs[13]=0x380f000;regs[14]=0x38036d8;state=31;
 return callService(mem,1,regs,0x38036cc,regs[14],&state);
}
static int deliver(unsigned char *mem,int is7,U word){
 U tag=word&31,regs[16]={tag,word>>6,(word>>5)&1},state=0x92;
 if(tag!=11)return 0;
 U callback=load(mem,(is7?0x3808c2c:0x20e369c)+tag*4,4);
 if(callback!=(is7?0x38041ac:0x2001d20))return 0;
 regs[13]=is7?0x380fa00:0x27e3f7c;
 regs[14]=is7?0x380fe00:0x27e3c00;
 return callService(mem,is7,regs,callback,regs[14],&state);
}
#include "fork.h"
static int serviceHandshake(unsigned char *mem){
 if(accepted||fifoCount!=3||!deliver(mem,1,sent[1]))return 0;
 if(load(mem,0x380a428,4)!=1||!deliver(mem,1,sent[2]))return 0;
 if(load(mem,0x380a420,4)!=0x20e2320)return 0;
 accepted=1;
 workerRegs[13]=workerSP;workerRegs[14]=0x38042ec;workerPS=31;
 if(!callService(mem,1,workerRegs,workerEntry,0x38042ec,&workerPS))return 0;
 if(replyCount!=1||!deliver(mem,0,reply))return 0;
 replyHandled=load(mem,0x20e2494,4)==7;
 return replyHandled;
}
static int processCardRequest(unsigned char *mem){
 if(fifoCount==3)return serviceHandshake(mem);
 if(!replyHandled||fifoCount<4||fifoCount>16)return 0;
 U packet=sent[fifoCount-1],priorReplies=replyCount;
 if(fifoCount>=12){
  static const U cmd[5]={0x22b,0x26b,0x1ab,0x22b,0x26b};
  U off=fifoCount<14?0:256;
  if(!gripInstalled||packet!=cmd[fifoCount-12]||load(mem,0x20e2334,4)!=256)return 0;
  int rd=packet==0x1ab;
  if(load(mem,0x20e232c,4)!=(rd?off:0x20e24a0)||load(mem,0x20e2330,4)!=(rd?0x20e24a0:off))return 0;
 }else if(packet!=0xab&&packet!=0x1ab)return 0;
 if(gripInstalled&&fifoCount<12){
  if(packet!=0x1ab||cardReadsDone>=3||load(mem,0x20e232c,4)!=(cardReadsDone==1?256u:0u)||
     load(mem,0x20e2330,4)!=0x20e24a0||load(mem,0x20e2334,4)!=256)return 0;
 }
 if(!deliver(mem,1,packet))return 0;
 workerRegs[14]=0x38042f0;
 if(!callService(mem,1,workerRegs,0x38042f0,0x38042ec,&workerPS))return 0;
 if(gripInstalled&&packet==0x1ab)cardReadsDone++;
 return replyCount==priorReplies+1&&reply==0x6b&&deliver(mem,0,reply);
}
static int displayInterrupt(unsigned char *mem){
 U vector=load(mem,0x27e0000,4),state=0x92;
 if(vector!=0x2026138||!(portRead(0x4000208,4)&1)||!(portRead(0x4000210,4)&1)||!(portRead(0x4000004,2)&8))return 0;
 U regs[16]={0};regs[13]=0x27e3f7c;regs[14]=0x27e3c00;
 if(!callService(mem,0,regs,vector,regs[14],&state))return 0;
 if(!(load(mem,0x27e3ff8,4)&1))return 0;
 if(gripInstalled)return ++gripFrames<=2;
 return renderFrame();
}
