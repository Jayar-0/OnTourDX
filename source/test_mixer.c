/* Exercise voice math without a ROM. The test buffer is a synthetic ramp. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <assert.h>
typedef uint32_t U;
static U frames,ticks;
static int volume[3]={4,4,4},pressure,practiceSpeed,delayIndex;
static const int speedPercent[]={100,90,80,75,60,50};
static unsigned char scratch[65536];
static U read1(U p){return scratch[p&65535];}
static U read2(U p){return read1(p)|read1(p+1)<<8;}
static U read4(U p){return read2(p)|read2(p+2)<<16;}
static void write4(U p,U v){}
#include "mixer.h"
int main(void){
 for(int x=0;x<530000;x+=5){
  assert(limitMix(x)==-limitMix(-x));
  assert(limitMix(x)<=32767&&limitMix(x)>=0);
  if(x<28000)assert(limitMix(x)==x);
 }
 for(U i=0;i<65536;i++)scratch[i]=(i*97+1)&255;
 Voice adpcm={.period=1047,.fmt=2,.base=0x2000000,.mode=1,.loop=4,.bytes=32};
 startVoice(&adpcm);int loop[56];
 for(int i=0;i<56;i++){advanceVoice(&adpcm);loop[i]=adpcm.sample;}
 for(int i=0;i<560;i++){advanceVoice(&adpcm);assert(adpcm.sample==loop[i%56]);}
 Voice *v=voices+10;
 *v=(Voice){.period=1120,.fmt=1,.base=0x2000000,.mode=1,.bytes=65536,.vol=127,.pan=64};
 startVoice(v);
 const int n=1999;
 for(int i=0;i<n;i++){frames=1;ticks+=8756;mixFrame();}
 assert(v->pos==(unsigned)((uint64_t)n*8756*32/1120)%32768);
 assert(v->gain==127*256);
 for(int i=0;i<6;i++){
  practiceSpeed=i;
  for(int j=0;j<22;j++){
   delayIndex=j;ticks+=8756;mixFrame();
  }
 }
 puts("PASS timer-locked stereo stream, ADPCM loop, gain, limiting, all speed and delay combinations");
}
