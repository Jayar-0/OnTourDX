/* Bin the clipped triangles in draw order. Each shader invocation owns
   one pixel, preserving depth, palette alpha and capture-pass ordering. */
#include "windowvk.h"
enum { TILE_COUNT=90*68, TRI_LIMIT=32768, TEX_BYTES=0x280000, TRI_START=(TEX_BYTES+65536)/4 };
typedef struct {Point3 a,b,c;U tex,pal,flags;} VkStageTri;
_Static_assert(sizeof(VkStageTri)==96,"stage.comp layout");
typedef struct {int l,r,t,b;} VkBounds;
static VkStageTri trisVK[TRI_LIMIT];
static VkBounds boundsVK[TRI_LIMIT];
static U triCountVK,texBytesVK,stageFrameVK;
static int vkFailed;
static void vkTriangle(Point3 a,Point3 b,Point3 c,int l,int r,int top,int bottom){
 if(l>r||top>bottom||vkFailed)return;
 if(triCountVK==TRI_LIMIT){vkFailed=1;return;}
 static const U bits[]={0,8,2,4,8,0,8,16};
 U fmt=texture>>26&7;
 U end=(texture&65535)*8+(bits[fmt]<<((texture>>20&7)+(texture>>23&7)+3));
 if(end>texBytesVK)texBytesVK=end;
 trisVK[triCountVK]=(VkStageTri){a,b,c,texture,palette3,poly};
 boundsVK[triCountVK++]=(VkBounds){l>>4,r>>4,top>>4,bottom>>4};
}
static int vkDrawStage(U op){
 static U offsets[TILE_COUNT+1],cursor[TILE_COUNT];
 int cols=(gxW+15)/16,n=cols*((gxH+15)/16);
 memset(offsets,0,(n+1)*4);
 for(U j=0;j<triCountVK;j++){
  VkBounds b=boundsVK[j];
  for(int y=b.t;y<=b.b;y++)for(int x=b.l;x<=b.r;x++)offsets[y*cols+x+1]++;
 }
 for(int k=0;k<n;k++){cursor[k]=offsets[k];offsets[k+1]+=offsets[k];}
 U tiles=TRI_START+triCountVK*24,indices=tiles+n+1,bytes=(indices+offsets[n])*4;
 if(bytes>VK_UPLOAD_BYTES||texBytesVK>TEX_BYTES||!vkSync())return 0;
 static U refs[VK_UPLOAD_BYTES/4];
 for(U j=0;j<triCountVK;j++){
  VkBounds b=boundsVK[j];
  for(int y=b.t;y<=b.b;y++)for(int x=b.l;x<=b.r;x++)refs[cursor[y*cols+x]++]=j;
 }
 U *data=vkx.map;
 memcpy(data,textureBase(),texBytesVK);
 memcpy(data+TEX_BYTES/4,paletteBase(),65536);
 memcpy(data+TRI_START,trisVK,triCountVK*sizeof(VkStageTri));
 memcpy(data+tiles,offsets,(n+1)*4);
 memcpy(data+indices,refs,offsets[n]*4);
 return vkSubmitStage((StageArgs){gxW,gxH,op,0,0,tiles,indices,texBytesVK},bytes);
}
static void vkStageSwap(void){
 U op=0;
 if((io[0x67]&128)&&(io[0]&7)==5){
  if(!(io[0x67]&1)){op=1;stageFrameVK=frames;pendingPair=1;}
  else {op=pendingPair&&frames-stageFrameVK<=1?2:4;pendingPair=0;}
 }else pendingPair=0;
 if(op!=4&&!vkFailed){
  if(!vkDrawStage(op))vkFailed=1;
  else if(op!=1)visible3=1;
 }
 triCountVK=texBytesVK=0;
}
