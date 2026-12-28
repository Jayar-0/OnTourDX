static int present(void){
 static Guitar pad;
 U held=0;
 if(frames==2300||frames==2600||frames==3080)held=ACT(GREEN_F);
 if(frames==2540||frames==2570||frames==2950||frames==2980||frames==3010||frames==3040)held=ACT(PICK_DOWN);
 if(frames==3500||frames==4300)held=ACT(GO_START);
 if(frames>=6095&&frames<6175)held=ACT(BLUE_F);
 if(frames==6116)held|=ACT(PICK_DOWN);
 U old=pad.held;playSample(&pad,held,0);
 touch=navigate(held,held&~old);
 if(frames>2100&&(frames<4500||frames>6050)){raster();navMarker();}
 if(frames==2300||frames==2600||frames==3080||frames==3500||frames==4300||frames==6145){
 fprintf(stderr,"MENU %d rows %d y%d play%d\n",frames,rowN,navY,!menuMode);
 char n[64];sprintf(n,"%d.raw",frames);FILE*f=fopen(n,"wb");fwrite(pixels,1,sizeof pixels,f);fclose(f);}
 return frames<6150;
}
