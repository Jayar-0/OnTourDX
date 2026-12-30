#include "mapping.h"
typedef struct {U held,strokes,lastPick;} Guitar;
static int barPhase,penGap;
static int swipe,upward,powerHold;
static void clearHeld(Guitar*g){g->held=0;grip=255;keys=1023;barPhase=penGap=powerHold=swipe=pressure=0;}
static void playSample(Guitar*g,U held,int bar){
 pressure=(held&15)?bar:0;U hit=held&~g->held;
 g->held=held;
 grip=255^((held&1)<<6)^((held&2)<<4)^((held&4)<<2)^(held&8);
 if(hit&(ACT(ORANGE_F)|ACT(GO_BACK)))powerHold=12;
 keys=1023^((held&ACT(GO_START))?8:0)^((powerHold||held&(ACT(GO_BACK)|ACT(ORANGE_F)))?4:0);
 if(powerHold)powerHold--;
 if(hit&(ACT(PICK_UP)|ACT(PICK_DOWN))){
 upward=!!(hit&ACT(PICK_UP));swipe=4;g->strokes++;g->lastPick=upward?PICK_UP:PICK_DOWN;
 }
}
/* YGHE's active player points back to the track via the adjacent
   owner block. Validate both types before reading the held note. */
static int sustaining(void){
 U p=read4(0x20f0d74);
 if(p<0x20f0100||p>=0x23ffffc||(p&3)||read4(p)!=0x20cdf5c)return 0;
 /* Versus has an additional 56 bytes of opponent state before
    the local player. Check its owner backlink as well as the track. */
 U track=read4(p-0x68);
 if(read4(p-0xb4)==p)track=read4(p-0xa0);
 if(track<0x20f0000||track>=0x23fff98||(track&3)||read4(track)!=0x20db8a0)return 0;
 U note=read4(track+0x64);
 return note>=0x20f0000&&note<0x2400000;
}
static U nextSwipe(void){
 if(swipe||!pressure||!sustaining()){
  barPhase=0;
  if(penGap){penGap--;return 0;}
  if(!swipe)return 0;
  int y=((swipe>2)==upward)?150:90;
  swipe--;return (255-y)*16|(96*16<<12)|(1<<24);
 }
 /* Rub sideways along the strum endpoint. The game handles audio,
    animation and phrase eligibility. Lift before another strum. */
 int x=96-(barPhase<=80?barPhase:160-barPhase);
 barPhase=(barPhase+2+4*pressure/100)%160;
 penGap=2;
 return (255-(upward?90:150))*16|(x*16<<12)|(1<<24);
}
