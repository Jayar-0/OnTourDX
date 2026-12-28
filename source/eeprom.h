/* 512-byte test EEPROM. A write-enable command latches one 16-byte page.
   No host files or physical cartridges are touched by this bus. */
unsigned char saveMemory[512];
static U spiCtl,spiData,spiState,spiCommand,spiAddress;
static U transactions,statusReads,saveReads,firstAddress,writeEnable,bytesWritten,pageWrites,delays7;
static void spiByte(U b){
 if((spiCtl&0xa000)!=0xa000){fault=1;return;}
 spiData=0;
 if(!spiState){
  if(b!=5&&b!=3&&b!=11&&b!=2&&b!=10&&b!=6&&b!=4){fault=1;return;}
  spiCommand=b;spiState=1;
 }else if(spiCommand==5){
  spiData=0xf0+2*writeEnable;statusReads++;
 }else if(spiState==1){
  spiAddress=((spiCommand&8)<<5)|b;spiState=2;
 }else if(spiCommand==3||spiCommand==11){
  if(!saveReads)firstAddress=spiAddress;
  spiData=saveMemory[spiAddress];saveReads++;spiAddress=(spiAddress+1)&511;
 }else if((spiCommand==2||spiCommand==10)&&writeEnable&&spiState<18){
  if(spiAddress!=bytesWritten){fault=1;return;}
  saveMemory[spiAddress]=b;
  spiAddress=(spiAddress&~15u)|((spiAddress+1)&15);spiState++;bytesWritten++;
 }else fault=1;
 if(!(spiCtl&64)){
  if(spiCommand==6)writeEnable=1;
  if(spiCommand==2||spiCommand==10){if(spiState!=18)fault=1;writeEnable=0;pageWrites++;}
  if(spiCommand==4)writeEnable=0;
  spiState=0;transactions++;
 }
}
