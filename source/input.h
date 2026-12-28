#include "mapping.h"
typedef struct {U held,strokes,lastPick;} Guitar;
static int swipe,upward,powerHold;
static void clearHeld(Guitar*g){g->held=0;grip=255;keys=1023;powerHold=swipe=pressure=0;}
static void playSample(Guitar*g,U held,int bar){
 pressure=(held&15)?bar:0;U hit=held&~g->held;
 g->held=held;
 grip=255^((held&1)<<6)^((held&2)<<4)^((held&4)<<2)^(held&8);
 if(hit&(ACT(ORANGE_F)|ACT(GO_BACK)))powerHold=8;
 keys=1023^((held&ACT(GO_START))?8:0)^((powerHold||held&ACT(GO_BACK))?4:0);
 if(powerHold)powerHold--;
 if(hit&(ACT(PICK_UP)|ACT(PICK_DOWN))){
 upward=!!(hit&ACT(PICK_UP));swipe=4;g->strokes++;g->lastPick=upward?PICK_UP:PICK_DOWN;
 }
}
static U nextSwipe(void){
 if(!swipe)return 0;
 int y=((swipe>2)==upward)?150:90;
 swipe--;return (255-y)*16|(96*16<<12)|(1<<24);
}
