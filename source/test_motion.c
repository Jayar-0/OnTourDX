#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
typedef unsigned char B;
typedef uint32_t U;
static int gpu=1;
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
 rawSprites=0;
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
 puts("PASS original sprite path at all caps, exact 1x positions, speed anchors and reset");
}
