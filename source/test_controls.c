#include <stdlib.h>
/* Linux-only regression test. No ROM required. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t U;
static U grip,keys,note,trackType=0x20db8a0;
static int pressure;
static U read4(U a){
 switch(a){
 case 0x20f0d74:return 0x2100000;
 case 0x2100000:return 0x20cdf5c;
 case 0x2100000-0x68:return 0x2200000;
 case 0x2200000:return trackType;
 case 0x2200064:return note;
 default:return 0;
 }
}
#include "input.h"
#include <assert.h>
int main(void){
 for(int axis=0;axis<6;axis++)for(int sign=-1;sign<=1;sign+=2){
  Lesson l;RawPad raw={0};
  raw.axis[axis]=-sign*32000;
  beginLesson(&l,raw);l.map=defaults(1);l.step=9;
  raw.axis[axis]=sign*32000;learn(&l,raw);
  assert(l.axis==axis&&expression(&l.map,raw)==100);
  raw.axis[axis]=0;assert(abs(expression(&l.map,raw)-50)<=1);
  raw.axis[axis]=-sign*32000;learn(&l,raw);
  assert(l.step==10&&validBindings(&l.map)&&expression(&l.map,raw)==0);
 }
 for(int sign=-1;sign<=1;sign+=2){
  RawPad raw={0};Lesson l;
  raw.axis[4]=1200;beginLesson(&l,raw);l.map=defaults(1);l.step=9;
  raw.axis[4]+=sign*3200;learn(&l,raw);
  assert(expression(&l.map,raw)==100&&l.step==9);
  raw.axis[4]=1200+sign*1600;learn(&l,raw);
  assert(l.step==9&&abs(expression(&l.map,raw)-50)<=2);
  raw.axis[4]=1200+sign*120;learn(&l,raw);
  assert(validBindings(&l.map)&&l.step==10&&expression(&l.map,raw)==0);
  Bindings b=defaults(1);raw.axis[2]=sign*32000;detectRest(&b,raw.axis[2]);
  assert(expression(&b,raw)==0);raw.axis[2]*=-1;assert(expression(&b,raw)==100);
 }
 Guitar pad={0};
 playSample(&pad,1|ACT(PICK_UP),0);
 for(int i=0;i<4;i++)assert(nextSwipe());
 playSample(&pad,1,100);assert(pressure==100&&nextSwipe()==0&&pad.strokes==1);
 note=0x2200400;
 U first=nextSwipe(),second=nextSwipe();
 assert(first&&second&&first!=second&&(first&4095)==(second&4095));
 playSample(&pad,1,0);assert(!nextSwipe());
 playSample(&pad,1,50);assert(nextSwipe()==first);
 assert(nextSwipe()!=second);
 playSample(&pad,1|ACT(PICK_DOWN),100);
 assert(!nextSwipe()&&!nextSwipe());
 for(int i=0;i<4;i++)assert(nextSwipe());
 assert(pad.strokes==2);
 trackType=0;assert(!nextSwipe());
 trackType=0x20db8a0;assert(nextSwipe());
 playSample(&pad,0,100);assert(!nextSwipe());
 clearHeld(&pad);assert(!pressure&&!barPhase&&!penGap);
 puts("PASS  Six axes, sustain gating, horizontal gesture, re-strum and release");
}
