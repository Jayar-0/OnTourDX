/* File-backed card bus. The chip ID is a 128 MiB test device.
   The reference model has the same immediate transfers, with no timing. */
#define TEST_CARD_ID 0x00007fc2u
static unsigned char ports[8192],sector[512],firstSector[512];
static FILE*cart;
static U sent[16],firstOffset,readCRC=~0u;
static U offset,pos,transfers,idRequests,idReads,waitingID,dmaCount,fifoCount;
static U portRead(U a,U n){
 U v=0;
 if(a==0x4100010){
  if(waitingID){waitingID=0;idReads++;ports[0x1a7]&=127;return TEST_CARD_ID;}
  if(!transfers||pos>=512||n!=4){fault=1;return 0;}
  memcpy(&v,sector+pos,4);pos+=4;if(pos==512)ports[0x1a7]&=127;return v;
 }
 U j=a-0x4000000;
 if(j>sizeof ports-n){fault=1;return 0;}
 memcpy(&v,ports+j,n);
 if(j==0x184&&n==2)return 0x8101;
 if(j==0x1a4&&waitingID)return (v|0x800000)&0x7fffffff;
 if(j==0x1a4&&ports[0x1a8]==0xb7&&transfers&&pos<512){
  v|=0x800000;if(pos==508)v&=0x7fffffff;
 }
 return v;
}
static unsigned char objVRAM[131072];
static U videoClears,videoCopies;
static unsigned char* dmaSpan(U a,U count){
 if(a>=0x4000000&&a-0x4000000u<=sizeof ports&&count<=sizeof ports-(a-0x4000000u))
  return ports+(a-0x4000000u);
 if(a>=0x2000000&&a-0x2000000u<=sizeof ram&&count<=sizeof ram-(a-0x2000000u))
  return ram+(a-0x2000000u);
 if(a>=0x6600000&&a-0x6600000u<=sizeof objVRAM&&count<=sizeof objVRAM-(a-0x6600000u))
  return objVRAM+(a-0x6600000u);
 return NULL;
}
static void portWrite(U a,U n,U v){
 U j=a-0x4000000;
 if(j>sizeof ports-n){fault=1;return;}
 memcpy(ports+j,&v,n);
 if(j==0x188){
  if(n!=4||fifoCount>=16){fault=1;return;}
  sent[fifoCount++]=v;
 }
 if(j==0x1a4&&(v>>31)){
  if(waitingID||(transfers&&pos!=512)){fault=1;return;}
  if(ports[0x1a8]==0xb8){idRequests++;waitingID=1;return;}
  if(ports[0x1a8]!=0xb7){fault=1;return;}
  offset=0;for(int k=0;k<4;k++)offset=(offset<<8)|ports[0x1a9+k];
  if(offset>134217728-512||fseek(cart,offset,SEEK_SET)||fread(sector,1,512,cart)!=512){fault=1;return;}
  if(!transfers){firstOffset=offset;memcpy(firstSector,sector,512);}
  readCRC=crcFeed(readCRC,(const unsigned char*)&offset,4);
  readCRC=crcFeed(readCRC,sector,512);
  transfers++;pos=0;
 }
 if((j==0xb8||j==0xc4||j==0xd0||j==0xdc)&&n==4&&(v>>31)){
  U src=portRead(a-8,4),dst=portRead(a-4,4),size=v&(1<<26)?4:2;
  U step=(v>>23)&3,count=v&0x1fffff;
  if((v>>27&7)||(v>>21&3)||(step!=0&&step!=2)||!count){fault=1;return;}
  unsigned char *from=dmaSpan(src,step?size:count*size),*to=dmaSpan(dst,count*size);
  if(!from||!to){fault=1;return;}
  if(step)for(U k=0;k<count;k++)memmove(to+k*size,from,size);
  else memmove(to,from,count*size);
  if(dst>=0x2000000&&dst<0x2400000)videoClears++;
  if(dst>=0x6600000&&dst<0x6620000)videoCopies++;
  ports[j+3]&=127;dmaCount++;
 }
}
