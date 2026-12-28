/* Runtime EEPROM service, backed by the same memory used at startup. */
extern B saveMemory[512];
static U pendingSave;
static void serviceSave(U msg){
 U src=read4(0x20e232c),dstAddr=read4(0x20e2330),length=read4(0x20e2334);
 U readOp=msg==0x1ab,offset=readOp?src:dstAddr,ptr=readOp?dstAddr:src,status=0;
 if(length>512||offset>512-length||ptr<0x2000000||ptr>0x2400000-length)status=2;
 else {
 B*buffer=ram+(ptr-0x2000000);
 if(readOp)memcpy(buffer,saveMemory+offset,length);
 else if(msg==0x22b)memcpy(saveMemory+offset,buffer,length);
 else if(msg==0x26b)status=memcmp(saveMemory+offset,buffer,length)?1:0;
 else status=2;
 }
 if(msg==0x22b)saveDirty=0;
 if(!status&&msg==0x26b&&offset+length==512){saveDirty=1;saveDue=frames+2;}
 write4(0x20e2320,status);
}
