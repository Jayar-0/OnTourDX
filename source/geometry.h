static int quietStage,hd;
enum { MAX_STAGE=1440*1080 };
static int gxW=256,gxH=192,gxN=49152,pendingPair;
/* Software implementation of the subset of the geometry FIFO used on stage.
   Matrices are column-major. The output plane follows the unrotated LCD. */
typedef struct {float m[16];} Mat;
typedef struct {float x,y,z,w,u,v;U color;} Point3;
static Mat matrix[4],stack3[32],proj,texStack;
static U mode3,texture,palette3,poly,color3,prim,nvert;
static float st3[2],xyz3[3],depth3[MAX_STAGE];
static U stage[MAX_STAGE],back3[MAX_STAGE],visible3;
static Point3 vertex[4];
static Mat identity3(void){Mat a={{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}};return a;}
static Mat product3(Mat a,Mat b){
 Mat c={{0}};
 for(int j=0;j<16;j+=4)for(int k=0;k<4;k++)for(int i=0;i<4;i++)c.m[j+i]+=a.m[4*k+i]*b.m[j+k];
 return c;
}
static void transform3(Mat*a,float*p){
 float x=p[0],y=p[1],z=p[2],w=p[3];for(int i=0;i<4;i++)p[i]=a->m[i]*x+a->m[i+4]*y+a->m[i+8]*z+a->m[i+12]*w;
}
static int wrap3(int a,int n,int rep,int mirror){
 if(!rep)return a<0?0:a>=n?n-1:a;
 return (mirror&&(a&n))?n-1-(a&(n-1)):a&(n-1);
}
/* Menus bind B/G as texture and palette banks. Gameplay uses A/F. */
static int render3D(void){return !quietStage||(io[0x241]&0x9f)==0x83;}
static B*textureBase(void){return video+((io[0x241]&0x9f)==0x83?0x820000:0x800000);}
static B*paletteBase(void){return video+((io[0x246]&0x9f)==0x83?0x894000:0x890000);}
static U texAlpha;
static U texel3(float u,float v,U plain){
 texAlpha=31;U t=texture,fmt=t>>26&7;if(!fmt)return plain|32768;
 int w=8<<((t>>20)&7),h=8<<((t>>23)&7);
 int x=wrap3((int)floorf(u),w,t&65536,t&262144),y=wrap3((int)floorf(v),h,t&131072,t&524288);
 U j=x+w*y,off=(t&65535)*8,k=0;
 B*data=textureBase();
 switch(fmt){
 case 1:k=data[off+j];texAlpha=(k>>5)*31/7;if(!texAlpha)return 0;k&=31;break;
 case 2:k=data[off+j/4]>>(2*(j%4))&3;break;
 case 3:k=data[off+j/2]>>(4*(j%2))&15;break;
 case 4:k=data[off+j];break;
 case 6:k=data[off+j];texAlpha=k>>3;if(!texAlpha)return 0;k&=7;break;
 case 7:return data[off+2*j]+256*data[off+2*j+1];
 default:return 0;
 }
 if(k==0&&(t&(1<<29))&&fmt>=2&&fmt<=4)return 0;
 U pos=((palette3&8191)*(fmt==2?8:16)+2*k)&0xffff;
 B*p=paletteBase()+pos;
 return 32768|p[0]|(p[1]<<8);
}
#include "gpu.h"
static int vkActive;
#if defined(_WIN32) || defined(TEST_VK)
#include "vkstage.h"
#endif
static float low3(float a,float b,float c){return a<b?(a<c?a:c):(b<c?b:c);}
static U blend3(U src,U dst,U a){
 if(a>=31)return src;
 U c=32768;for(U k=0;k<=10;k+=5)c|=((((src>>k)&31)*a+((dst>>k)&31)*(31-a)+15)/31)<<k;
 return c;
}
static void triangle3(Point3 a,Point3 b,Point3 c){
 U alpha=(poly>>16)&31; if(!alpha)return;
 if(a.w<=0||b.w<=0||c.w<=0)return;
 float dx=b.x-a.x,dy=b.y-a.y,ex=c.x-a.x,ey=c.y-a.y;
 float det=dx*ey-dy*ex;if(fabsf(det)<0.01f)return;
 int x0=(int)low3(a.x,b.x,c.x),x1=-(int)low3(-a.x,-b.x,-c.x);
 int y0=(int)low3(a.y,b.y,c.y),y1=-(int)low3(-a.y,-b.y,-c.y);
 if(x0<0)x0=0;if(x1>=gxW)x1=gxW-1;if(y0<0)y0=0;if(y1>=gxH)y1=gxH-1;
#if defined(_WIN32) || defined(TEST_VK)
 if(vkActive){vkTriangle(a,b,c,x0,x1,y0,y1);return;}
#endif
 for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
  float sx=x+.5f-a.x,sy=y+.5f-a.y;
  float j=(sx*ey-sy*ex)/det,k=(sy*dx-sx*dy)/det,i=1-j-k;
  if(i<0||j<0||k<0)continue;
  int idx=y*gxW+x;
  float z=a.z*i+b.z*j+c.z*k;
  if(z>=depth3[idx])continue;
  float w=a.w*i+b.w*j+c.w*k;
  U col=texel3((a.u*i+b.u*j+c.u*k)/w,(a.v*i+b.v*j+c.v*k)/w,a.color);
  if(col&32768){
  U opacity=(texAlpha*alpha+15)/31;
  if(!opacity)continue;
  if(opacity==31||(poly&2048))depth3[idx]=z;
  if(opacity==31){back3[idx]=(col&65535)|(31u<<16);continue;}
  U dst=back3[idx],da=dst>>16;
  U dWeight=(da*(31-opacity)+15)/31,total=dWeight+opacity;
  U color=dWeight?blend3(col,dst,(opacity*31+total/2)/total):col;
  back3[idx]=(color&65535)|(total<<16);
  }
 }
}
/* Clip in homogeneous space. Keep the unscaled UVs until after clipping. */
static float plane3(Point3 p,int j){
 switch(j){
 case 0:return p.w-0.00001f;
 case 1:return p.w+p.z;
 case 2:return p.w-p.z;
 case 3:return p.w+p.x;
 case 4:return p.w-p.x;
 case 5:return p.w+p.y;
 default:return p.w-p.y;
 }
}
static Point3 screen3(Point3 p){
 float w=1.f/p.w;
 return (Point3){gxW*.5f+p.x*(gxW*.5f)*w,gxH*.5f-p.y*(gxH*.5f)*w,p.z*w,w,p.u*w,p.v*w,p.color};
}
static void clip3(Point3 a,Point3 b,Point3 c){
#if defined(_WIN32) || defined(TEST_GL)
 if(gpu){gpuTri(a,b,c);return;}
#endif
 Point3 buf[2][12]={{a,b,c}};
 int n=3,side=0;
 for(int j=0;j<7;j++){
  Point3 *in=buf[side],*out=buf[side^1];
  int m=0,inside=0;
  for(int i=0;i<n;i++)inside+=plane3(in[i],j)>=0;
  if(!inside)return;
  if(inside==n)continue;
  Point3 p=in[n-1];float d=plane3(p,j);
  for(int i=0;i<n;i++){
   Point3 q=in[i];float e=plane3(q,j);
   if((d<0)!=(e<0)){
    float t=d/(d-e);
    out[m++]=(Point3){p.x+t*(q.x-p.x),p.y+t*(q.y-p.y),p.z+t*(q.z-p.z),
                       p.w+t*(q.w-p.w),p.u+t*(q.u-p.u),p.v+t*(q.v-p.v),a.color};
   }
   if(e>=0)out[m++]=q;
   p=q;d=e;
  }
  n=m;side^=1;
  if(n<3)return;
 }
 Point3 *v=buf[side];
 for(int i=0;i<n;i++)v[i]=screen3(v[i]);
 for(int i=2;i<n;i++)triangle3(v[0],v[i-1],v[i]);
}
static void add3(void){
 float p[]={xyz3[0],xyz3[1],xyz3[2],1};
 transform3(&matrix[1],p);transform3(&matrix[0],p);
 Point3 q={p[0],p[1],p[2],p[3],st3[0],st3[1],color3};
 vertex[nvert++]=q;
 if(nvert==3&&(prim==0||prim==2)){
 clip3(vertex[0],vertex[1],vertex[2]);nvert=0;
 if(prim==2){vertex[0]=vertex[1];vertex[1]=vertex[2];nvert=2;}
 }else if(nvert==4){
 clip3(vertex[0],vertex[1],vertex[2]);
 clip3(vertex[prim==3?1:0],vertex[2],vertex[3]);nvert=0;
 if(prim==3){vertex[0]=vertex[2];vertex[1]=vertex[3];nvert=2;}
 }
}
static void command3(U op,U*p){
 Mat a=identity3(),*m=&matrix[mode3==2?1:mode3];U v=p[0];
 switch(op){
 case 16:mode3=v&3;break;
 case 17:if(!mode3){proj=*m;projectLevel=1;}else if(mode3==3)texStack=*m;else {stack3[sp3]=*m;sp3=(sp3+1)&31;}break;
 case 18:if(!mode3){*m=proj;projectLevel=0;}else if(mode3==3)*m=texStack;else {sp3=(sp3-v)&31;*m=stack3[sp3];}break;
 case 19:stack3[v&31]=*m;break;
 case 20:*m=stack3[v&31];break;
 case 21:*m=a;break;
 case 22:case 23:case 24:case 25:case 26:{
 int rows=(op==22||op==24)?4:3,cols=op==26?3:4;
 for(int j=0;j<cols;j++)for(int i=0;i<rows;i++)a.m[j*4+i]=(int32_t)p[j*rows+i]/4096.f;
 *m=op<24?a:product3(*m,a);break;}
 case 27:case 28:for(int j=0;j<3;j++)a.m[op==27?5*j:12+j]=(int32_t)p[j]/4096.f;*m=product3(*m,a);break;
 case 32:case 48:color3=v&32767;break;
 case 34:{
 float t[]={(int16_t)v/16.f,(int16_t)(v>>16)/16.f,1.f/16,1.f/16};
 if(texture>>30==1)transform3(&matrix[3],t);
 st3[0]=t[0];st3[1]=t[1];break;}
 case 35:case 37:case 38:case 39:
 xyz3[op==39?1:0]=(int16_t)v/4096.f;xyz3[op==35||op==37?1:2]=(int16_t)(v>>16)/4096.f;
 if(op==35)xyz3[2]=(int16_t)p[1]/4096.f;
 add3();break;
 case 40:case 36:for(int j=0;j<3;j++){
 int d=(int)((v>>(10*j))&1023);if(d>=512)d-=1024;
 xyz3[j]=op==40?xyz3[j]+d/4096.f:d/64.f;
 }add3();break;
 case 41:poly=v;break;
 case 42:texture=v;break;
 case 43:palette3=v;break;
 case 64:prim=v&3;nvert=0;break;
 case 80:{
#if defined(_WIN32) || defined(TEST_VK)
 if(vkActive){vkStageSwap();break;}
#endif
#if defined(_WIN32) || defined(TEST_GL)
 if(gpu){gpuSwap();break;}
#endif
 /* The game alternates venue and performer passes in capture mode.
    Retain the most recent complete pair for the host display. */
 static U bg[MAX_STAGE],bgFrame;
 if((io[0x67]&128)&&(io[0]&7)==5){
  if(!(io[0x67]&1)){
   for(int i=0;i<gxN;i++)bg[i]=back3[i]?blend3(back3[i],32768,back3[i]>>16):0;
   bgFrame=frames;pendingPair=1;
  }else if(pendingPair&&frames-bgFrame<=1){
   for(int i=0;i<gxN;i++)stage[i]=back3[i]?blend3(back3[i],bg[i],back3[i]>>16):bg[i];
   pendingPair=0;visible3=1;
  }
 }else{pendingPair=0;memcpy(stage,back3,gxN*sizeof(U));visible3=1;}
 }
 memset(back3,0,gxN*sizeof(U));for(int j=0;j<gxN;j++)depth3[j]=1e6f;break;
 }
}
static void fifo3(U value){
 static U cmds,params[32],used;
 if(!cmds)cmds=value;else params[used++]=value;
 while(cmds){
 U op=cmds&255;
 U n=(op==0||op==17||op==21||op==65)?0:op==22||op==24?16:op==23||op==25?12:op==26?9:op==27||op==28?3:op==35?2:op==52?32:1;
 if(used<n)return;
 if(op)command3(op,params);
 cmds>>=8;used=0;
 }
}
static void port3(U a,U v){
 if(a<0x4000440)fifo3(v);
 else {U op=(a-0x4000400)/4;if(op<=21||op==41||op==42||op==43||op==80)command3(op,&v);}
}

static void setRenderSize(void){
 static const int sizes[]={256,1440,540,720,1080};
 int w=sizes[hd];
 if(gxW==w)return;
#if defined(_WIN32) || defined(TEST_VK)
 triCountVK=texBytesVK=0;
#endif
 gxW=w;gxH=w*3/4;gxN=gxW*gxH;
 pendingPair=visible3=0;
#if defined(_WIN32) || defined(TEST_GL)
 if(gpu&&!gpuSize())gpu=0;
#endif
 memset(back3,0,gxN*sizeof(U));
 for(int i=0;i<gxN;i++)depth3[i]=1e6f;
}
