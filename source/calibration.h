/* Timing assist for the local output device. Measure the median phase of
   taps against the audio callback clock. Ignore early warm-up and repeats. */
#pragma once
#include <stdlib.h>
typedef struct { int phase[10],last,n,active; } Taps;
static int captureTap(Taps*test,int ms){
 if(ms<800||ms>5800||test->n>=10)return 0;
 int index=(ms+250)/500,delta=ms-index*500;
 if(index==test->last||index<2||index>11||abs(delta)>200)return 0;
 test->last=index;test->phase[test->n++]=delta;return 1;
}
static int medianTap(const Taps*test){
 if(!test->n)return 0;
 int sorted[10]={0};
 for(int i=0;i<test->n;i++){
  int k=i;
  while(k&&sorted[k-1]>test->phase[i]){sorted[k]=sorted[k-1];k--;}
  sorted[k]=test->phase[i];
 }
 return (sorted[(test->n-1)/2]+sorted[test->n/2])/2;
}
static int recommendedDelay(int ms,int preset){
 int lag=ms+((int[]){40,20,75})[preset];
 if(lag<0)return (-lag+5)/10>15?15:(-lag+5)/10;
 int n=(lag*60+500)/1000;
 return n==0?0:15+(n>6?6:n);
}
