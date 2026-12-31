/* Optional Linux integration test with VK_EXT_headless_surface. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#define TEST_VK
#define main unusedGame
#include "runtime.c"
#undef main
static VKAPI_ATTR VkResult VKAPI_CALL stalled(VkDevice d,uint32_t n,const VkFence *f,VkBool32 all,uint64_t timeout){
 assert(timeout==250000);
 return VK_TIMEOUT;
}
static PFN_vkAcquireNextImageKHR acquire;
static PFN_vkQueuePresentKHR presentReal;
static VKAPI_ATTR VkResult VKAPI_CALL subAcquire(VkDevice d,VkSwapchainKHR c,uint64_t t,VkSemaphore s,VkFence f,uint32_t *i){
 VkResult r=acquire(d,c,t,s,f,i);
 return r==VK_SUCCESS?VK_SUBOPTIMAL_KHR:r;
}
static VKAPI_ATTR VkResult VKAPI_CALL subPresent(VkQueue q,const VkPresentInfoKHR *p){
 VkResult r=presentReal(q,p);
 return r==VK_SUCCESS?VK_SUBOPTIMAL_KHR:r;
}
static uint32_t image[2160*1440];
int main(int argc,char **argv){
 (void)argv;
 for(int run=0;run<2;run++){
  int ok=vkInit(NULL);
  if(argc>1){assert(!ok);vkStop();continue;}
  if(!ok){vkStop();return 1;}
  for(int i=0;i<48;i++){
   int w=i<24?640:800,h=i<24?480:600;
   int iw=i<12?384:2160,ih=i<12?256:1440;
   image[0]=i+1;
   assert(vkFrame(image,iw,ih,w,h,8,8,w-16,h-16,i&1,i&2,i&4));
   assert(vkx.chain&&vkx.w==(unsigned)w&&*(uint32_t*)vkx.map==image[0]);
  }
  acquire=vkx.AcquireNextImageKHR;presentReal=vkx.QueuePresentKHR;
  vkx.AcquireNextImageKHR=subAcquire;vkx.QueuePresentKHR=subPresent;
  VkSwapchainKHR chain=vkx.chain;
  for(int i=0;i<4;i++){
   assert(vkFrame(image,2160,1440,800,600,8,8,784,584,0,0,0));
   assert(vkPresented&&vkx.w==800&&vkx.chain==chain);
  }
  vkx.AcquireNextImageKHR=acquire;vkx.QueuePresentKHR=presentReal;
  if(!run&&getenv("DX_VK_SOAK")){
   for(int i=0;i<40000;i++){
    image[0]=i;
    assert(vkFrame(image,384,256,384,256,0,0,384,256,0,0,0));
    if(i%5000==4999)fprintf(stderr,"Vulkan soak %d\n",i+1);
   }
   assert(vkSync());
  }
  /* Exercise the real binning, shader, capture pair and LCD upload. */
  static B regs[4096];
  io=regs;hd=1;setRenderSize();vkActive=1;
  io[0]=5;poly=31u<<16;texture=0;
  for(int pass=0;pass<2;pass++){
   io[0x67]=128+pass;
   triangle3((Point3){0,0,0,1,0,0,31},(Point3){1440,0,0,1},(Point3){0,1080,0,1});
   assert(triCountVK==1);
   vkStageSwap();
   assert(!vkFailed);
  }
  assert(visible3&&vkDisplay(pixels,useStage,0,2560,1440,200,0,2160,1440,0,0,1));
  assert(vkSync());
  rawSprites=0;motionLimit=1;movingN=1;atlasY=0;rowHeight=18;
  moving[0]=(Item){80,160,32,16,0xe400,513};
  memset(atlas,0,sizeof atlas);
  for(int y=1;y<=16;y++)for(int x=1;x<=32;x++)atlas[512*y+x]=0xff00ff00;
  for(int j=0;j<8;j++){
   speedIndex=j;highway=j%4;
   int flip=j&1;
   assert(vkDisplay(pixels,useStage,0,2560,1440,200,0,2160,1440,0,flip,1));
   assert(vkPresented&&vkx.pending);
   PFN_vkWaitForFences original=vkx.WaitForFences;
   vkx.WaitForFences=stalled;
   assert(vkRepeat(250000,2560,1440,200,0,2160,1440,0,flip,1));
   assert(!vkPresented&&vkx.pending);
   vkx.WaitForFences=original;
   assert(vkSync());
   assert(lcdArgs.indices&&lcdArgs.tiles==(unsigned)highway);
   /* A host-visible device heap (lavapipe) allows checking actual colors. */
   void *bits=NULL;
   if(getenv("DX_CHECK_PIXELS")){
    assert(!vkx.MapMemory(vkx.dev,vkx.deviceMemory,0,VK_WHOLE_SIZE,0,&bits));
    U *out=(U*)((B*)bits+VK_OUTPUT_BYTES);
    int mid=(int)(scrollY(168)*1440/256);
    assert(out[mid*2160+flip*1080+540]==0xff00ff00);
    assert(out[mid*2160+(1-flip)*1080+540]==0xff000000);
    int k=out[180*1440/256*2160+flip*1080+405]&0xffffff;
    if(highway)assert(k);else assert(!k);
    vkx.UnmapMemory(vkx.dev,vkx.deviceMemory);
   }
   for(int extra=0;extra<3;extra++){
    assert(vkRepeat(2000000,2560,1440,200,0,2160,1440,0,flip,1));
    assert(vkSync());
    if(getenv("DX_CHECK_PIXELS"))assert(vkPresented);
   }
  }
  resetHighway();movingN=motionLimit=0;
  vkActive=visible3=0;
  vkStop();
 }
 puts("PASS Vulkan lifecycle, timed repeat skip, GPU recovery");
}
