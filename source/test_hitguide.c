#define main game_main
#include "runtime.c"
#undef main
#include <assert.h>
int main(void){
 for(int backend=0;backend<3;backend++){
  gpu=backend==1;vkActive=backend==2;
  for(rawSprites=0;rawSprites<=1;rawSprites++)
  for(speedIndex=0;speedIndex<8;speedIndex++)
  for(delayIndex=0;delayIndex<=21;delayIndex++)
  for(hitGuide=0;hitGuide<3;hitGuide++){
   memset(pixels,0,sizeof pixels);
   memset(useStage,1,sizeof useStage);
   int lag=delayIndex>15?(delayIndex-15)*2:0;
   int y=245-lag;
   if(backend&&!rawSprites)y=(int)(scrollY(y)+.5f);
   pixels[(y-5)*384+99]=0xffffff;
   drawHitGuide();
   assert(pixels[(y-5)*384+99]==0xffffff);
   assert(!!pixels[384*y+84]==!!hitGuide);
   assert(!!pixels[384*(y-5)+84]==(hitGuide==1));
   for(int j=0;j<256;j++)for(int x=0;x<384;x++){
    if(!hitGuide||x>=192||j<165||j>y)assert(!pixels[384*j+x]||(j==y-5&&x==99));
    if(x<192)assert(useStage[192*j+x]==(!pixels[384*j+x]||(j==y-5&&x==99)));
   }
  }
 }
 puts("PASS hit guide modes, timing offsets, speeds, renderer paths and LCD bounds");
}
