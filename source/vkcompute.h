/* Shared by the geometry and presentation dispatches on one graphics queue.
   Each submission owns the upload buffer until its fence signals. */
enum { VK_UPLOAD_BYTES=12582912, VK_OUTPUT_BYTES=12582912+2*1555200*4,
       VK_ARENA_BYTES=VK_OUTPUT_BYTES+2*1555200*4 };
typedef struct {uint32_t w,h,op,flip,bright,tiles,indices,valid;} StageArgs;
static StageArgs lcdArgs;
static int vkPipeline(void){
 static const uint32_t code[]={
#include "stage_spv.h"
 };
 VkBufferCreateInfo bi={VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,NULL,0,VK_ARENA_BYTES,
  VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT|VK_BUFFER_USAGE_TRANSFER_SRC_BIT,VK_SHARING_MODE_EXCLUSIVE};
 if(V.CreateBuffer(V.dev,&bi,NULL,&V.arena))return 0;
 VkMemoryRequirements r;
 V.GetBufferMemoryRequirements(V.dev,V.arena,&r);
 if(!vkAlloc(r,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,&V.deviceMemory)||V.BindBufferMemory(V.dev,V.arena,V.deviceMemory,0))return 0;
 VkDescriptorSetLayoutBinding binding={0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,NULL};
 VkDescriptorSetLayoutCreateInfo ds={VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,NULL,0,1,&binding};
 if(V.CreateDescriptorSetLayout(V.dev,&ds,NULL,&V.setLayout))return 0;
 VkPushConstantRange range={VK_SHADER_STAGE_COMPUTE_BIT,0,sizeof(StageArgs)};
 VkPipelineLayoutCreateInfo li={VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,NULL,0,1,&V.setLayout,1,&range};
 if(V.CreatePipelineLayout(V.dev,&li,NULL,&V.layout))return 0;
 VkShaderModuleCreateInfo sm={VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,NULL,0,sizeof code,code};
 if(V.CreateShaderModule(V.dev,&sm,NULL,&V.module))return 0;
 VkComputePipelineCreateInfo cp={VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,NULL,0,
  {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,NULL,0,VK_SHADER_STAGE_COMPUTE_BIT,V.module,"main",NULL},V.layout,NULL,-1};
 if(V.CreateComputePipelines(V.dev,NULL,1,&cp,NULL,&V.pipeline))return 0;
 VkDescriptorPoolSize size={VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1};
 VkDescriptorPoolCreateInfo pool={VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,NULL,0,1,1,&size};
 if(V.CreateDescriptorPool(V.dev,&pool,NULL,&V.descriptors))return 0;
 VkDescriptorSetAllocateInfo alloc={VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,NULL,V.descriptors,1,&V.setLayout};
 if(V.AllocateDescriptorSets(V.dev,&alloc,&V.set))return 0;
 VkDescriptorBufferInfo buf={V.arena,0,VK_ARENA_BYTES};
 VkWriteDescriptorSet write={VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,NULL,V.set,0,0,1,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,NULL,&buf,NULL};
 V.UpdateDescriptorSets(V.dev,1,&write,0,NULL);
 VkFenceCreateInfo fi={VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,NULL,0};
 return V.CreateFence(V.dev,&fi,NULL,&V.fence)==VK_SUCCESS;
}
static int vkSyncFor(uint64_t timeout){
 if(!V.pending)return 1;
 VkResult wait=V.WaitForFences(V.dev,1,&V.fence,VK_TRUE,timeout);
 if(wait==VK_TIMEOUT)return -1;
 if(wait!=VK_SUCCESS||V.ResetFences(V.dev,1,&V.fence))return 0;
 V.pending=0;
 return 1;
}
static int vkSync(void){return vkSyncFor(UINT64_MAX)==1;}
static void vkOrder(void){
 VkMemoryBarrier b={VK_STRUCTURE_TYPE_MEMORY_BARRIER,NULL,VK_ACCESS_MEMORY_WRITE_BIT,VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT};
 V.CmdPipelineBarrier(V.cmd,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,0,1,&b,0,NULL,0,NULL);
}
static void vkDispatch(StageArgs args,uint32_t bytes){
 vkOrder();
 /* Stage uploads leave the unused part of the texture bank untouched.
    For LCD composition only the two native screens and mask are needed. */
 uint32_t skip=args.op==3?0:0x280000;
 VkBufferCopy regions[2]={{skip,skip,bytes-skip},{0,0,(args.valid+3u)&~3u}};
 V.CmdCopyBuffer(V.cmd,V.buf,V.arena,skip&&args.valid?2:1,regions);
 vkOrder();
 V.CmdBindPipeline(V.cmd,VK_PIPELINE_BIND_POINT_COMPUTE,V.pipeline);
 V.CmdBindDescriptorSets(V.cmd,VK_PIPELINE_BIND_POINT_COMPUTE,V.layout,0,1,&V.set,0,NULL);
 V.CmdPushConstants(V.cmd,V.layout,VK_SHADER_STAGE_COMPUTE_BIT,0,sizeof args,&args);
 uint32_t x=args.op==3?args.h:args.w,y=args.op==3?args.w:args.h;
 V.CmdDispatch(V.cmd,(x+7)/8,(y+7)/8,1);
 vkOrder();
}
static int vkSubmitStage(StageArgs args,uint32_t bytes){
 VkCommandBufferBeginInfo begin={VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,NULL,VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
 if(V.ResetCommandPool(V.dev,V.pool,0)||V.BeginCommandBuffer(V.cmd,&begin))return 0;
 vkDispatch(args,bytes);
 if(V.EndCommandBuffer(V.cmd))return 0;
 VkSubmitInfo submit={VK_STRUCTURE_TYPE_SUBMIT_INFO,NULL,0,NULL,NULL,1,&V.cmd,0,NULL};
 if(V.QueueSubmit(V.queue,1,&submit,V.fence))return 0;
 V.pending=1;return 1;
}
