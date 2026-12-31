/* Vulkan stage rasterization, LCD composition and presentation. */
#define VK_NO_PROTOTYPES
#include "../vendor/vulkan/vulkan_core.h"
#ifdef _WIN32
#include "../vendor/vulkan/vulkan_win32.h"
#define PLATFORM_FN(X) X(CreateWin32SurfaceKHR)
#else
#include <dlfcn.h>
#define PLATFORM_FN(X) X(CreateHeadlessSurfaceEXT)
#endif
#define VK_FUNCS(X) PLATFORM_FN(X) X(DestroyInstance) X(DestroySurfaceKHR) \
 X(EnumeratePhysicalDevices) X(GetPhysicalDeviceProperties) X(GetPhysicalDeviceQueueFamilyProperties) \
 X(GetPhysicalDeviceSurfaceSupportKHR) X(GetPhysicalDeviceMemoryProperties) \
 X(GetPhysicalDeviceFormatProperties) X(GetPhysicalDeviceSurfaceFormatsKHR) \
 X(GetPhysicalDeviceSurfaceCapabilitiesKHR) X(GetPhysicalDeviceSurfacePresentModesKHR) \
 X(CreateFence) X(DestroyFence) X(WaitForFences) X(ResetFences) X(CreateDescriptorSetLayout) X(DestroyDescriptorSetLayout) X(CreatePipelineLayout) X(DestroyPipelineLayout) X(CreateShaderModule) X(DestroyShaderModule) X(CreateComputePipelines) X(DestroyPipeline) X(CreateDescriptorPool) X(DestroyDescriptorPool) X(AllocateDescriptorSets) X(UpdateDescriptorSets) X(CmdCopyBuffer) X(CmdBindPipeline) X(CmdBindDescriptorSets) X(CmdPushConstants) X(CmdDispatch) \
 X(CreateDevice) X(DestroyDevice) X(GetDeviceQueue) X(DeviceWaitIdle) \
 X(CreateBuffer) X(DestroyBuffer) X(GetBufferMemoryRequirements) X(AllocateMemory) \
 X(BindBufferMemory) X(MapMemory) X(UnmapMemory) X(FreeMemory) X(CreateImage) \
 X(GetImageMemoryRequirements) X(BindImageMemory) X(DestroyImage) X(CreateCommandPool) \
 X(DestroyCommandPool) X(AllocateCommandBuffers) X(ResetCommandPool) X(BeginCommandBuffer) \
 X(EndCommandBuffer) X(CmdPipelineBarrier) X(CmdCopyBufferToImage) X(CmdClearColorImage) \
 X(CmdBlitImage) X(CreateSemaphore) X(DestroySemaphore) X(QueueSubmit) X(QueuePresentKHR) \
 X(CreateSwapchainKHR) X(GetSwapchainImagesKHR) X(AcquireNextImageKHR) X(DestroySwapchainKHR)
static struct {
 void *lib,*map;
 VkInstance instance;
 VkSurfaceKHR surface;
 VkPhysicalDevice card;
 VkDevice dev;
 VkDeviceMemory deviceMemory;
 VkBuffer arena;
 VkDescriptorSetLayout setLayout;
 VkPipelineLayout layout;
 VkPipeline pipeline;
 VkShaderModule module;
 VkDescriptorPool descriptors;
 VkDescriptorSet set;
 VkFence fence;
 int pending;
 VkQueue queue;
 uint32_t family,count,w,h,iw,ih;
 VkCommandPool pool;
 VkCommandBuffer cmd;
 VkSemaphore ready,done[16];
 VkSwapchainKHR chain;
 VkImage images[16],src;
 VkDeviceMemory host,local;
 VkBuffer buf;
 VkFormat fmt;
 VkPresentModeKHR mode;
 int linear;
#define MEMBER(n) PFN_vk##n n;
 VK_FUNCS(MEMBER)
#undef MEMBER
} vkx;
#define V vkx
static void vkDropImages(void){
 if(V.chain)V.DestroySwapchainKHR(V.dev,V.chain,NULL);
 if(V.src)V.DestroyImage(V.dev,V.src,NULL);
 if(V.local)V.FreeMemory(V.dev,V.local,NULL);
 V.chain=NULL;V.src=NULL;V.local=NULL;
}
static void vkStop(void){
 if(V.dev){
  V.DeviceWaitIdle(V.dev);
  vkDropImages();
  if(V.fence)V.DestroyFence(V.dev,V.fence,NULL);
  if(V.descriptors)V.DestroyDescriptorPool(V.dev,V.descriptors,NULL);
  if(V.pipeline)V.DestroyPipeline(V.dev,V.pipeline,NULL);
  if(V.module)V.DestroyShaderModule(V.dev,V.module,NULL);
  if(V.layout)V.DestroyPipelineLayout(V.dev,V.layout,NULL);
  if(V.setLayout)V.DestroyDescriptorSetLayout(V.dev,V.setLayout,NULL);
  if(V.arena)V.DestroyBuffer(V.dev,V.arena,NULL);
  if(V.deviceMemory)V.FreeMemory(V.dev,V.deviceMemory,NULL);
  if(V.map)V.UnmapMemory(V.dev,V.host);
  if(V.buf)V.DestroyBuffer(V.dev,V.buf,NULL);
  if(V.host)V.FreeMemory(V.dev,V.host,NULL);
  if(V.pool)V.DestroyCommandPool(V.dev,V.pool,NULL);
  if(V.ready)V.DestroySemaphore(V.dev,V.ready,NULL);
  for(int i=0;i<16;i++)if(V.done[i])V.DestroySemaphore(V.dev,V.done[i],NULL);
  V.DestroyDevice(V.dev,NULL);
 }
 if(V.surface)V.DestroySurfaceKHR(V.instance,V.surface,NULL);
 if(V.instance&&V.DestroyInstance)V.DestroyInstance(V.instance,NULL);
 if(V.lib){
#ifdef _WIN32
  FreeLibrary(V.lib);
#else
  dlclose(V.lib);
#endif
 }
 memset(&V,0,sizeof V);
}
static int vkAlloc(VkMemoryRequirements r,VkMemoryPropertyFlags need,VkDeviceMemory *out){
 VkPhysicalDeviceMemoryProperties p;
 V.GetPhysicalDeviceMemoryProperties(V.card,&p);
 for(uint32_t i=0;i<p.memoryTypeCount;i++)
  if((r.memoryTypeBits&(1u<<i))&&(p.memoryTypes[i].propertyFlags&need)==need){
   VkMemoryAllocateInfo a={VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,NULL,r.size,i};
   return V.AllocateMemory(V.dev,&a,NULL,out)==VK_SUCCESS;
  }
 return 0;
}
#include "vkcompute.h"
static int vkPick(VkPhysicalDevice card){
 uint32_t n=32;
 VkQueueFamilyProperties q[32];
 V.GetPhysicalDeviceQueueFamilyProperties(card,&n,q);
 for(uint32_t i=0;i<n;i++){
  VkBool32 ok=0;
  if(!(q[i].queueFlags&VK_QUEUE_COMPUTE_BIT)||!(q[i].queueFlags&VK_QUEUE_GRAPHICS_BIT)||V.GetPhysicalDeviceSurfaceSupportKHR(card,i,V.surface,&ok)||!ok)continue;
  VkSurfaceFormatKHR formats[128];uint32_t nf=128;
  if(V.GetPhysicalDeviceSurfaceFormatsKHR(card,V.surface,&nf,formats))continue;
  for(uint32_t j=0;j<nf;j++){
   VkFormat f=formats[j].format;
   if(f==VK_FORMAT_UNDEFINED)f=VK_FORMAT_B8G8R8A8_UNORM;
   if((f!=VK_FORMAT_B8G8R8A8_UNORM&&f!=VK_FORMAT_R8G8B8A8_UNORM)||formats[j].colorSpace!=VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)continue;
   VkFormatProperties src,dst;
   V.GetPhysicalDeviceFormatProperties(card,VK_FORMAT_B8G8R8A8_UNORM,&src);
   V.GetPhysicalDeviceFormatProperties(card,f,&dst);
   if(!(src.optimalTilingFeatures&VK_FORMAT_FEATURE_BLIT_SRC_BIT)||!(dst.optimalTilingFeatures&VK_FORMAT_FEATURE_BLIT_DST_BIT))continue;
   float priority=1;
   VkDeviceQueueCreateInfo queue={VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,NULL,0,i,1,&priority};
   const char *ext=VK_KHR_SWAPCHAIN_EXTENSION_NAME;
   VkDeviceCreateInfo di={VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,NULL,0,1,&queue,0,NULL,1,&ext,NULL};
   VkDevice d=NULL;
   if(V.CreateDevice(card,&di,NULL,&d))continue;
   V.dev=d;V.card=card;V.family=i;V.fmt=f;
   V.linear=!!(src.optimalTilingFeatures&VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT);
   V.mode=VK_PRESENT_MODE_FIFO_KHR;
   VkPresentModeKHR modes[32];uint32_t nm=32;
   if(!V.GetPhysicalDeviceSurfacePresentModesKHR(card,V.surface,&nm,modes))
    for(uint32_t k=0;k<nm;k++){
     if(modes[k]==VK_PRESENT_MODE_MAILBOX_KHR){V.mode=modes[k];break;}
     if(modes[k]==VK_PRESENT_MODE_IMMEDIATE_KHR)V.mode=modes[k];
    }
   return 1;
  }
 }
 return 0;
}
/* Keep driver order within each class. vkPick still checks actual support. */
static int vkChoose(VkPhysicalDevice *cards,uint32_t count,int (*pick)(VkPhysicalDevice)){
 for(int rank=0;rank<3;rank++){
  for(uint32_t i=0;i<count;i++){
   VkPhysicalDeviceProperties p;
   V.GetPhysicalDeviceProperties(cards[i],&p);
   int priority=p.deviceType==VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU?0:
                p.deviceType==VK_PHYSICAL_DEVICE_TYPE_CPU?2:1;
   if(priority==rank&&pick(cards[i]))return 1;
  }
 }
 return 0;
}
static int vkInit(void *window){
 PFN_vkGetInstanceProcAddr get;
#ifdef _WIN32
 V.lib=LoadLibraryExW(L"vulkan-1.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!V.lib)return 0;
 get=(PFN_vkGetInstanceProcAddr)GetProcAddress(V.lib,"vkGetInstanceProcAddr");
 const char *platform=VK_KHR_WIN32_SURFACE_EXTENSION_NAME;
#else
 (void)window;
 V.lib=dlopen("libvulkan.so.1",RTLD_NOW);
 if(!V.lib)return 0;
 get=(PFN_vkGetInstanceProcAddr)dlsym(V.lib,"vkGetInstanceProcAddr");
 const char *platform=VK_EXT_HEADLESS_SURFACE_EXTENSION_NAME;
#endif
 if(!get)return 0;
 PFN_vkCreateInstance create=(PFN_vkCreateInstance)get(NULL,"vkCreateInstance");
 const char *ext[]={VK_KHR_SURFACE_EXTENSION_NAME,platform};
 VkInstanceCreateInfo info={VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,NULL,0,NULL,0,NULL,2,ext};
 if(!create||create(&info,NULL,&V.instance))return 0;
#define LOAD(n) if(!(V.n=(PFN_vk##n)get(V.instance,"vk"#n)))return 0;
 VK_FUNCS(LOAD)
#undef LOAD
#ifdef _WIN32
 VkWin32SurfaceCreateInfoKHR win={VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,NULL,0,GetModuleHandleW(NULL),window};
 if(V.CreateWin32SurfaceKHR(V.instance,&win,NULL,&V.surface))return 0;
#else
 VkHeadlessSurfaceCreateInfoEXT hi={VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT};
 if(V.CreateHeadlessSurfaceEXT(V.instance,&hi,NULL,&V.surface))return 0;
#endif
 VkPhysicalDevice cards[32];uint32_t n=32;
 if(V.EnumeratePhysicalDevices(V.instance,&n,cards))return 0;
 if(!vkChoose(cards,n,vkPick))return 0;
 V.GetDeviceQueue(V.dev,V.family,0,&V.queue);
 VkCommandPoolCreateInfo pool={VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,NULL,0,V.family};
 if(V.CreateCommandPool(V.dev,&pool,NULL,&V.pool))return 0;
 VkCommandBufferAllocateInfo ca={VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,NULL,V.pool,VK_COMMAND_BUFFER_LEVEL_PRIMARY,1};
 if(V.AllocateCommandBuffers(V.dev,&ca,&V.cmd))return 0;
 VkSemaphoreCreateInfo si={VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
 if(V.CreateSemaphore(V.dev,&si,NULL,&V.ready))return 0;
 for(int i=0;i<16;i++)if(V.CreateSemaphore(V.dev,&si,NULL,&V.done[i]))return 0;
 VkBufferCreateInfo bi={VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,NULL,0,VK_UPLOAD_BYTES,VK_BUFFER_USAGE_TRANSFER_SRC_BIT,VK_SHARING_MODE_EXCLUSIVE};
 if(V.CreateBuffer(V.dev,&bi,NULL,&V.buf))return 0;
 VkMemoryRequirements r;
 V.GetBufferMemoryRequirements(V.dev,V.buf,&r);
 return vkPipeline()&&vkAlloc(r,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,&V.host)&&
  !V.BindBufferMemory(V.dev,V.buf,V.host,0)&&!V.MapMemory(V.dev,V.host,0,VK_WHOLE_SIZE,0,&V.map);
}
static int vkResize(uint32_t w,uint32_t h,uint32_t iw,uint32_t ih){
 VkSurfaceCapabilitiesKHR c;
 if(V.GetPhysicalDeviceSurfaceCapabilitiesKHR(V.card,V.surface,&c))return 0;
 if(c.currentExtent.width!=UINT32_MAX&&(c.currentExtent.width!=w||c.currentExtent.height!=h))return 2;
 if(!(c.supportedUsageFlags&VK_IMAGE_USAGE_TRANSFER_DST_BIT)||!(c.supportedCompositeAlpha&VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR))return 0;
 vkDropImages();
 uint32_t count=c.minImageCount+1;
 if(c.maxImageCount&&count>c.maxImageCount)count=c.maxImageCount;
 VkSwapchainCreateInfoKHR sc={VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,NULL,0,V.surface,count,V.fmt,
  VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,{w,h},1,VK_IMAGE_USAGE_TRANSFER_DST_BIT,VK_SHARING_MODE_EXCLUSIVE,
  0,NULL,c.currentTransform,VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,V.mode,VK_TRUE,NULL};
 VkResult res=V.CreateSwapchainKHR(V.dev,&sc,NULL,&V.chain);
 if(res==VK_ERROR_OUT_OF_DATE_KHR)return 2;
 if(res)return 0;
 V.count=16;
 if(V.GetSwapchainImagesKHR(V.dev,V.chain,&V.count,V.images))return 0;
 VkImageCreateInfo im={VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,NULL,0,VK_IMAGE_TYPE_2D,VK_FORMAT_B8G8R8A8_UNORM,
  {iw,ih,1},1,1,VK_SAMPLE_COUNT_1_BIT,VK_IMAGE_TILING_OPTIMAL,
  VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT,VK_SHARING_MODE_EXCLUSIVE};
 if(V.CreateImage(V.dev,&im,NULL,&V.src))return 0;
 VkMemoryRequirements r;
 V.GetImageMemoryRequirements(V.dev,V.src,&r);
 if(!vkAlloc(r,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,&V.local)||V.BindImageMemory(V.dev,V.src,V.local,0))return 0;
 V.w=w;V.h=h;V.iw=iw;V.ih=ih;
 return 1;
}
static void vkBarrier(VkImage img,VkImageLayout old,VkImageLayout next,VkAccessFlags from,VkAccessFlags to){
 VkImageMemoryBarrier b={VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,NULL,from,to,old,next,
  VK_QUEUE_FAMILY_IGNORED,VK_QUEUE_FAMILY_IGNORED,img,{VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
 V.CmdPipelineBarrier(V.cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,NULL,0,NULL,1,&b);
}
static uint32_t vkLcdBytes;
static int vkPresented;
static int vkPresentImage(int repeat,uint64_t timeout,const void *image,int iw,int ih,int w,int h,int x,int y,int dw,int dh,int solo,int flip,int smooth){
 vkPresented=0;
 if(w<=0||h<=0||dw<=0||dh<=0)return 1;
 if(iw<=0||ih<=0||iw>2160||ih>1440||x<0||y<0||x+dw>w||y+dh>h)return 0;
 /* One upload in flight. Never recycle a source or command pool while busy. */
 int synced=vkSyncFor(timeout);
 if(synced<0)return repeat;
 if(!synced)return 0;
 if(!V.chain||V.w!=(uint32_t)w||V.h!=(uint32_t)h||V.iw!=(uint32_t)iw||V.ih!=(uint32_t)ih){
  if(repeat)return 1;
  if(V.DeviceWaitIdle(V.dev))return 0;
  int ok=vkResize(w,h,iw,ih);
  if(ok!=1)return ok==2;
 }
 uint32_t index;
 VkResult r=V.AcquireNextImageKHR(V.dev,V.chain,repeat?0:16000000,V.ready,NULL,&index);
 if(r==VK_TIMEOUT||r==VK_NOT_READY)return 1;
 if(r==VK_ERROR_OUT_OF_DATE_KHR){V.w=0;return 1;}
 if(r&&r!=VK_SUBOPTIMAL_KHR)return 0;
 /* A valid but suboptimal chain may stay that way indefinitely.
    Size changes above and OUT_OF_DATE still trigger recreation. */
 if(image)memcpy(V.map,image,(size_t)iw*ih*4);
 VkCommandBufferBeginInfo begin={VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,NULL,VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
 if(V.ResetCommandPool(V.dev,V.pool,0)||V.BeginCommandBuffer(V.cmd,&begin))return 0;
 if(!repeat&&!image)vkDispatch(lcdArgs,vkLcdBytes);
 VkImage out=V.images[index];
 VkImageSubresourceLayers layer={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
 VkBufferImageCopy copy={0,0,0,layer,{0,0,0},{iw,ih,1}};
 const VkImageLayout dst=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,src=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
 const VkAccessFlags write=VK_ACCESS_TRANSFER_WRITE_BIT,read=VK_ACCESS_TRANSFER_READ_BIT;
 if(!repeat){
 vkBarrier(V.src,VK_IMAGE_LAYOUT_UNDEFINED,dst,0,write);
 if(!image)copy.bufferOffset=VK_OUTPUT_BYTES;
 V.CmdCopyBufferToImage(V.cmd,image?V.buf:V.arena,V.src,dst,1,&copy);
 vkBarrier(V.src,dst,src,write,read);
 }
 vkBarrier(out,VK_IMAGE_LAYOUT_UNDEFINED,dst,0,write);
 if(dw!=w||dh!=h){
  VkClearColorValue black={{0,0,0,1}};
  VkImageSubresourceRange range={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
  V.CmdClearColorImage(V.cmd,out,dst,&black,1,&range);
  vkBarrier(out,dst,dst,write,write);
 }
 int left=solo&&flip?iw/2:0;
 VkImageBlit region={layer,{{left,0,0},{left+(solo?iw/2:iw),ih,1}},layer,{{x,y,0},{x+dw,y+dh,1}}};
 V.CmdBlitImage(V.cmd,V.src,src,out,dst,1,&region,smooth&&V.linear?VK_FILTER_LINEAR:VK_FILTER_NEAREST);
 vkBarrier(out,dst,VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,write,0);
 if(V.EndCommandBuffer(V.cmd))return 0;
 VkPipelineStageFlags stageMask=VK_PIPELINE_STAGE_TRANSFER_BIT;
 VkSubmitInfo submit={VK_STRUCTURE_TYPE_SUBMIT_INFO,NULL,1,&V.ready,&stageMask,1,&V.cmd,1,&V.done[index]};
 if(V.QueueSubmit(V.queue,1,&submit,V.fence))return 0;
 V.pending=1;
 VkPresentInfoKHR present={VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,NULL,1,&V.done[index],1,&V.chain,&index,NULL};
 r=V.QueuePresentKHR(V.queue,&present);
 vkPresented=r==VK_SUCCESS||r==VK_SUBOPTIMAL_KHR;
 if(r==VK_ERROR_OUT_OF_DATE_KHR){V.w=0;return 1;}
 return vkPresented;
}
static int vkFrame(const void *image,int iw,int ih,int w,int h,int x,int y,int dw,int dh,int solo,int flip,int smooth){
 return vkPresentImage(0,UINT64_MAX,image,iw,ih,w,h,x,y,dw,dh,solo,flip,smooth);
}
/* Extra presents reuse the last complete GPU image. Never acquire a new
   image with a blocking timeout just to repeat a game tick. */
static int vkRepeat(uint64_t timeout,int w,int h,int x,int y,int dw,int dh,int solo,int flip,int smooth){
 return vkPresentImage(1,timeout,NULL,V.iw,V.ih,w,h,x,y,dw,dh,solo,flip,smooth);
}
#undef V
#undef VK_FUNCS
#undef PLATFORM_FN
