#include <assert.h>
#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <stdlib.h>
#include "queue.h"
#include "sound.h"
int main(void){
 AudioFIFO q={0};q.prefill=1600;
 q.head=q.tail=UINT_MAX-1797;
 int16_t in[3200],out[3200];
 for(int j=0;j<1600;j++){in[j*2]=j+10;in[j*2+1]=-10-j;}
 assert(enqueue(&q,in,800));pull(&q,out,300);
 assert(queued(&q)==800&&q.gaps==0);
 for(int i=0;i<600;i++)assert(!out[i]);
 assert(enqueue(&q,in+1600,800));pull(&q,out,1600);
 assert(memcmp(out+EDGE*2,in+EDGE*2,(1600-EDGE)*4)==0);
 for(int j=0;j<10000;j++){
  unsigned k=802+j%2;
  assert(enqueue(&q,in,k));pull(&q,out,300);pull(&q,out+600,k-300);
  assert(!memcmp(in,out,k*4));
 }
 assert(!q.gaps&&!queued(&q));pull(&q,out,160);
 assert(q.gaps==1&&out[0]>0&&!out[300]);pull(&q,out,160);assert(q.gaps==1);
 for(int j=0;j<10;j++)assert(enqueue(&q,in,1600));
 assert(!enqueue(&q,in,1600));assert(queued(&q)==16000);
 q.head=q.tail;assert(queued(&q)==0);
 puts("PASS queue wrap, prefill, 10000 blocks, starvation fade and overflow refusal");}
