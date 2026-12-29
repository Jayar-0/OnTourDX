/* Use the supplied DX artwork on the launcher and original title menu.
   Match tile signatures on the noninteractive display, independent of input. */
#if defined(DX_PRIVATE_LOGO) || defined(DX_LAUNCHER_LOGO)
__asm__(".pushsection .data\n.balign 4\n.globl dxLogo\ndxLogo:\n.incbin \"dx.bgra\"\n.popsection\n");
extern const U dxLogo[];
#else
static const U dxLogo[1]={0};
#endif
static U dxPanel[1080*1440],dxSmall[192*256];
static int dxMenu,dxReady;
static int titleArt(void){
#ifndef DX_PRIVATE_LOGO
 return 0;
#else
 return read4(0x4000000)==0x80211918&&read4(0x60060e0)==0x1e1c1c5b&&
        read4(0x600a140)==0x8c010101&&read4(0x6007d04)==0x27033939;
#endif
}
static U mixDX(U c,U bg){
 U a=c>>24,t=0;
 for(int i=0;i<=16;i+=8)t|=((((c>>i)&255)*a+((bg>>i)&255)*(255-a)+127)/255)<<i;
 return t;
}
static void makePanel(void){
 if(dxReady)return;
 dxReady=1;U seed=201;
 for(int y=0;y<1440;y++)for(int x=0;x<1080;x++){
  float u=(x-532)/540.f,v=(y-669)/720.f;
  float f=1.f-.47f*(u*u+v*v);
  float a=atan2f(v,u)*8.f;
  f+=.09f*sinf(a*3)+.05f*sinf(a*5+.6f);
  if(f<0)f=0;if(f>1)f=1;
  seed=seed*1664525u+1013904223u;
  int grain=(seed>>28)-8;
  int r=97+146*f+grain,g=24+157*f*f+grain,b=9+15*f+grain/2;
  U c=(r<<16)|(g<<8)|b;
#ifdef DX_PRIVATE_LOGO
  if(x>=28&&x<1052&&y>=226&&y<1214)c=mixDX(dxLogo[(y-226)*1024+x-28],c);
#endif
  dxPanel[y*1080+x]=c;
 }
 for(int y=0;y<256;y++)for(int x=0;x<192;x++){
  U r=0,g=0,b=0;
  for(int i=0;i<5;i++)for(int j=0;j<5;j++){
   U c=dxPanel[(y*1440/256+i)*1080+x*1080/192+j];
   r+=c>>16;g+=(c>>8)&255;b+=c&255;
  }
  dxSmall[y*192+x]=(r/25<<16)|(g/25<<8)|b/25;
 }
}
static void drawDX(void){
 dxMenu=titleArt();
 if(!dxMenu)return;
 makePanel();
 for(int y=0;y<256;y++)memcpy(pixels+384*y,dxSmall+192*y,192*sizeof(U));
 memset(useStage,0,sizeof useStage);
}
