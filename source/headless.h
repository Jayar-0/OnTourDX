/* Linux verification only. Drive the actual menus via digitizer samples. */
static int present(void){
 if(frames==2200||frames==2550||frames==3450||frames==4200||frames>=5040&&frames<=5260&&frames%10==0||frames>6070&&frames%5==0||frames==5250||frames%60==0&&frames>4800||frames==5251||frames==5252||frames==5253||frames==5254||frames==5255||frames%300==0||frames==5100||frames==5700||frames%2000==0){
 raster();char name[64];sprintf(name,"frame%u.raw",frames);
 FILE*f=fopen(name,"wb");if(!f){stop=1;return 0;}
 if(fwrite(pixels,1,sizeof pixels,f)!=sizeof pixels)stop=1;
 fclose(f);printf("LCD sample %u\n",frames);
 }
 touch=0;
 static Guitar pad;U held=frames>=6095&&frames<6175?ACT(BLUE_F):0;if(frames==6116)held|=ACT(PICK_DOWN);playSample(&pad,held,(frames>=6120&&frames<6165)?100:0);touch=nextSwipe();
 static const U taps[][3]={{2300,186,96},{2600,127,96},{3080,84,100},{3500,13,144},{4300,13,144},{7800,186,96}};
 for(U n=0;n<6;n++)if(frames-taps[n][0]<8)touch=taps[n][1]*16|(taps[n][2]*16<<12)|(1<<24);
 if(frames%500==0)fprintf(stderr,"frame %u %x %x %x %x %u\n",frames,read4(0x4000000),read4(0x4001000),read4(0x400006c),read4(0x400106c),ticks);return frames<6210;
}
