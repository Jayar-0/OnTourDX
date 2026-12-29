/* Only the current sprite table supplies note positions. */
static int fpsMode=0;
static const int caps[]={60,120,144,165,240,0};
static const double tickMs=1000.0/59.826;
/* Both GPU backends use the same fractional presentation budget.
   The game clock and input advance only in the outer loop. */
static int frameBudget(int mode,double stepMs,double *fraction){
 if(!mode||!caps[mode]){*fraction=0;return 1;}
 *fraction+=stepMs*caps[mode]/1000.;
 int count=(int)*fraction;*fraction-=count;
 return count;
}
typedef struct {int x,y,w,h;U key;int tex;} Item;
static Item moving[128];
static U atlas[512*512];
static int movingN,atlasY,atlasX,rowHeight,motionLimit,rawSprites=1;


static int signedX(U v){return ((int)(v&511)+64)%512-64;}
static void startMotion(U ctrl){
 motionLimit=movingN=atlasY=atlasX=rowHeight=0;
 if((!gpu&&!vkActive)||rawSprites||(ctrl&0x1007)!=0x1005)return;
 /* The static fret targets start with a 32px square near the strike line.
    Highway background tiles use palette 11. Keep them on the LCD. */
 for(int k=0;k<128;k++){
  B*o=oam+8*k;U a=u16(o),h=u16(o+2),t=u16(o+4);
  if((a&768)==512)continue;
  if((t>>12)==11)break;
  if((t>>12)>=12&&(a>>14)==0&&(h>>14)==2&&signedX(h)==4&&((a&255)==27||(a&255)==61||(a&255)==96||(a&255)==133)&&(t&1023))break;
  motionLimit=k+1;
 }
}
static Item *motionSprite(int k,U a,U h,U t,int w,int height){
 if(k>=motionLimit||((t>>12)<12))return NULL;
 int x=a&255,y=signedX(h);
 if(x>=192||y>=256)return NULL;
 if(atlasX+height+2>512){atlasY+=rowHeight;atlasX=rowHeight=0;}
 if(atlasY+w+2>512)return NULL;
 Item *q=moving+movingN++;
 *q=(Item){x,256-y-w,height,w,(t&0xfc00)|((a>>14)<<2)|(h>>14),(atlasY+1)*512+atlasX+1};
 atlasX+=height+2;if(w+2>rowHeight)rowHeight=w+2;
 for(int j=-1;j<=w;j++)memset(atlas+q->tex+512*j-1,0,(height+2)*sizeof(U));
 return q;
}
static int speedIndex,highway;
static const float speedOptions[]={1.f,1.15f,1.25f,1.5f,1.75f,2.f,.75f,.9f};
/* Keep the horizon and strike line fixed. The derivative at the strike
   line is the selected speed. All drawing uses the same depth map. */
static float scrollY(float y){
 if(!speedIndex||y<=116||y>=236)return y;
 float d=236-y,s=speedOptions[speedIndex];
 return 236-d*s/(1+(s-1)*d/120.f);
}
static float pitchAt(float y){return 5.12f+.130f*y;}
static void resetHighway(void){
 rawSprites=1;speedIndex=highway=fpsMode=0;
}
/* Remap a screen point, never a sprite identity. Adjacent tiles share
   the exact same boundary. The default path uses integer DS coordinates. */
static float scrollX(float x,float y){
 if(!speedIndex||y<=116||y>=236)return x;
 return 96+(x-96)*pitchAt(scrollY(y))/pitchAt(y);
}
/* Enlarge the actual sprite pixels. Keep each source pixel's center.
   Blend nearest neighbors, favoring diagonals with matching colors.
   Transparent edges use premultiplied alpha. Each sprite has a guard. */
static U scaledSprites[1536*1536];
static U cornerMix(U a,U b){
 return (a&b)+(((a^b)&0xfefefefeu)>>1);
}
static void scaleSprites(void){
 int rows=atlasY+rowHeight;
 for(int y=0;y<rows;y++)for(int x=0;x<512;x++){
  U *p=atlas+y*512+x,*d=scaledSprites+3*(y*1536+x);
  U e=*p;
  d[0]=d[1]=d[2]=d[1536]=d[1537]=d[1538]=d[3072]=d[3073]=d[3074]=e;
  if(!x||x==511||!y||y+1==rows)continue;
  U n=p[-512],s=p[512],w=p[-1],r=p[1];
  if(e==n&&e==s&&e==w&&e==r)continue;
  /* A short tent filter softens stair steps without changing the center. */
  U nn=cornerMix(e,cornerMix(e,n)),ss=cornerMix(e,cornerMix(e,s));
  U ww=cornerMix(e,cornerMix(e,w)),rr=cornerMix(e,cornerMix(e,r));
  d[1]=nn;d[3073]=ss;d[1536]=ww;d[1538]=rr;
  d[0]=cornerMix(nn,cornerMix(nn,cornerMix(w,p[-513])));
  d[2]=cornerMix(nn,cornerMix(nn,cornerMix(r,p[-511])));
  d[3072]=cornerMix(ss,cornerMix(ss,cornerMix(w,p[511])));
  d[3074]=cornerMix(ss,cornerMix(ss,cornerMix(r,p[513])));
  if(n==s||w==r)continue;
  if(n==w)d[0]=cornerMix(n,cornerMix(n,nn));
  if(n==r)d[2]=cornerMix(n,cornerMix(n,nn));
  if(s==w)d[3072]=cornerMix(s,cornerMix(s,ss));
  if(s==r)d[3074]=cornerMix(s,cornerMix(s,ss));
 }
}

#if defined(_WIN32) || defined(TEST_VK)
#include "vkmotion.h"
#endif
