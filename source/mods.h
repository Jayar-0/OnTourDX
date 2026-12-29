/* Assist modes only look at the visible heads. Keep manual strums
   available when a chord is missing or hidden behind effects. */
static int wndPlaying;
static U assistedControls(U held){
 if(!playing()||menuMode)return held;
 if(flipFrets)held=(held&~15u)|((held&1)<<3)|((held&2)<<1)|((held&4)>>1)|((held&8)>>3);
 if(autoPower){
  U a=read4(0x20f0d74);
  if(a>=0x20f0000&&a<0x23fff80&&read4(a)==0x20cdf5c&&read1(a+0x46))held|=ACT(ORANGE_F);
 }
 if(!autoMode)return held;
 static U last,frets;
 U notes=0;
 for(int k=0;k<128;k++){
  B*o=oam+8*k;U a=u16(o),h=u16(o+2),t=u16(o+4);
  if((a&768)==512||(t>>12)<12||(t&0xc00)!=0x400)continue;
  int type=((a>>14)<<2)|(h>>14);
  if(signedX(h)==4&&type==2)break;
  if(type!=10&&type!=2)continue;
  int y=256-signedX(h)-(type==10?8:16),lane=(a&255)/36;
  if(lane<4&&y>=224&&y<=230)notes|=1u<<lane;
 }
 /* A whammied sustain can move its head back across the hit line. */
 if(notes&&notes==frets&&sustaining())notes=0;
 if(notes&&frames-last>9){last=frames;frets=notes;}
 if(autoMode==2)held=(held&~15u)|(frames-last<180?frets:0);
 if(frames==last&&(held&15)==notes)held|=ACT(PICK_DOWN);
 return held;
}
