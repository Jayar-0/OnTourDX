/* Keep input and scoring live. Delay the LCD overlays together, including
   any enhanced note tiles. The stage background stays on the live clock. */
static void delayDisplay(int live){
 typedef struct {
  U image[384*256],tiles[512*512];
  B mask[192*256];
  Item sprites[128];
  int count,rows,limit;
 } Picture;
 static Picture queue[7];
 static int head,available,old;
 int ticks=delayIndex>15?delayIndex-15:0;
 if(!ticks||!live||old!=ticks){available=head=0;old=ticks;if(!ticks||!live)return;}
 Picture *p=queue+head;
 memcpy(p->image,pixels,sizeof pixels);memcpy(p->mask,useStage,sizeof useStage);
 p->count=movingN;p->limit=motionLimit;p->rows=atlasY+rowHeight;
 if(movingN){
  memcpy(p->tiles,atlas,512*p->rows*sizeof(U));
  memcpy(p->sprites,moving,movingN*sizeof(Item));
 }
 head=(head+1)%7;
 if(available<ticks)available++;
 else{
  p=queue+(head+6-ticks)%7;
  memcpy(pixels,p->image,sizeof pixels);memcpy(useStage,p->mask,sizeof useStage);
  movingN=p->count;motionLimit=p->limit;atlasY=0;rowHeight=p->rows;
  if(movingN){
   memcpy(atlas,p->tiles,512*p->rows*sizeof(U));
   memcpy(moving,p->sprites,movingN*sizeof(Item));
  }
 }
}
