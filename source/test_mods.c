#define main game_main
#include "runtime.c"
#undef main
#include <assert.h>
int main(void){
 for(int delay=1;delay<=6;delay++){
  delayIndex=15+delay;delayDisplay(0);
  for(int t=1;t<60;t++){
   pixels[0]=t;useStage[0]=t;movingN=1;moving[0].x=t;rowHeight=1;atlasY=0;atlas[0]=t;
   delayDisplay(1);
   int want=t>delay?t-delay:t;
   assert(pixels[0]==want&&useStage[0]==want&&moving[0].x==want&&atlas[0]==want);
  }
 }
 puts("PASS LCD delay at all six settings with synchronized enhanced sprites");
 return 0;
}
