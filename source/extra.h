/* User backdrop replaces only the stage pixels in the upright LCD. */
static int loadedStage;
static U stageImage[192*256];
static void drawExtras(void){
 if(!playing()||menuMode)return;
 if(customStage){
  if(!loadedStage){
   HBITMAP bmp=LoadImageW(NULL,stagePath,IMAGE_BITMAP,192,256,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
   loadedStage=-1;
   if(bmp){
    BITMAPINFO bi={0};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth=192;bi.bmiHeader.biHeight=-256;
    bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
    HDC dc=GetDC(NULL);
    if(GetDIBits(dc,bmp,0,256,stageImage,&bi,DIB_RGB_COLORS)==256)loadedStage=1;
    ReleaseDC(NULL,dc);DeleteObject(bmp);
   }
  }
  if(loadedStage==1)for(int y=0;y<256;y++)for(int x=0;x<192;x++){
   int k=y*192+x;if(!useStage[k])continue;
   pixels[y*384+x]=stageImage[k]&0xffffff;useStage[k]=0;
  }
 }
 if(streakHUD){
  U p=read4(0x20f0d74);
  if(p<0x20f0000||p>0x23fff80||read4(p)!=0x20cdf5c)return;
  U score=read4(p+0x48),streak=read4(p+0x50);
  if(streak>99999||score>99999999)return;
  static const B glyph[10][5]={{7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7}};
  for(int line=0;line<2;line++){
   U v=line?streak:score;
   int y0=4+line*15;
   for(int y=0;y<13;y++)for(int x=120;x<190;x++){
    pixels[(y+y0)*384+x]=0x0b0c14;useStage[(y+y0)*192+x]=0;
   }
   for(int i=0;i<8;i++){
    int d=v%10;v/=10;
    for(int y=0;y<10;y++)for(int x=0;x<6;x++)
     if(glyph[d][y/2]&(4>>(x/2)))pixels[(y+y0+1)*384+181-i*8+x]=line?0xffcc33:0xffffff;
    if(!v)break;
   }
  }
 }
}
