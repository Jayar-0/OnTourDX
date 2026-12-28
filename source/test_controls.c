#include <stdlib.h>
/* Linux-only regression test. No ROM required. */
#define main unusedRomMain
#include "runtime.c"
#undef main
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
 int diff=0;
 for(int i=0;i<48000;i++){
  int x=(int)(12000*sin(6.28318530718*i*440/48000));
  int y=bendLead(x,i<12000||i>32000?0:100);
  if(i<12000||i>45000)assert(x==y);
  else if(i>15000&&i<31000&&abs(y-x)>100)diff++;
 }
 assert(diff>14000);clearHeld(&pad);assert(!pressure);
 int prev=0,cycles=0;
 for(int i=0;i<60000;i++){
  int x=(int)(12000*sin(6.28318530718*i*440/48000));
  int y=bendLead(x,100);
  if(i>=12000&&prev<=0&&y>0)cycles++;
  prev=y;
 }
 printf("Full bend on a 440 Hz test tone: %d Hz\n",cycles);
 assert(cycles>350&&cycles<390);
 puts("PASS  All 6 axes in both directions, full range, one strum, pitch change and dry return");
}
