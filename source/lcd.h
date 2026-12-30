/* Upright LCD pair. Engine BG3 indexed bitmap and text tiles, 1D OBJ. */
static B useStage[192*256];
static U pixels[384*256];
static U u16(B*p){return p[0]+256u*p[1];}
#include "motion.h"
#include "dx.h"
static U rgb(U c,U bright){
 U out=0,level=bright&31;if(level>16)level=16;
 for(int k=0;k<3;k++){
 U x=c&31;c>>=5;
 if(bright>>14==1)x+=(31-x)*level/16;
 if(bright>>14==2)x-=x*level/16;
 out=out*256+x*255/31;
 }return out;
}
static void raster(void){
 static const int sizes[3][4][2]={{{8,8},{16,16},{32,32},{64,64}},{{16,8},{32,8},{32,16},{64,32}},{{8,16},{8,32},{16,32},{32,64}}};
 for(U s=0;s<2;s++){
 B*regs=io+s*4096,*v=video+s*0x200000,*obj=v+0x400000,*p=pal+s*1024;
 U ctrl=u16(regs)+65536*u16(regs+2),b=u16(regs+14),bright=u16(regs+108);
 if(!s)startMotion(ctrl);
 U colors[512];for(U i=0;i<512;i++)colors[i]=rgb(u16(p+i*2),bright);
 U *screen=pixels+192*s;
 for(U y=0;y<192;y++)for(U x=0;x<256;x++){
 U id=0;
 if(ctrl&0x800){
 if((ctrl&7)==3)id=v[y*256+x];
 else {
 U X=(x+u16(regs+28))&((b&0x4000)?511:255),Y=(y+u16(regs+30))&((b&0x8000)?511:255);
 U block=(X>>8)+(Y>>8)*(1+((b>>14)&1));
 U tile=u16(v+2048*(((b>>8)&31)+block)+((Y&248)*8+(X&248)/4));
 U tx=(X&7)^((tile&1024)?7:0),ty=(Y&7)^((tile&2048)?7:0);
 U base=((b>>2)&15)*16384;
 if(b&128)id=v[base+(tile&1023)*64+ty*8+tx];
 else {id=v[base+(tile&1023)*32+ty*4+tx/2]>>((tx&1)*4)&15;if(id)id+=16*(tile>>12);}
 }}
 int overlay=render3D()&&!s&&visible3&&(ctrl&0x108)==0x108;
 if(!s&&(gpu||vkActive||hd||customStage))useStage[(255-x)*192+y]=overlay;
 U solid=(!hd&&!gpu&&!vkActive&&overlay)?stage[y*256+x]:0;
 screen[(255-x)*384+y]=(solid&32768)?rgb(solid,bright):colors[id];
 }
 if(!(ctrl&0x1000))continue;
 for(int k=127;k>=0;k--){
 B*o=oam+s*1024+8*k;
 U a=u16(o),h=u16(o+2),t=u16(o+4);
 if((a&768)==512||a>>14==3)continue;
 const int *sz=sizes[a>>14][h>>14];U w=sz[0],height=sz[1];
 Item*layer=s?NULL:motionSprite(k,a,h,t,w,height);
 U start=(t&1023)*(32u<<((ctrl>>20)&3));
 for(U y=0;y<height;y++)for(U x=0;x<w;x++){
 U X=(h+x)&511,Y=(a+y)&255;
 if(X>=256||Y>=192)continue;
 U tx=(!(a&256)&&(h&4096))?w-x-1:x,ty=(!(a&256)&&(h&8192))?height-1-y:y;
 U off=((ty/8)*(w/8)+tx/8)*64+8*(ty&7)+(tx&7);
 U col=(a&8192)?obj[start+off]:(obj[start+off/2]>>(4*(off&1))&15);
 if(!col)continue;
 if(!(a&8192))col+=16*(t>>12);
 if(layer){atlas[layer->tex+(w-1-x)*512+y]=0xff000000u|colors[256+col];continue;}
 if(!s&&(gpu||vkActive||hd||customStage))useStage[(255-X)*192+Y]=0;
 screen[(255-X)*384+Y]=colors[256+col];
 }}
 }drawDX();}

static U highImage[2160*1440];
static void composeHD(int flip){
 static U lut[32768],last=~0u;
 U bright=u16(io+108);
 if(last!=bright){for(int i=0;i<32768;i++)lut[i]=rgb(i,bright);last=bright;}
 for(int y=0;y<gxW;y++){
  int row=(2*y+1)*128/gxW;
  U*base=pixels+row*384,*left=highImage+y*2*gxH+flip*gxH,*right=highImage+y*2*gxH+(1-flip)*gxH;
  for(int x=0;x<gxH;x++){
   int u=(2*x+1)*96/gxH;
   U col=useStage[row*192+u]?stage[x*gxW+gxW-1-y]:0;
   left[x]=dxMenu?dxPanel[(y*1440/gxW)*1080+x*1080/gxH]:(col&32768)?lut[col&32767]:base[u];
   right[x]=base[192+u];
  }
 }
}
/* Identify the Host and Join icon sprites on the YGHE wireless menu. */
static int radioMenu(void){
 return read4(0x7000400)==0x4090001d && read4(0x7000408)==0x405e001d &&
        read4(0x4001000)==0x80211810;
}
static void guardRadio(void){
 if(net.ready){if(radioMenu()&&touch){int y=255-((touch>>4)&255);if(y<220&&((y>=130)!=guest))touch=0;}return;}
 if(radioMenu()&&touch&&((touch>>4)&255)>35)touch=0;
}
