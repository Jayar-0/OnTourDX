/* Provide the accessory metadata as the card service reaches the Slot-2 check.
   Run the actual detection function on both connected and detached paths. */
static U clockOK,gripSeen,returnedMain,gripFrames,cardReadsDone,noGripTest;
static int attachGrip(void){
 if(gripInstalled||fifoCount!=5)return 0;
 gripInstalled=1;
 /* Selected metadata for a synthetic type-25 Slot-2 accessory. */
 memset(addr(0x27ffc30),0,12);
 memcpy(addr(0x27ffc30),&slotID,2);
 return 1;
}
/* The input to the original clock reply encoder is a fixed BCD time.
   No PC clock, hardware timer or independently scheduled ARM7 is needed. */
static int clockSample(unsigned char *mem){
 if(!gripInstalled||clockOK||fifoCount!=6||sent[5]!=0x48005)return 0;
 U args[16]={(sent[5]>>14)&127},ps=31;
 U destination=load(mem,0x20e3728,4);
 args[13]=0x380f000;args[14]=0x380fe00;
 const unsigned char bcd[]={0x12,0x34,0x56,0};
 memcpy(addr(0x27ffdec),bcd,sizeof bcd);
 if(!callService(mem,1,args,0x27f61c4,args[14],&ps)||reply!=0x248005||replyCount!=4)return 0;
 U interrupt[16]={reply&31,reply>>6,(reply>>5)&1};ps=0x92;
 interrupt[13]=0x27e3f7c;interrupt[14]=0x27e3c00;
 U handler=load(mem,0x20e36b0,4);
 if(handler!=0x2009cd4||!callService(mem,0,interrupt,handler,interrupt[14],&ps))return 0;
 clockOK=load(mem,destination,4)==12&&load(mem,destination+4,4)==34&&load(mem,destination+8,4)==56;
 return clockOK;
}
