/* Visible engine B sprite path. Frames are upright, 192 x 256 BGRX.
   The supported scene uses square 16x16 objects with 4-bit pixels. */
enum { W=192,H=256,NFRAMES=34 };
static U frames[NFRAMES][W*H],refresh,biosDelays,biosFills,objectsDrawn;
static U half(const unsigned char *p){return p[0]|((U)p[1]<<8);}
static U shade(U color,U dim){
 U out=0;
 for(U c=0;c<3;c++){
  U x=(color>>(5*c))&31;
  x-=x*dim/16;
  out|=(x*255/31)<<(16-c*8);
 }
 return out;
}
static int renderFrame(void){
 if(refresh>=NFRAMES)return 0;
 U *pixels=frames[refresh++];
 U control=portRead(0x4001000,4),bright=portRead(0x400106c,2);
 if(!(control&0x1000)||!(control&0x10000)||control&0x80)return 1;
 U dim=(bright>>14)==2?bright&31:0;
 if(dim>=16)return 1;
 U stride=32u<<((control>>20)&3);
 objectsDrawn=0;
 for(int k=127;k>=0;k--){
  const unsigned char *obj=oam+1024+8*k;
  U a=half(obj),b=half(obj+2),attr=half(obj+4);
  if((a&0x300)==0x200)continue;
  if((a&0xff00)||b>>14!=1||!(control&16))return 0;
  U start=stride*(attr&1023);
  if(start>sizeof objVRAM-128)return 0;
  objectsDrawn++;
  for(U y=0;y<16;y++)for(U x=0;x<16;x++){
   U sx=(b+x)&511,sy=(a+y)&255;
   if(sx>=256||sy>=192)continue;
   U tx=b&0x1000?15-x:x,ty=b&0x2000?15-y:y;
   U index=start+32*((ty/8)*2+(tx/8))+4*(ty&7)+(tx&7)/2;
   U value=(objVRAM[index]>>(4*(tx&1)))&15;
   if(!value)continue;
   U color=half(pal+1536+2*((attr>>12)*16+value));
   pixels[(255-sx)*W+sy]=shade(color,dim);
  }
 }
 return 1;
}
