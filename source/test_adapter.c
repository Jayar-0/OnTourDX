/* Simulate a mixed GPU system without a driver or cartridge. */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "windowvk.h"
static VkPhysicalDevice cards[4];
static int allow,seen[4],attempts;
static VKAPI_ATTR void VKAPI_CALL describe(VkPhysicalDevice id,VkPhysicalDeviceProperties *p){
 static const VkPhysicalDeviceType types[]={VK_PHYSICAL_DEVICE_TYPE_CPU,
  VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU,VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU,
  VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU};
 p->deviceType=types[(uintptr_t)id-1];
}
static int choose(VkPhysicalDevice id){
 int i=(int)(uintptr_t)id;
 assert(attempts<4);
 seen[attempts++]=i;
 return allow==i;
}
int main(void){
 vkx.GetPhysicalDeviceProperties=describe;
 for(uintptr_t i=0;i<4;i++)cards[i]=(VkPhysicalDevice)(i+1);
 int order[]={3,4,2,1};
 for(int i=0;i<=4;i++){
  attempts=0;allow=i<4?order[i]:0;
  assert(vkChoose(cards,4,choose)==(i<4));
  assert(attempts==(i<4?i+1:4));
  assert(!memcmp(seen,order,attempts*sizeof(int)));
 }
 assert(!vkChoose(cards,0,choose));
 puts("PASS Vulkan discrete preference, stable ties, integrated and CPU fallback, no usable adapter");
}
