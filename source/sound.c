/* Audio output for gameplay, stereo checks and calibration. */
#define MA_NO_ENGINE
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_NULL
#define MA_NO_DSOUND
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_DECODING
#include "../vendor/miniaudio.h"
#include "queue.h"
#include "sound.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
static AudioFIFO fifo;
static ma_device device;
static int opened;
static _Atomic unsigned mode,clockFrames;
static unsigned level;
static int64_t position;
static char name[256]="System default";
enum { STREAM, CHECK, IDLE, PULSES };
static void render(ma_device *d,void *buffer,const void *input,ma_uint32 n){
 (void)d;(void)input;
 int16_t *out=buffer;
 unsigned task=atomic_load(&mode);
 if(task==STREAM){pull(&fifo,out,n);return;}
 memset(out,0,n*4);
 if(task==IDLE)return;
 if(task==PULSES){
  for(unsigned j=0;j<n;j++,position++){
   int k=position%24000;
   if(k<1800&&position<12*24000){
    double env=(1.0-k/1800.0)*(1.0-k/1800.0);
    int16_t v=(int16_t)(level*90*env*sin(6.283185307*980*k/DX_HZ));
    out[j*2]=out[j*2+1]=v;
   }
  }
  atomic_store(&clockFrames,(unsigned)position+DX_HZ*5);return;
 }
 if(task==CHECK){
  for(unsigned i=0;i<n && position<DX_HZ;i++,position++){
   int p=position%24000;
   if(p<14000){
    float env=(float)sin(3.14159265*p/14000);
    out[i*2+position/24000]=(int)(level*85*env*env*sin(6.283185307*660*p/DX_HZ));
   }
  }
  if(position>=DX_HZ)atomic_store(&mode,IDLE);
  return;
 }
}
void dxClose(void){
 if(opened)ma_device_uninit(&device);
 opened=0;
}
unsigned dxBuffered(void){return queued(&fifo);}
unsigned dxUnderruns(void){return atomic_load(&fifo.gaps);}
const char *dxDevice(void){return name;}
int dxAlive(void){return opened&&ma_device_is_started(&device);}
int dxOpen(int preset){
 dxClose();
 memset(&fifo,0,sizeof fifo);
 atomic_init(&fifo.head,0);atomic_init(&fifo.tail,0);atomic_init(&fifo.gaps,0);
 if(preset<0||preset>2)preset=0;
 fifo.prefill=(unsigned[]){1920,960,3600}[preset];
 atomic_store(&mode,STREAM);
 ma_device_config cfg=ma_device_config_init(ma_device_type_playback);
 cfg.playback.format=ma_format_s16;cfg.playback.channels=2;cfg.sampleRate=DX_HZ;
 cfg.periodSizeInMilliseconds=(int[]){8,5,12}[preset];cfg.periods=3;
 cfg.dataCallback=render;
 if(ma_device_init(NULL,&cfg,&device)!=MA_SUCCESS){strcpy(name,"No audio device");return 0;}
 opened=1;
 if(ma_device_start(&device)!=MA_SUCCESS){dxClose();strcpy(name,"Could not start audio");return 0;}
 snprintf(name,sizeof name,"%s  /  %.205s",ma_get_backend_name(device.pContext->backend),device.playback.name);
 return 1;
}
/* Bound the lead without ever overwriting pending data. A disconnected
   device yields a recoverable failure instead of freezing the game. */
int dxSend(const int16_t *in,unsigned frames){
 if(!opened||frames>CAPACITY)return 0;
 for(int waits=0;queued(&fifo)>fifo.prefill+2400 || frames>CAPACITY-queued(&fifo);waits++){
  if(waits>=150||!dxAlive())return 0;
  ma_sleep(1);
 }
 return enqueue(&fifo,in,frames);
}
int dxTest(int gain){
 if(!opened||atomic_load(&mode)==CHECK)return 0;
 position=0;level=gain;atomic_store(&mode,CHECK);return 1;
}
int dxTime(void){return ((int)atomic_load(&clockFrames)-DX_HZ*5)/48;}
int dxPulses(int volume){
 if(!opened||!volume)return 0;
 position=0;level=volume;
 atomic_store(&clockFrames,DX_HZ*5);atomic_store(&mode,PULSES);
 return 1;
}
#ifdef DX_AUDIO_QA
void dxRender(int16_t *buffer,unsigned frames){render(NULL,buffer,NULL,frames);}
#endif
