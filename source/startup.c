#include <stdio.h>
#include <stdint.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#include <wchar.h>
#endif
typedef uint32_t U;
unsigned int regSnap[20];
static unsigned char work7[65536];
unsigned char ram[0x400000],itcm[32768],dtcm[16384],pal[2048],oam[2048],source[0x20a0];
static U cp[1<<20],mode,sp[32],ime=1,fault,budget=1000000,reads;
static U scanline(void){return ++reads==1?1:0;}
static unsigned char *addr(U a){
 if(a&3){fault=1;return ram;}
 if(a-0x3800000u<65536)return work7+(a-0x3800000);
 if(a-0x1ff8000u<sizeof itcm)return itcm+(a-0x1ff8000);
 if(a-0x27e0000u<sizeof dtcm)return dtcm+(a-0x27e0000);
 if(a-0x2000000u<0x800000)return ram+(a&0x3fffff);
 if(a-0x5000000u<2048)return pal+(a&2047);
 if(a-0x7000000u<2048)return oam+(a&2047);
 fault=1;return ram;
}
/* The address and data transcripts use little-endian 32-bit values. */
static U crcFeed(U c,const unsigned char*p,U n){
 static U table[256];
 if(!table[1])for(U j=0;j<256;j++){
  U v=j;for(int k=0;k<8;k++)v=(v>>1)^((v&1)?0xedb88320u:0);
  table[j]=v;
 }
 while(n--)c=(c>>8)^table[(c^*p++)&255];
 return c;
}
static U checksum(const unsigned char*p,U n){return ~crcFeed(~0u,p,n);}
#include "registers.h"
#include "boot.h"
#include "arena.h"
#include "scheduler.h"
#include "init.h"
#include "armops.h"
#include "display.h"
#include "bridge.h"
#include "main.h"
static unsigned passed;
static int interactive;
static int check(const char*label,int ok){passed+=!!ok;if(!interactive||!ok)printf("%s   %s\n",ok?"PASS":"FAIL",label);return ok;}

static int zeros(unsigned char*p,int n){while(n--)if(*p++)return 0;return 1;}
static int boot(FILE*f){
 unsigned char romHeader[352];
 if(!f||fseek(f,0,SEEK_END)||ftell(f)!=134217728L||fseek(f,0,SEEK_SET))return 0;
 if(fread(romHeader,1,sizeof romHeader,f)!=sizeof romHeader||
    checksum(romHeader,sizeof romHeader)!=0x6c32927au)return 0;
 if(fseek(f,0x4000,SEEK_SET)||fread(ram,1,0xe43b8,f)!=0xe43b8||checksum(ram,0xe43b8)!=ARMCRC)return 0;
 if(fseek(f,0xe8400,SEEK_SET)||fread(aux,1,sizeof aux,f)!=sizeof aux||checksum(aux,sizeof aux)!=ARM7CRC)return 0;
 memcpy(ram+0x380000,aux,sizeof aux);
 if(!interactive)puts("On Tour  /  ARM9 native engine 17\nEntry 0x02000800");
 memcpy(source,ram+0xe2300,sizeof source);
 memset(ram+0xe43b8,0xa5,0xf57e0-0xe43b8);
 memset(itcm,165,sizeof itcm);memset(dtcm,165,sizeof dtcm);
 memset(pal,165,1024);memset(oam,165,1024);
 U r[16]={0};
 int ok=check("Reached 0x020008FC",startup(r,ram));
 ok&=check("Simulated display wait and interrupt control",reads==2&&!ime);
 ok&=check("Stack setup",mode==31&&sp[19]==0x27e3fc0&&sp[18]==0x27e3f7c&&r[13]==0x27e2f7c);
 int objects=1;
 for(int i=0;i<1024;i+=4)objects&=load(ram,0x7000000+i,4)==512;
 ok&=check("Palette and sprite memory",zeros(pal,1024)&&objects);
 ok&=check("Instruction memory relocation",!memcmp(source,itcm,0x2040)&&zeros(itcm+0x2040,32));
 ok&=check("Data memory relocation and IRQ pointer",!memcmp(source+0x2040,dtcm,96)&&zeros(dtcm+96,0x4000-100)&&load(ram,0x27e3ffc,4)==0x1ff9d54);
 ok&=check("Main RAM zero initialization",zeros(ram+0xe2300,0xf57e0-0xe2300));
 U initial=r[13];
 int reached=fn8fc(r,ram);
 ok&=check("Entered OS setup and returned to 0x020085F0",reached&&r[13]==initial-16&&load(ram,initial-4,4)==0x2000900&&load(ram,initial-12,4)==0x2036aa8);
 U low[]={0x20f57e0,0,0,0x1ffa060,0x27e0080,0x27ff000,0x37f8000};
 U high[]={0x23e0000,0,0,0x2000000,0x27e0080,0x27ff680,0x37f8000};
 int bounds=load(ram,0x20e35b4,4)==1;
 for(int i=0;i<7;i++)if(i!=1){
   U l=load(ram,0x27ffda0+i*4,4),h=load(ram,0x27ffdc4+i*4,4);
   if(!interactive)printf("       Arena %d   %08X - %08X\n",i,l,h);
   bounds&=l==low[i]&&h==high[i];
 }
 ok&=check("Memory arena limits",bounds);
 ok&=check("Repeated arena initialization returns safely",fn8630(r,ram)&&r[13]==initial-16&&!fault);
 if(!ok)return -1;
 memset(ram+0xe369c,0xa5,128);
 if(!silent){
  step7(0);step7(8);step7(0);
  ok&=check("ARM7 retries after a wrong echo",peer==7&&retries==1&&posted==3);
  memset(sr,0,sizeof sr);peer=posted=finished=retries=0;step7(0);
 }
 int sync=fn85f0(r,ram);
 if(silent){
   int timeout=!sync&&!budget&&!fault;
   check("No ARM7 response stops at instruction limit",timeout);
   return timeout?1:-1;
 }
 ok&=check("IPC initialization and 32 cleared callback slots",sync&&load(ram,0x20e3698,2)==1&&zeros(ram+0xe369c,128)&&fifo==0xc408);
 ok&=check("Receive interrupt vector and mask",load(ram,0x27e0048,4)==0x2009aa4&&ie==0x40000&&!flags&&!ime);
 if(!interactive)printf("       IPC trace   %llX\n",(unsigned long long)history);
 ok&=check("ARM7 and ARM9 synchronization",finished&&!retries&&posted==9&&exchanges==9&&history==0x876543210ULL);
 ok&=check("Return to 0x020085F4 with restored stack and IRQ state",sync&&initial-16==r[13]&&!irqMask&&!fault);
 if(!ok)return -1;
 memset(addr(0x27fffc0),165,40);
 memset(addr(0x27e0068),165,8);
 int advance=fn85f4(r,ram);
 ok&=check("Shared lock owner and lock table",load(ram,0x27ffff0,4)==127&&load(ram,0x27ffff4,2)==127&&load(ram,0x27fffb0,4)==0xffffffffu&&load(ram,0x27fffb4,4)==0xffff0000u&&zeros(addr(0x27fffc0),40));
 ok&=check("External memory control",exmem==0x880);
 ok&=check("Memory protection register writes",cp[0x60001]==0x200002b&&cp[0x60002]==0x23e0021);
 ok&=check("Interrupt stack markers",zeros(addr(0x27e0068),8)&&load(ram,0x27e3f7c,4)==0xfddb597d&&load(ram,0x27e2f80,4)==0x7bf9dd5b);
 ok&=check("Default exception handler pointers",load(ram,0x27ffd9c,4)==0x2008a1c&&load(ram,0x27e3fdc,4)==0x2008a1c);
 ok&=check("Returned to 0x02008608",advance&&!fault&&initial-16==r[13]&&!irqMask);
 if(!ok)return -1;
 memset(addr(0x20e366c),165,16);
 int advanced=fn8608(r,ram);
 ok&=check("Shared RAM selection and DMA setup writes",wram==3&&!dma[0]&&!dma[1]&&dma[2]==0x81400001);
 ok&=check("Interrupt state and cleared timer data",ie==0x40000&&load(ram,0x20e3668,2)==1&&zeros(addr(0x20e366c),16));
 ok&=check("Returned to 0x02008610",advanced&&!fault&&initial-16==r[13]&&!irqMask);
 if(!ok)return -1;
 memset(addr(0x20e3680),165,22);
 int threads=fn8610(r,ram);
 ok&=check("Nine cleared entries and control word",zeros(addr(0x20e3680),22));
 ok&=check("Main and idle thread list",load(ram,0x20e3360,4)==0x20e342c&&load(ram,0x20e3494,4)==0x20e336c&&load(ram,0x20e33dc,4)==32);
 ok&=check("Idle context and stack guards",load(ram,0x20e33ac,4)==0x2007fd4&&load(ram,0x20e34ec,4)==0x7bf9dd5b&&load(ram,0x20e35b0,4)==0xfddb597d);
 ok&=check("Thread initialization returned",threads&&r[13]==initial-16&&!fault);
 if(!ok)return -1;
 U r7[16]={0};r7[13]=0x380fa00;
 int service=fn386fc0(r7,ram);
 ok&=check("ARM7 channel 12 registration",service&&r7[13]==0x380fa00&&load(ram,0x3808c5c,4)==0x37fee58&&load(ram,0x27fff8c,4)==4096);
 int ready=fn8618(r,ram);
 ok&=check("ARM9 channel 12 registration",load(ram,0x20e36cc,4)==0x2008ec8&&load(ram,0x27fff88,4)==4096);
 ok&=check("Returned to 0x0200861C",ready&&r[13]==initial-16&&!fault&&!irqMask);
 if(!ok)return -1;
 if(postFlag)puts("POSTFLG set probe");else if(!interactive)puts("Test uses POSTFLG clear, empty cartridge metadata and direct ARM7 calls.");
 store(ram,0x27ffc30,2,65535);
 store(ram,0x20e2bec,4,0xdeadbeef);
 int registered=fn38f2d4(r7,ram);
 ok&=check("ARM7 channel 13 registration",registered&&load(ram,0x27fff8c,4)==0x3000&&load(ram,0x3808c60,4)==0x38072ec);
 int result=fn861c(r,ram);
 if(postFlag){int stopped=!result&&!fault&&postStop==0x2002694&&ime==1&&ie==0x40000&&r[0]==64;check("POSTFLG set stops before 0x02002454",stopped);return ok&&stopped?1:-1;}
 ok&=check("BIOS word fill and lock ID allocation",load(ram,0x20e2bec,2)==0&&load(ram,0x20e2bee,2)==64&&load(ram,0x27fffb0,4)==0x7fffffff);
 ok&=check("ARM9 channel 13 and 17 handlers",load(ram,0x20e36d0,4)==0x2002864&&load(ram,0x20e36e0,4)==0x20028e4&&load(ram,0x27fff88,4)==0x23000);
 ok&=check("Worker linked between main and idle threads",load(ram,0x20e3494,4)==0x20e2ce0&&load(ram,0x20e2d48,4)==0x20e336c&&load(ram,0x20e2d44,4)==1);
 ok&=check("Worker entry, priority and stack bounds",load(ram,0x20e2d20,4)==0x200299c&&load(ram,0x20e2d50,4)==20&&load(ram,0x20e2d70,4)==0x20e2df0&&load(ram,0x20e2d74,4)==0x20e31f0);
 ok&=check("Returned to 0x02008620 on test path",result&&initial-16==r[13]&&!fault&&!irqMask);
 if(!ok)return -1;
 memcpy(addr(0x27ffe00),romHeader,352);
 memset(addr(0x20e2320),165,96);
 int arm7ok=fn38c9f4(r7,ram);
 int finishedOS=fn8620(r,ram);
 ok&=check("Header copy from supplied ROM",!memcmp(addr(0x27ffa80),romHeader,352)&&cacheRequests==1);
 ok&=check("High priority worker entered and blocked",started&&paused&&load(ram,0x20e2484,4)==0x20e23c4&&load(ram,0x20e2428,4)==0);
 ok&=check("Main thread selected again",load(ram,0x20e3360,4)==0x20e342c);
 ok&=check("Card handlers registered",load(ram,0x20e36c8,4)==0x2001d20&&load(ram,0x20e36d4,4)==0x2001f2c);
 ok&=check("Channel 8 registration",arm7ok&&load(ram,0x20e36bc,4)==0x2012938&&load(ram,0x27fff8c,4)==0x3100);
 ok&=check("OS initialization return to 0x02036AA8",finishedOS&&load(ram,initial-12,4)==0x2036aa8&&r[13]==initial-8&&!irqMask&&!fault);
 if(!ok)return -1;
 int five=fn3a6a50(r7,ram);
 int heaps=fn36aa8(r,ram);
 ok&=check("Channel 5 readiness and handler",five&&load(ram,0x3808c40,4)==0x27f6080&&load(ram,0x20e36b0,4)==0x2009cd4);
 ok&=check("Timer configuration",timer[1]==193&&!timer[0]&&load(ram,0x20e3648,2)==3&&ie==0x40008);
 ok&=check("Return to 0x02000900",heaps&&!fault&&r[13]==initial&&load(ram,initial-4,4)==0x2000900);
 ok&=check("Main and secondary heap contents",checksum(addr(0x20f57e0),0x2ea820)==0xca207005u&&checksum(addr(0x27e0080),4096)==0x49388887u);
 if(!ok)return -1;
 r[14]=0x2000904;
 r[13]-=8;store(ram,r[13],4,r[4]);store(ram,r[13]+4,4,r[14]);
 r[4]=load(ram,0x20112a0,4);
 recording=1;
 for(int j=0;j<55;j++){
  r[0]=load(ram,r[4],4);r[14]=0x2011288;
  if(!constructors[j](r,ram)){fault=1;break;}
  r[4]+=4;
 }
 recording=0;
 r[0]=load(ram,r[4],4);
 ok&=check("First 55 startup functions and 546 memory writes",!fault&&traceCount==1092&&checksum((unsigned char*)trace,sizeof trace)==0xc0be0c78u&&r[0]==0x208c638);
 if(!ok)return -1;
 int channels=fn38c9dc(r7,ram);
 ok&=check("ARM7 channels 6, 9, 8 and 4",channels&&(load(ram,0x27fff8c,4)&0x350)==0x350);
 collect=1;
 int done=run_init(r,ram);
 collect=0;
 ok&=check("All 138 initializer entries returned",done&&r[13]==initial-4);
 ok&=check("Remaining non-stack memory writes",used==26838&&checksum((unsigned char*)events,used*4)==0x8938b004);
 if(!ok)return -1;
/* MAIN */
 ok&=check("ARM7 channel 7 registration",fn38b0dc(r7,ram)&&load(ram,0x3808c48,4)==0x380360c);
 ok&=check("ARM7 channel 11 registration and worker setup",startService(ram)&&load(ram,0x3808c58,4)==0x38041ac&&load(ram,0x27fff8c,4)==0x3bf0);
 if(!ok)return -1;
 store(ram,0x27ff800,4,TEST_CARD_ID);store(ram,0x27ffc00,4,TEST_CARD_ID);
 budget=65000000;
 used=0;cart=f;collect=1;memset(saveMemory,0xff,sizeof saveMemory);
 portWrite(0x4000204,2,exmem);portWrite(0x4000208,4,ime);portWrite(0x4000210,4,ie);
 int ran=run_main(r,ram);
 collect=0;
 U fat=0;memcpy(&fat,romHeader+0x48,4);
 unsigned char original[512];
 ok&=check("First 512-byte read matches ROM file allocation table",firstOffset==fat&&!fseek(f,fat,SEEK_SET)&&fread(original,1,512,f)==512&&!memcmp(firstSector,original,512));
 ok&=check("Build 12 memory trace through first ID command",used>=438*3&&checksum((unsigned char*)events,438*12)==0xbc5beafeu);
 ok&=check("5,156 sector reads with matching addresses and data",transfers==5156&&pos==512&&~readCRC==0xcc6f11edu);
 ok&=check("Build 13 ARM9 write trace",used>=1447799*3u&&checksum((unsigned char*)events,1447799*12)==0x5daf564fu);
 ok&=check("Build 13 ARM7 write trace",auxUsed>=106*3u&&checksum((unsigned char*)auxTrace,106*12)==0x724a6dffu);
 if(noGripTest){
  ok&=check("437 simulated cartridge ID responses",idReads==437&&idRequests==idReads&&!waitingID);
  ok&=check("ARM9 submitted the channel 7 and 11 messages",fifoCount==6&&sent[0]==0x83916007u&&sent[1]==0x2b&&sent[2]==0x8388c82bu&&sent[3]==0xab&&sent[4]==0x1ab&&sent[5]==0x83916607u);
  ok&=check("ARM7 accepted the request and ARM9 handled its reply",accepted&&replyHandled&&replyCount==3&&reply==0x6b);
  ok&=check("Three status reads from the in-memory save chip",statusReads==3&&transactions==4&&!spiCtl&&!spiState);
  ok&=check("Read the first byte of a blank 512-byte save",saveReads==1&&!firstAddress&&load(ram,0x20e24a0,1)==255);
  ok&=check("ARM7 worker finished both save requests",workerRegs[13]==workerSP-24&&load(ram,0x20e2320,4)==0);
  ok&=check("277 ARM7 writes match the reference",auxUsed==277*3u&&checksum((unsigned char*)auxTrace,auxUsed*4)==0x60dc9e4fu);
  ok&=check("Display setup and 81 sprite transfers",dmaCount==166&&videoClears==81&&videoCopies==81&&biosFills==7);
  ok&=check("34 simulated screen refreshes",refresh==34&&biosDelays==34&&load(ram,0x20f0e3c,4)==34);
  ok&=check("Sprite pixels and palette match the reference",checksum(objVRAM,10368)==0x0de69f8b&&checksum(pal+0x7e0,32)==0x9d291b76);
  ok&=check("Sprite positions match the reference",checksum(oam+1024,1024)==0x6e25867a);
  ok&=check("1,458,955 ARM9 writes match the reference",used==1458955*3u&&checksum((unsigned char*)events,used*4)==0x6690a012u);
  ok&=check("Reached the Guitar Grip warning",ran&&!fault&&lastPC==0x2036eac&&r[13]==0x27e2ec8);
  ok&=check("81 visible sprites and a complete fade",objectsDrawn==81&&checksum((unsigned char*)frames,sizeof frames)==0x32d3c0e8u);
  ok&=check("No accessory returned on the disconnected path",!gripSeen&&!gripInstalled);
  printf("Detached test %s. %u checks passed.\n",ok?"complete":"failed",passed);
  return ok?1:-1;
 }
 int connected=ran;
 ok&=check("ARM9 sent the original card commands",fifoCount==16&&sent[0]==0x83916007u&&sent[1]==0x2b&&sent[2]==0x8388c82bu&&sent[3]==0xab&&sent[4]==0x1ab);
 ok&=check("ARM7 accepted the request and ARM9 handled its reply",accepted&&replyHandled);
 ok&=check("Game recognized a virtual Guitar Grip",gripSeen==1);
 ok&=check("Clock callback decoded the fixed test time",clockOK);
 ok&=check("Startup returned to main at 0x02000BAC",returnedMain&&idReads==438&&idRequests==438);
 ok&=check("Two screen refreshes with the virtual grip",gripFrames==2&&load(ram,0x20f0e3c,4)==2);
 ok&=check("ARM7 first save write, verify, read, second write and verify",sent[11]==0x22b&&sent[12]==0x26b&&sent[13]==0x1ab&&sent[14]==0x22b&&sent[15]==0x26b);
 ok&=check("Both EEPROM halves written and verified",cardReadsDone==4&&saveReads==1537&&transactions==122&&pageWrites==32&&bytesWritten==512&&delays7==32&&!writeEnable&&!spiState);
 ok&=check("Blank save initialization matches original ARM run",checksum(saveMemory,512)==0xfc0e85a4u);
 ok&=check("ARM9 received success for the second verification",connected&&!fault&&lastPC==0x2001ed4&&r[1]==0&&r[13]==0x20e28f0&&load(ram,0x20e2320,4)==0);
 ok&=check("12,381 ARM7 writes match reference",auxUsed==12381*3u&&checksum((unsigned char*)auxTrace,auxUsed*4)==0x8d51a6cdu);
 ok&=check("1,453,783 ARM9 writes match reference",used==1453783*3u&&checksum((unsigned char*)events,used*4)==0xbe9ce194u);
 if(!ok)printf("CPU %x / %x, %u writes, %u auxiliary writes, %u packets, %u bytes saved, %u delays.\n",lastPC,servicePC,used/3,auxUsed/3,fifoCount,bytesWritten,delays7);
 if(ok)memcpy(regSnap,r,16*sizeof(U));
 if(ok){
  if(!interactive)printf("Checkpoint passed. All %u checks passed.\n",passed);
  puts("Virtual Guitar Grip connected. No DS accessory needed.");
  if(!interactive)puts("Both halves of the test save were written and verified in memory.");
 }else printf("Test failed. Last ARM9 instruction 0x%08X, service instruction 0x%08X.\n",lastPC,servicePC);
 return ok?1:-1;
}

int bootOriginal(FILE *f){
 interactive=1;
 int ok=boot(f);
 if(ok!=1)return 0;
 extern void continueOriginal(unsigned char *,unsigned char *,unsigned char *,unsigned char *);
 continueOriginal(ports,objVRAM,pal,oam);return 1;
}
