#include <setjmp.h>
static jmp_buf mainResume;
static U paused,cacheRequests,started,worker[16],savedIRQ;
#include "ipc.h"
/* The two supported context transitions are main -> card worker -> main.
   Preserve main's host frames. Worker resumption is not supported yet. */
static int transfer(U *r,unsigned char *mem){
 U to=r[0],from=r[6];
 if(to==0x20e342c && from==0x20e23c4 && started && r==worker){
  if(load(mem,from+100,4)!=0)return 0;
  store(mem,from,4,0x80000000u|mode|irqMask);
  for(int j=0;j<15;j++)store(mem,from+4+4*j,4,j==0?1:j==1?from+4:j==2?(0x80000000u|mode|irqMask):j==14?0x2007a30:r[j]);
  store(mem,from+64,4,0x2008104);
  paused=1;longjmp(mainResume,1);
 }
 if(to!=0x20e23c4||from!=0x20e342c||started||load(mem,to+64,4)!=0x2001d58)return 0;
 for(int j=0;j<15;j++)worker[j]=load(mem,to+4+4*j,4);
 started=1;savedIRQ=irqMask;irqMask=load(mem,to,4)&128;
 if(!setjmp(mainResume)){fn1d54(worker,mem);return 0;}
 irqMask=savedIRQ;
 return !fault;
}
