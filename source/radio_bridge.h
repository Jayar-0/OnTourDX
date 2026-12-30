/* YGHE ARM7 wireless callbacks. Remote messages contain port data only. All DS addresses, callback IDs and command buffer pointers stay local. */
static U wmState,guest,joined,beacon,lastScan,mpOn,serial;
static void radioTick(void){
 if(!net.api||net.error)return;
 if(wm&&read2(wm)!=10)return;
 B buf[520];
 int n=netGet(buf);if(!n)return;
 U type=buf[3];
 if(type==3&&guest&&n==4){beacon=1;return;}
 if(type==4&&!guest&&n==4&&mpOn&&!joined){
  joined=1;wm=0x2261ca0;memset(mem(wm),0,256);
  write2(wm,8);write2(wm+8,7);write2(wm+16,1);write2(wm+0x2c,512);write2(wm+0x2e,512);
  write2(wmState+0x182,2);write2(wmState+0x86,2);return;
 }
 if((type==30||type==28)&&mpOn&&joined&&n>=8&&n<=516&&!(n&1)){
  U data=guest?0x2263980:0x2263320;
  wm=0x2261ca0;memset(mem(wm),0,256);memset(mem(data),0,512);memcpy(mem(data),buf+4,n-4);
  write2(wm,0x82);write2(wm+4,21);write2(wm+6,type-16);
  write4(wm+8,data);write4(wm+12,data);write2(wm+16,n-4);write2(wm+18,1-guest);
  write2(wm+0x1a,++serial);write2(wm+0x20,guest);return;
 }
 net.error=1;
}
