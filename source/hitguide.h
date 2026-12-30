/* A strum sweep on the first YGHE sustain accepted note head centers
   at roughly 208..245 in native LCD coordinates. Visual guide only. */
static int hitGuide;
static void guidePixel(int x,int y,U col,U weight){
 if((unsigned)x>=192||(unsigned)y>=256)return;
 U *p=pixels+y*384+x,old=*p;
 U rb=(((old&0xff00ff)*(256-weight)+(col&0xff00ff)*weight)>>8)&0xff00ff;
 U g=(((old&0xff00)*(256-weight)+(col&0xff00)*weight)>>8)&0xff00;
 *p=rb|g;useStage[y*192+x]=0;
}
static void drawHitGuide(void){
 if(!hitGuide)return;
 int lag=delayIndex>15?(delayIndex-15)*2:0;
 int top=208-lag,base=245-lag;
 if((gpu||vkActive)&&!rawSprites){top=(int)(scrollY(top)+.5f);base=(int)(scrollY(base)+.5f);}
 U edge=0x72f1ff;
 for(int y=top;y<=base;y++){
  float pitch=pitchAt(y);
  int l=(int)(96-2*pitch),r=191-l;
  int d=y-top<base-y?y-top:base-y;
  for(int x=l;x<=r;x++){
   int side=x-l<r-x?x-l:r-x;
   U pixel=pixels[y*384+x];
   int bright=(pixel&255)>140||((pixel>>8)&255)>140||((pixel>>16)&255)>140;
   if(!d){
    int gap=0;
    for(int k=1;k<4;k++){int cx=(int)(96+(k-2)*pitch);if(x>=cx-1&&x<=cx+1)gap=1;}
    if(!gap)guidePixel(x,y,side<7?0xffffff:edge,bright?78:213);
   }else if(side==0)guidePixel(x,y,edge,d<=5?255:110);
   else if(hitGuide==1&&!bright)guidePixel(x,y,0x19c7f4,19+(d<5?(5-d)*9:0));
  }
  int mid=(top+base)/2,dist=y>mid?y-mid:mid-y;
  if(dist<=3)for(int i=dist;i<=4;i++){
   guidePixel(l-2-i,y,edge,245);guidePixel(r+2+i,y,edge,245);
  }
 }
}
