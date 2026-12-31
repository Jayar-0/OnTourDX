#include <stdio.h>
#include <stdint.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <wchar.h>
#endif
typedef uint32_t U;
#include <math.h>
#include "armops.h"
#define ABI __attribute__((ms_abi))
typedef unsigned char B;
extern U regSnap[20],ABI execute(U*,U,U);
extern B ram[],itcm[],dtcm[],pal[],oam[];
extern int bootOriginal(FILE*);
static U *cur,svc,saved,back,frames,reads,stop;
static B *io,video[0xb00000],sector[512];
static FILE*rom;
#include "direct.h"
static U wm;
#define F ((B*)(cur+16))
U ABI getPS(void){return cur[17]|(U)F[0]<<31|F[1]<<30|F[2]<<29|F[3]<<28;}
void ABI setPS(U v,U mask){
 if(mask&8)for(int i=0;i<4;i++)F[i]=v>>(31-i)&1;
 if(mask&1)cur[17]=v&255;
}
#define SHIFT(name,fn) U ABI name##N(U n,U v){U c=F[2];return fn(v,n,&c);} U ABI name##S(U n,U v){U c=F[2],b=fn(v,n,&c);F[2]=c;return b;}
SHIFT(lsl,shiftLeft)
SHIFT(lsr,shiftRight)
SHIFT(asr32,arithmeticRight)
SHIFT(ror32,rotateRight)
static B*mem(U a){
 if(a-0x27e0000u<16384)return dtcm+(a&16383);
 if(a-0x2000000u<0x800000)return ram+(a&0x3fffff);
 if(a-0x1ff8000u<32768)return itcm+(a&32767);
 if(a-0x4000000u<8192)return io+(a&8191);
 if(a-0x6000000u<sizeof video)return video+(a&0xffffff);
 if(a>>24==5)return pal+(a&2047);
 if(a>>24==7)return oam+(a&2047);
 return NULL;
}
static U touch,keys=1023,grip=255;
#ifdef _WIN32
static int launcherManaged(void){
 wchar_t flag[3];
 return GetEnvironmentVariableW(L"RECOMPLAUNCHER",flag,3)==1&&flag[0]=='1';
}
static DWORD playerRoot(wchar_t *out,DWORD size){
 DWORD n=GetEnvironmentVariableW(L"RECOMPLAUNCHER_DATA",out,size);
 if(n||launcherManaged())return n;
 return GetEnvironmentVariableW(L"LOCALAPPDATA",out,size);
}
static int straightToGame;
#include "diagnostics.h"
#endif
#include "profiles.h"
static U sp3,projectLevel; static U gxirq;static U dst,cardirq;static U pos=512,ticks,lastIO,packet;
static U get(U a,U n){
 U v=0;
 B*p=mem(a);
 if(p)memcpy(&v,p,n);
 if(unlockAll&&n==4&&a>=0x20f0000&&a<0x2400000){
  U owner;memcpy(&owner,ram+0xf316c,4);
  if(owner&&a==owner+12)v|=1;
 }
 if(a>>24==4){
 lastIO=a;
 if(a==0x4100010&&pos<512){
 memcpy(&v,sector+pos,4);pos+=4;if(pos==512)io[0x1a7]&=127;
 }else if(a==0x40001a4&&pos<512){v|=0x800000;if(pos==508)v&=0x7fffffff;}
 else if(a==0x4000184)v=0x8101;
 else if(a==0x4000130)v=keys;
 else if(a==0x4000006)v=(++ticks/8)%263;
 else if(a==0x4000100)v=(++ticks)&65535;
 else if((a&~3u)==0x4000600){v=(0x06000000|((sp3&31)<<8)|(projectLevel<<13))>>(8*(a&3));if(n<4)v&=(1u<<(8*n))-1;}
 }
 if(a==0x801fffe)return 0xf9ff;
 if(a==0xa000000)return grip;
 return v;
}
U ABI read1(U a){return get(a,1);}
U ABI read2(U a){return get(a&~1,2);}
U ABI read4(U a){U c;return rotateRight(get(a&~3,4),(a&3)*8,&c);}
void ABI write4(U,U);
static int pressure;
#include "mixer.h"
#include "geometry.h"
#include "save.h"
static void put(U a,U v,U n){
 B*p=mem(a);if(!p)return;
 memcpy(p,&v,n);
 if(a>>24!=4)return;
 if(a>=0x4000400&&a<=0x4000540&&n==4&&render3D())port3(a,v);
 if(a==0x4000188){if(net.ready&&(v&31)==10)wm=v>>6;if((v&31)==11)pendingSave=v;packet=v;if((v&31)==7&&(v>>6))soundCommands(v>>6);}
 if(a==0x40001a4&&v>>31){
 if(io[0x1a8]==0xb8){U id=0x7fc2;memcpy(sector+508,&id,4);pos=508;}
 else if(io[0x1a8]==0xb7){
 U off=0;for(int j=0x1a9;j<=0x1ac;j++)off=off*256+io[j];
 if(fseek(rom,off,0)||fread(sector,1,512,rom)!=512){fprintf(stderr,"off %x\n",off);stop=1;}
 pos=0;reads++;if(dst){for(int k=0;k<512;k+=4)write4(dst+k,read4(0x4100010));dst=0;cardirq=1;}
 }else {fprintf(stderr,"command %x %x\n",io[0x1a8],v);stop=1;}
 }
 if(a>=0x40000b8&&a<=0x40000de&&(a-0x40000b8)%12+n==4&&(p[n-1]&128)){
 U h=a+n-4,c=read4(h),s=read4(h-8),d=read4(h-4),w=c&0x4000000?4:2;
 if(d==0x4000400&&(c&0x40000000)){gxirq=1;if(render3D())for(U i=0;i<(c&0x1fffff);i++)fifo3(read4(s+4*i));}
 if(s==0x4100010)dst=d;
 p[n-1]&=127;int step[]={1,-1,0,1};
 if(!(c&0x38000000))for(U i=0;i<(c&0x1fffff);i++,s+=w*step[c>>23&3],d+=w*step[c>>21&3]){
 if((d>>24)==4) {B*q=mem(d&~(w-1));if(q){U x=get(s&~(w-1),w);memcpy(q,&x,w);}}
 else put(d&~(w-1),get(s&~(w-1),w),w);
 }
 }
 if(a>=0x4000290&&a<=0x400029f){
 int64_t x,y,q,r;memcpy(&x,io+0x290,8);memcpy(&y,io+0x298,8);
 int m=io[0x280]&3;if(!m)x=(int32_t)x;if(m<2)y=(int32_t)y;
 if(!y)q=x<0?1:-1,r=x;else if(x==INT64_MIN&&y==-1)q=x,r=0;else q=x/y,r=x%y;
 memcpy(io+0x2a0,&q,8);memcpy(io+0x2a8,&r,8);
 }
 if(a==0x40002b8||a==0x40002bc){uint64_t x=0;memcpy(&x,io+0x2b8,io[0x2b0]&1?8:4);U q=(U)(uint64_t)sqrt((double)x);memcpy(io+0x2b4,&q,4);}
}
void ABI write1(U a,U v){put(a,v,1);}
void ABI write2(U a,U v){put(a&~1,v,2);}
void ABI write4(U a,U v){put(a&~3,v,4);}
#include "radio_bridge.h"
#include "lcd.h"
#include "hitguide.h"
#include "input.h"
#include "navigation.h"
#include "mods.h"
#include "latency.h"
#include "records.h"
#ifdef _WIN32
#include "desktop.h"
#else
#include "headless.h"
#endif
static int run(U*r,U pc,int irq){
 cur=r;
 unsigned stalls=0;while(!stop){
 U reason=execute(r,pc,1024);pc=r[15];
 if(irq&&pc==0x27e3c00)return 1;
 if(gxirq&&!irq){gxirq=0;U ir[20]={[13]=0x27e3f7c,[14]=0x27e3c00,[17]=0x92};if(!run(ir,read4(0x27e002c),1))return 0;cur=r;continue;}
 if(pendingSave&&!irq){U msg=pendingSave;pendingSave=0;serviceSave(msg);U ir[20]={11,1,1,[13]=0x27e3f7c,[14]=0x27e3c00,[17]=0x92};if(!run(ir,read4(0x20e369c+44),1))return 0;cur=r;}
 if(cardirq&&!irq){cardirq=0;U ir[20]={[13]=0x27e3f7c,[14]=0x27e3c00,[17]=0x92};U cb=read4(0x27e0000+19*4);if(!run(ir,cb,1))return 0;cur=r;continue;}
 if((packet&0xffff003f)==0x40400008&&!irq){packet=0;U ir[20]={8,0x300e400,[13]=0x27e3f7c,[14]=0x27e3c00,[17]=0x92};if(!run(ir,read4(0x20e369c+32),1))return 0;cur=r;}
 if(packet==0xc0000006&&!irq){if(read2(0x20e9f94)&&!read4(0x20e9f84)){write4(0x20e9f84,65536);write4(0x20e9f90,65536);}write2(0x27fffaa,touch);write2(0x27fffac,touch>>16);packet=0;U ir[20]={6,0x3008000,[13]=0x27e3f7c,[14]=0x27e3c00,[17]=0x92};U cb=read4(0x20e369c+24);if(!run(ir,cb,1))return 0;cur=r;}
#include "wm.h"
 /* Finish an exhausted reader when the stopped stream is still busy. */
 if(pc==0x202528c&&!irq&&r[2]>=0x2004000&&r[2]<0x23fffc0&&read1(r[2]+0x3a)&&!read1(r[2]+0x3b)){
  U ir[20]={[13]=0x27e3f7c,[14]=0x27e3c00,[17]=0x92};
  U base=r[2]-0x4000,slot=read4(r[2]+0x30);
  if(slot<4){
   U ring=base+slot*0x100c,index=read4(ring+0x1000);
   U reader=index<1024?read4(ring+4*index):0;
   if(reader>=0x2000000&&reader<=0x23fffe0&&read1(reader+12)&&!read4(reader+24)){
    ir[0]=reader;if(!run(ir,0x20250e8,1))return 0;
   }
  }
  cur=r;
 }
 if(reason==0&&pc!=0x2045b00&&pc!=0x202528c){if(++stalls>5000)break;continue;}stalls=0;
 switch(pc){
 case 0x204a3f0:pc=(keys&4)?0x204a434:0x204a42c;continue;
 case 0x20080e4:write4(r[1]+64,svc);break;
 case 0x2008130:saved=r[1];break;
 case 0x2008134:svc=read4(r[0]+64);break;
 case 0x2008138:back=read4(r[0]+60);break;
 case 0x2008144:setPS(saved,9);pc=back-4;continue;
 case 0x20006a5:case 0x20006a4:pc=r[14];continue;
 case 0x20000fe:case 0x20000ff:
 {U w=r[2]&0x4000000?4:2;for(U k=0;k<(r[2]&0x1fffff);k++)put(r[1]+k*w,get(r[0]+(r[2]&0x1000000?0:k*w),w),w);}
 pc=r[14];continue;
 case 0x2000bd0:case 0x2000bec:case 0x2000c00:
 r[18]=pc;continue;
 case 0x2045b00:case 0x202528c:case 0x2009074:case 0x20070a4:{
 if(irq)goto end;
 U ir[20]={[13]=0x27e3f7c,[14]=0x27e3c00,[17]=0x92};
 frames++;
 if(net.ready){write4(0x27fff8c,read4(0x27fff8c)|1024);radioTick();}
 checkPendingSave(frames);
 if(noFail&&(read4(0x4000000)&0x1007)==0x1005){
  U player=read4(0x20f0d74);
  if(player>=0x20f0000&&player<0x23fff80&&read4(player)==0x20cdf5c&&read4(player+0x30)<0x8000)write4(player+0x30,0x8000);
 }
 ticks+=8747;write4(0x20e3654,ticks>>16);
#ifndef _WIN32
 mixFrame();
#endif
 if(!present())return 1;if(!run(ir,read4(0x27e0000),1))return 0;
 cur=r;if(reason==2)pc=0x20079c0;else if(reason==3)r[18]=pc;continue;}
 default:fprintf(stderr,"exit reason %u\n",reason);goto end;
 }
 pc+=4;
 }
end:

 printf("Stopped at %08X, LR %08X. Extra sectors %u, refreshes %u, last I/O %08X\n",pc,r[14],reads,frames,lastIO);
 for(int i=0;i<16;i++)printf("%08x%c",r[i],(i%4==3)?'\n':' ');
 return 0;
}
void continueOriginal(B*ports,B*obj,B*p,B*o){
 io=ports;memcpy(video+0x600000,obj,131072);
 U r[20]={0};memcpy(r,regSnap,60);cur=r;setPS(regSnap[16],9);
 svc=regSnap[17];saved=regSnap[18];back=regSnap[19];
#ifdef _WIN32
 if(!loadSave()){MessageBoxW(NULL,L"Save is locked or damaged. Close other copies or choose another profile. No files were replaced.",L"On Tour DX",MB_OK|MB_ICONWARNING);return;}
 if(saveWarning==2)MessageBoxW(NULL,L"Recovered your previous save from the backup.",L"On Tour DX",MB_OK);
#endif
 if(!run(r,0x2001ed4,0))stop=1;

#ifdef _WIN32
 sessionNote(stop?"engine stopped unexpectedly":"engine returned");
#endif
 flushSave();
#ifdef _WIN32
 if(saveWarning==1)MessageBoxW(NULL,L"Could not save progress. Check free space and folder access.",L"On Tour DX",MB_OK|MB_ICONWARNING);
 finishPlay();
 if(profileLock!=INVALID_HANDLE_VALUE)CloseHandle(profileLock);
#endif
}
#ifdef _WIN32
int WINAPI wWinMain(HINSTANCE h,HINSTANCE prev,PWSTR cmd,int show){
 int argc=0;wchar_t **argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 if(argv&&argc>1&&wcslen(argv[1])<PATH_LEN){
  wchar_t *ext=wcsrchr(argv[1],L'.');
  if(ext&&!_wcsicmp(ext,L".nds")){
   DWORD n=GetFullPathNameW(argv[1],PATH_LEN,gameFile,NULL);
   if(!n||n>=PATH_LEN)*gameFile=0;
  }
 }
 sessionOpen();
 straightToGame=argv&&argc>2&&!wcscmp(argv[2],L"--play")&&gameFile[0];
 if(argv)LocalFree(argv);
 if(!configure(0,HOME)){netStop();steamQuit();closeDX();return checkUpdates?71:0;}
 sessionNote("opening game");
 rom=_wfopen(gameFile,L"rb");
 startSteamIO();
 if(!rom){MessageBoxW(NULL,L"Cannot open this game file.",L"On Tour DX",MB_OK|MB_ICONERROR);return 1;}
#else
int main(int argc,char**argv){
 rom=argc>1?fopen(argv[1],"rb"):NULL;
#endif
 if(!rom)return 1;
 int ok=bootOriginal(rom);fclose(rom);
#ifdef _WIN32
 sessionNote("shutting down");
 netStop();steamQuit();vkStop();closeDX();endSound();if(wnd)timeEndPeriod(1);
 if(!ok)MessageBoxW(NULL,L"Choose the original 128 MiB USA YGHE file. The ROM check or the startup test failed.",L"On Tour DX 1.4.2",MB_OK|MB_ICONERROR);
 else if(stop)MessageBoxW(NULL,L"The game reached an unsupported operation. Please report the last menu or song you used.",L"On Tour DX 1.4.2",MB_OK|MB_ICONINFORMATION);
#endif
 return !ok||stop;
}
