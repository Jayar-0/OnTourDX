#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
typedef unsigned char B;
typedef uint32_t U;
static int gpu=1,vkActive;
static B oam[1024];
static U u16(B*p){return p[0]+256*p[1];}
#include "motion.h"
int main(void){
 assert(rawSprites==1&&!speedIndex&&!highway&&!fpsMode);
 for(int k=0;k<6;k++){
  fpsMode=k;
  startMotion(0x8016151d);
  assert(!motionLimit&&!movingN);
  assert(!motionSprite(0,90,115,0xe400,16,32));
 }
 for(int k=1;k<=4;k++){
  double fraction=0;int count=0;
  for(int t=0;t<59826;t++)count+=frameBudget(k,tickMs,&fraction);
  assert(count<=caps[k]*1000&&count>=caps[k]*1000-1);
  assert(frameBudget(5,tickMs,&fraction)==1&&fraction==0&&caps[5]==0);
 }
 rawSprites=0;gpu=0;vkActive=1;
 startMotion(0x8016151d);
 assert(motionLimit&&motionSprite(0,90,115,0xe400,16,32));
 vkActive=0;startMotion(0x8016151d);assert(!motionLimit);
 for(int y=0;y<256;y++){
  assert(scrollY(y)==y);
  for(int x=0;x<192;x++)assert(scrollX(x,y)==x);
 }
 for(int i=0;i<8;i++){
  speedIndex=i;
  for(int y=1;y<=256;y++)assert(scrollY(y)>scrollY(y-1));
  for(int x=0;x<192;x++)assert(scrollX(x,236)==x&&scrollY(236)==236);
 }
 highway=3;resetHighway();
 assert(!fpsMode&&!speedIndex&&!highway&&rawSprites);
 puts("PASS frame budgets, Vulkan sprites, original sprite path at all caps, exact 1x positions, speed anchors and reset");
}
