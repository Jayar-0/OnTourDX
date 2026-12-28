/* Compatibility OpenGL backend. The game supplies homogeneous vertices.
   Render the two capture passes offscreen and retain the last complete pair. */
static int gpu,software;
#if defined(_WIN32) || defined(TEST_GL)
#ifdef _WIN32
#include <GL/gl.h>
#define GETGL wglGetProcAddress
#else
#define APIENTRY
#define WINGDIAPI extern
#include "gltest.h"
extern void *eglGetProcAddress(const char*);
#define GETGL eglGetProcAddress
#endif
#define FN(n,...) static void (APIENTRY *g##n)(__VA_ARGS__)
FN(GenFramebuffers,int,U*); FN(BindFramebuffer,U,U);
FN(FramebufferTexture2D,U,U,U,U,int);
FN(GenRenderbuffers,int,U*); FN(BindRenderbuffer,U,U);
FN(RenderbufferStorage,U,U,int,int);
FN(FramebufferRenderbuffer,U,U,U,U);
FN(BlendFuncSeparate,U,U,U,U);
static U (APIENTRY *gCheckFramebufferStatus)(U);
#define FB 0x8d40
#define RB 0x8d41
#define COLOR0 0x8ce0
#define T GL_TEXTURE_2D
static U fb,depthID,planes[4],uiTex,epoch=1;
static int work,first=-1,second=-1,pair=-1,started,batching;
static U pairAt,oldT,oldP,oldA,oldC;
static float su,sv;
static void filtering(int linear){
 glTexParameteri(T,GL_TEXTURE_MIN_FILTER,linear?GL_LINEAR:GL_NEAREST);
 glTexParameteri(T,GL_TEXTURE_MAG_FILTER,linear?GL_LINEAR:GL_NEAREST);
 glTexParameteri(T,GL_TEXTURE_WRAP_S,0x812f);
 glTexParameteri(T,GL_TEXTURE_WRAP_T,0x812f);
}
static int gpuSize(void){
 if(batching){glEnd();batching=0;}
 first=second=pair=-1;started=work=0;visible3=0;
 gBindFramebuffer(FB,fb);
 gBindRenderbuffer(RB,depthID);
 gRenderbufferStorage(RB,0x81a6,gxH,gxW);
 gFramebufferRenderbuffer(FB,0x8d00,RB,depthID);
 for(int i=0;i<4;i++){
  glBindTexture(T,planes[i]);filtering(0);
  glTexImage2D(T,0,GL_RGBA8,gxH,gxW,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
  gFramebufferTexture2D(FB,COLOR0,T,planes[i],0);
  if(gCheckFramebufferStatus(FB)!=0x8cd5){gBindFramebuffer(FB,0);return 0;}
 }
 gBindFramebuffer(FB,0);return 1;
}
static int gpuInit(void){
#define LOAD(n) do{g##n=(void*)GETGL("gl"#n);if((uintptr_t)g##n<4096||(uintptr_t)g##n==UINTPTR_MAX)return 0;}while(0)
 LOAD(GenFramebuffers);LOAD(BindFramebuffer);LOAD(FramebufferTexture2D);
 LOAD(GenRenderbuffers);LOAD(BindRenderbuffer);LOAD(RenderbufferStorage);
 LOAD(FramebufferRenderbuffer);LOAD(CheckFramebufferStatus);LOAD(BlendFuncSeparate);
#undef LOAD
 gGenFramebuffers(1,&fb);gGenRenderbuffers(1,&depthID);
 glGenTextures(4,planes);glGenTextures(1,&uiTex);
 glBindTexture(T,uiTex);filtering(0);
 glTexImage2D(T,0,GL_RGBA8,384,256,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
 glEnable(GL_BLEND);glAlphaFunc(GL_GREATER,0);glEnable(GL_ALPHA_TEST);
 return gpuSize();
}
static void startPass(void){
 if(started)return;
 gBindFramebuffer(FB,fb);
 gFramebufferTexture2D(FB,COLOR0,T,planes[work],0);
 glViewport(0,0,gxH,gxW);glClearColor(0,0,0,0);
 glDepthMask(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glEnable(GL_DEPTH_TEST);gBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 started=1;
}
typedef struct {U id,tex,pal,age,hash;} Cached;
static Cached cache[256];
static U digest(U h,const B*p,U n){
 for(U i=0;i<n;i++)h=(h^p[i])*16777619u;
 return h;
}
static void bindGameTexture(void){
 static U rgba[1024*1024];
 U t=texture,fmt=t>>26&7,w=8<<((t>>20)&7),h=8<<((t>>23)&7);
 U slot=((t>>3)^palette3^(t>>12))&255;
 Cached*c=&cache[slot];su=1.f/w;sv=1.f/h;
 if(!c->id)glGenTextures(1,&c->id);
 glBindTexture(T,c->id);
 int same=c->tex==t&&c->pal==palette3;
 if(same&&c->age==epoch)return;
 c->age=epoch;
 static const U bits[]={0,8,2,4,8,0,8,16},colors[]={0,32,4,16,256,0,8,0};
 U count=colors[fmt]*2,pos=(palette3*(fmt==2?8:16))&65535;
 U hash=digest(2166136261u,textureBase()+(t&65535)*8,w*h*bits[fmt]/8);
 for(U i=0;i<count;i++)hash=(hash^paletteBase()[(pos+i)&65535])*16777619u;
 if(same&&hash==c->hash)return;
 c->tex=t;c->pal=palette3;c->hash=hash;
 for(U y=0;y<h;y++)for(U x=0;x<w;x++){
  U a=texel3(x,y,0);
  rgba[y*w+x]=(a&32768)?((a&31)*255/31)|(((a>>5&31)*255/31)<<8)|(((a>>10&31)*255/31)<<16)|((texAlpha*255/31)<<24):0;
 }
 filtering(0);
 if(t&65536)glTexParameteri(T,GL_TEXTURE_WRAP_S,(t&262144)?0x8370:GL_REPEAT);
 if(t&131072)glTexParameteri(T,GL_TEXTURE_WRAP_T,(t&524288)?0x8370:GL_REPEAT);
 glTexImage2D(T,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
}
static void gpuTri(Point3 a,Point3 b,Point3 c){
 U alpha=poly>>16&31,fmt=texture>>26&7;
 if(!alpha)return;
 if(!batching||oldT!=texture||oldP!=palette3||oldA!=poly||(!fmt&&oldC!=a.color)){
  if(batching)glEnd();
  startPass();oldT=texture;oldP=palette3;oldA=poly;oldC=a.color;
  glDepthMask((alpha==31&&fmt!=1&&fmt!=6)||(poly&2048));
  if(fmt){glEnable(T);bindGameTexture();glColor4f(1,1,1,alpha/31.f);}
  else {glDisable(T);glColor4f((a.color&31)/31.f,(a.color>>5&31)/31.f,(a.color>>10&31)/31.f,alpha/31.f);}
  glBegin(GL_TRIANGLES);batching=1;
 }
 Point3 pts[]={a,b,c};
 for(int i=0;i<3;i++){Point3 p=pts[i];glTexCoord2f(p.u*su,p.v*sv);glVertex4f(-p.y,p.x,p.z,p.w);}
}
static void gpuSwap(void){
 if(batching){glEnd();batching=0;}
 startPass();started=0;epoch++;
 if((io[0x67]&128)&&(io[0]&7)==5){
  if(!(io[0x67]&1)){pair=work;pairAt=frames;}
  else if(pair>=0&&frames-pairAt<=1){first=pair;second=work;pair=-1;visible3=1;}
 }else{first=work;second=pair=-1;visible3=1;}
 for(int i=0;i<4;i++)if(i!=first&&i!=second&&i!=pair){work=i;break;}
 gBindFramebuffer(FB,0);
}
#endif
