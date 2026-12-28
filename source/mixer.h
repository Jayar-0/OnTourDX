/* Adapt the original sound command lists to PCM output. Sample data stays
   in the DS buffers. The recompiled game fills and mutes those buffers. */
typedef struct {
 U base,bytes,loop,mode,fmt,vol,pan,div,period,pos,active;
 uint64_t phase;
 int sample,index,priorSample,loopSample,loopIndex,gain;
} Voice;
static Voice voices[16];
static int clampi(int x,int a,int b){return x<a?a:x>b?b:x;}
static void startVoice(Voice*v){
 v->gain=0;v->priorSample=0;v->loopIndex=-1;v->pos=0;v->phase=0;v->sample=0;v->index=0;
 v->active=v->period>=128 && v->bytes>4 && v->fmt<3 && v->base>=0x2000000 &&
 v->base<0x2400000 && v->bytes<=0x2400000-v->base;
 if(v->active&&v->fmt==2){
  v->sample=(int16_t)read2(v->base);v->index=clampi(read1(v->base+2)&127,0,88);v->pos=8;
 }
}
static void soundCommands(U ptr){
 for(U n=0;n<256&&ptr>=0x2000000&&ptr<=0x23fffe8;n++,ptr=read4(ptr)){
  U cmd=read4(ptr+4),a=read4(ptr+8),b=read4(ptr+12),c=read4(ptr+16),d=read4(ptr+20);
  if(cmd==14){
   Voice*v=&voices[a&15];*v=(Voice){0};v->base=b;v->period=a>>16;
   v->vol=c>>24&127;v->pan=d>>16&127;v->fmt=d>>24&3;v->mode=d>>26&3;
   v->div=d>>28&3;v->loop=(d&65535)*4;v->bytes=v->loop+(c&0x3fffff)*4;
  }else for(int i=0;i<16;i++)if(a&(1u<<i)){
   Voice*v=voices+i;
   if(cmd==12)startVoice(v);
   if(cmd==13)v->active=0;
   if(cmd==20){v->vol=b&127;v->div=c&3;}
  }
 }
 U q=read4(0x20e5de0);if(q>=0x2000000&&q<=0x23ffffc)write4(q,read4(q)+1);
}
static void advanceVoice(Voice*v){
 static const int step[]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
 static const int change[]={-1,-1,-1,-1,2,4,6,8};
 U scale=v->fmt==2?1:v->fmt==1?4:2;
 if(v->pos*scale>=v->bytes*2){
  if(v->mode!=1||v->loop>=v->bytes){v->active=0;v->sample=0;return;}
  v->pos=v->loop*2/scale;
  if(v->fmt==2){
   if(v->pos<8)v->pos=8;
   if(v->loopIndex>=0){v->index=v->loopIndex;v->sample=v->loopSample;}
  }
 }
 if(v->fmt==2&&v->loopIndex<0&&v->pos>=v->loop*2){
  v->loopSample=v->sample;v->loopIndex=v->index;
 }
 U addr=v->base+v->pos*scale/2;
 if(v->fmt==1)v->sample=(int16_t)read2(addr);
 else if(v->fmt==0)v->sample=(int8_t)read1(addr)*256;
 else {
  int a=(read1(addr)>>(4*(v->pos&1)))&15,st=step[v->index];
  int delta=(st>>3)+((a&4)?st:0)+((a&2)?st>>1:0)+((a&1)?st>>2:0);
  v->sample=clampi(v->sample+((a&8)?-delta:delta),-32767,32767);
  v->index=clampi(v->index+change[a&7],0,88);
 }
 v->pos++;
}
static int bufferMode,master=100;
static int limitMix(int x){
 /* Keep quiet samples untouched. Soften only the last 12.5% of the range. */
 int a=x<0?-x:x;
 if(a<=28672)return x;
 int b=a-28672,soft=28672+(int)((int64_t)b*4095/(4095+b));
 return x<0?-soft:soft;
}
#ifdef _WIN32
#include "sound.h"
static int soundOnline,skipSound;
static ULONGLONG retrySound;
static unsigned soundGaps,audioEpoch;
static void endSound(void){
 if(soundOnline)soundGaps+=dxUnderruns();
 dxClose();soundOnline=0;retrySound=0;audioEpoch++;
}
static void submit(short*pcm,U count){
 if(skipSound)return;
 ULONGLONG now=GetTickCount64();
 if(!soundOnline&&now>=retrySound){
  soundOnline=dxOpen(bufferMode);
  retrySound=now+3000;
 }
 if(soundOnline&&!dxSend(pcm,count)){endSound();retrySound=now+500;}
}
#else
static void submit(short*pcm,U count){
 static uint64_t energy;static U clips,nonzero;
 for(U k=0;k<count*2;k++){int x=pcm[k];energy+=x*x;clips+=(x>=32767||x<=-32768);nonzero+=x!=0;}
 if(frames%60==0){fprintf(stderr,"audio %u rms %.2f clips %u active %u\n",frames,sqrt(energy/96280.),clips,nonzero);energy=clips=nonzero=0;}
}
#endif
/* Two overlapping, variable-delay taps bend the lead stem without
   slowing the original timer, the backing stream or the note chart. */
static int bendLead(int x,int amount){
 static float phase,drive,wet;
 static int hist[4096];static U at;
 hist[at&4095]=x;
 /* Follow the analog bar quickly. Keep small bends partly dry so
    tiny excursions cannot jump abruptly to a delayed signal. */
 drive+=(amount*.01f-drive)*.006f;
 float target=drive<.125f?drive*8.f:1.f;
 wet+=(target-wet)*.004f;
 int out=x;
 if(wet>.001f){
  phase+=drive*.159104f;if(phase>=1536.f)phase-=1536.f;
  float a=phase,b=a+768.f;if(b>=1536.f)b-=1536.f;
  U ia=(U)a,ib=(U)b;
  float va=hist[(at-ia)&4095]+(a-ia)*(hist[(at-ia-1)&4095]-hist[(at-ia)&4095]);
  float vb=hist[(at-ib)&4095]+(b-ib)*(hist[(at-ib-1)&4095]-hist[(at-ib)&4095]);
  float f=1.f-fabsf(a-768.f)/768.f;
  f=f*f*(3.f-2.f*f);
  out=(int)(x+wet*(va*f+vb*(1.f-f)-x));
 }
 at++;return out;
}
static void mixFrame(void){
 static U part,prevTick;
 U elapsed=ticks-prevTick;prevTick=ticks;
 /* A stream writer follows the emulated timer. One tick corresponds to
    32 sound clocks. Only synchronize observed continuous PCM channels. */
 int timerValid=elapsed>8500&&elapsed<9000;
 part+=48000000;U samples=part/59826;part%=59826;
 short buf[1610];int mix[1610]={0};
 for(int i=0;i<16;i++){
  Voice*v=voices+i;if(!v->active)continue;
  uint64_t threshold=(uint64_t)v->period*48000;
  int level=v->vol>>(v->div==3?4:v->div);
  U clock=16756991,tail=0,rem=0;
  if(timerValid&&i>=9&&i<=10&&v->fmt==1&&v->mode==1&&v->bytes==65536){
   uint64_t period=(uint64_t)elapsed*32*48000;
   clock=(U)(period/samples);tail=(U)(period%samples);
  }
  for(U k=0;k<samples&&v->active;k++){
   v->phase+=clock;rem+=tail;
   if(rem>=samples){rem-=samples;v->phase++;}
   while(v->phase>=threshold&&v->active){v->priorSample=v->sample;advanceVoice(v);v->phase-=threshold;}
   int sample=v->priorSample+(int)(((int64_t)v->sample-v->priorSample)*(int64_t)v->phase/(int64_t)threshold);
   int diff=level*256-v->gain;
   v->gain+=clampi(diff,-384,384);
   int x=(sample*v->gain)/32768;
   if(i==9&&v->fmt==1)x=bendLead(x,pressure);
   x=x*volume[i==9&&v->fmt==1?0:i==10&&v->fmt==1?1:2]/4;
   mix[k*2]+=x*(127-(int)v->pan)/128;mix[k*2+1]+=x*(int)v->pan/128;
  }
 }
 for(U n=0;n<samples*2;n++)buf[n]=limitMix(mix[n]*master/100);
 /* Delay only the audio. Stretch practice audio along with the clock. */
 static short ring[16384];static U cursor;static int prior=-1;
#ifdef _WIN32
 static unsigned epoch;
 if(epoch!=audioEpoch){epoch=audioEpoch;prior=-1;}
 if(skipSound)return;
#endif
 if(delayIndex!=prior){memset(ring,0,sizeof ring);prior=delayIndex;}
 if(delayIndex&&delayIndex<=15){
  U offset=delayIndex*960;
  for(U i=0;i<samples*2;i++){
   ring[cursor&16383]=buf[i];buf[i]=ring[(cursor-offset)&16383];cursor++;
  }
 }
 static int phase,oldRate;
 if(oldRate!=practiceSpeed){phase=0;oldRate=practiceSpeed;}
 if(!practiceSpeed){submit(buf,samples);return;}
 short slowed[3220];U n=0;
 while(phase<(int)samples*100){
  int k=phase/100,u=phase%100,j=k+1<(int)samples?k+1:k;
  for(int c=0;c<2;c++)slowed[n++]=(buf[2*k+c]*(100-u)+buf[2*j+c]*u)/100;
  phase+=speedPercent[practiceSpeed];
 }
 phase-=samples*100;submit(slowed,n/2);
}
