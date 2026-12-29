/* Build one list per output scanline, preserving the same 2-pixel strips,
   atlas guards and sprite ordering used by the OpenGL drawMotion path. */
typedef struct {float x0,x1,u,v,du;} SpriteSpan;
static U vkMotionUpload(void){
 const U start=110592;
 lcdArgs.tiles=highway&&motionLimit?highway:0;
 lcdArgs.indices=0;
 if(!movingN)return 4*start;
 static SpriteSpan rows[1440][128];
 static U counts[1440];
 memset(counts,0,gxW*sizeof(U));
 float scaleY=gxW/256.f;
 for(int i=0;i<movingN;i++){
  Item q=moving[i];
  int warp=speedIndex&&(q.key&4095)>=0x400&&(q.key&4095)!=0x40b;
  int step=warp?2:q.h;
  for(int j=0;j<q.h;j+=step){
   float y0=q.y+j,y1=y0+step;
   float top=warp?scrollY(y0):y0,bot=warp?scrollY(y1):y1;
   float a=warp?scrollX(q.x,y0):q.x,b=warp?scrollX(q.x,y1):q.x;
   float c=warp?scrollX(q.x+q.w,y0):q.x+q.w,d=warp?scrollX(q.x+q.w,y1):q.x+q.w;
   int firstRow=(int)ceilf(top*scaleY-.5f),endRow=(int)ceilf(bot*scaleY-.5f);
   if(firstRow<0)firstRow=0;
   if(endRow>gxW)endRow=gxW;
   for(int y=firstRow;y<endRow;y++){
    float f=((y+.5f)/scaleY-top)/(bot-top),left=a+(b-a)*f,right=c+(d-c)*f;
    rows[y][counts[y]++]=(SpriteSpan){left,right,(q.tex%512)*3.f-.5f,
       (q.tex/512+j+step*f)*3.f-.5f,3.f*q.w/(right-left)};
   }
  }
 }
 U *data=vkx.map,pos=start+gxW+1;
 for(int y=0;y<gxW;y++){
  data[start+y]=pos;
  U words=counts[y]*sizeof(SpriteSpan)/4;
  if(pos+words>VK_UPLOAD_BYTES/4)return 0;
  memcpy(data+pos,rows[y],words*4);
  pos+=words;
 }
 data[start+gxW]=pos;
 lcdArgs.indices=pos;
 U words=(atlasY+rowHeight)*3*1536;
 if(pos+words>VK_UPLOAD_BYTES/4)return 0;
 scaleSprites();
 memcpy(data+pos,scaledSprites,words*4);
 return (pos+words)*4;
}
static int vkDisplay(const U *lcd,const B *mask,U bright,int w,int h,int x,int y,int dw,int dh,int solo,int flip,int smooth){
 if(vkFailed||!vkSync())return 0;
 memcpy(vkx.map,lcd,393216);
 memcpy((B*)vkx.map+393216,mask,49152);
 lcdArgs=(StageArgs){gxW,gxH,3,flip,bright,0,0,visible3};
 vkLcdBytes=vkMotionUpload();
 if(!vkLcdBytes)return 0;
 return vkFrame(NULL,2*gxH,gxW,w,h,x,y,dw,dh,solo,flip,smooth);
}
