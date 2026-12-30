 if(net.ready&&wm&&!irq&&(read2(wm)!=10||frames>=lastScan)){
  U m=wm;wm=0;U id=read2(m);
  write2(m+2,0);
  U scan=read4(m+4);
  switch(id){
  case 3:wmState=read4(m+8);write2(wmState,1);break;
  case 5:write2(wmState,2);write2(wmState+0x3c,0x7ff);write2(0x27ffcfa,0x7ff);break;
  case 30:write2(m+8,read2(m+6));write2(m+10,5);break;
  case 8:if(!joined){memset(mem(m+4),0,60);write2(wmState,7);write2(wmState+0x9c,1);}break;
  case 10:lastScan=frames+8;write2(wmState,5);write2(m+8,beacon?5:4);
   if(beacon){memset(mem(scan),0,192);write2(scan,44);write4(scan+4,0x234502);write2(scan+8,1);write2(scan+0x36,1);write2(scan+0x3c,26);write4(scan+0x44,0x400539);write2(scan+0x48,1);write2(scan+0x4a,0x30a);memcpy(mem(scan+0x50),"OnTour DX",10);write4(scan+0x4c,0x2000200);}
   break;
  case 11:write2(wmState,2);break;
  case 12:write2(wmState,8);write2(wmState+0x9c,1);write2(m+8,7);write2(m+10,1);joined=1;netPut(4,NULL,0);break;
  case 14:memset(mem(m+4),0,60);write2(m+4,10);write2(wmState,9+guest);write4(wmState+12,1);write2(wmState+0x188,guest);
    mpOn=1;if(!guest)netPut(3,NULL,0);break;
  case 15:{
    U size=read4(m+8),port=read4(m+16),cb=read4(m+24),arg=read4(m+28);
    if(size>512||port>15||scan-0x2000000u>0x3ffe00)return 0;
    netPut(16+port,mem(scan),size);
    write2(m,0x81);write2(m+4,20);write2(m+6,port);write2(m+0x1a,++serial);
    write4(m+28,cb);write4(m+32,arg);break;
   }
  }
  U ir[20]={10,m,0,[13]=0x27e3f7c,[14]=0x27e3c00,[17]=0x92};
  if(!run(ir,read4(0x20e36c4),1))return 0;cur=r;continue;
 }
 if(net.ready&&packet==0x48005&&!irq){packet=0;write4(0x27ffdec,0x563412);U ir[20]={5,0x9200,0,[13]=0x27e3f7c,[14]=0x27e3c00,[17]=0x92};if(!run(ir,read4(0x20e36b0),1))return 0;cur=r;continue;}
