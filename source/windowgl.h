#include "screen.h"
static HDC glDC;
static HGLRC contextGL;
static void startGL(HWND window){
 if(software==1)return;
 glDC=GetDC(window);
 PIXELFORMATDESCRIPTOR fmt={0};fmt.nSize=sizeof fmt;fmt.nVersion=1;
 fmt.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
 fmt.iPixelType=PFD_TYPE_RGBA;fmt.cColorBits=32;fmt.cDepthBits=24;
 int pf=ChoosePixelFormat(glDC,&fmt);
 if(pf&&SetPixelFormat(glDC,pf,&fmt)){
  contextGL=wglCreateContext(glDC);
  if(contextGL&&wglMakeCurrent(glDC,contextGL)&&gpuInit()){
   gpu=1;
   BOOL (WINAPI *interval)(int)=(void*)wglGetProcAddress("wglSwapIntervalEXT");
   if((uintptr_t)interval>4096&&(uintptr_t)interval!=UINTPTR_MAX)interval(0);
   return;
  }
 }
 wglMakeCurrent(NULL,NULL);if(contextGL)wglDeleteContext(contextGL);
 ReleaseDC(window,glDC);glDC=NULL;contextGL=NULL;
 MessageBoxW(window,L"OpenGL is unavailable. Using software rendering for this session.",L"On Tour DX 1.4.2",MB_OK);
}
/* Render the small text overlays into LCD memory before the GPU upload. */
static void gpuLabels(int fps,int flip,int radio){
 static HDC dc;static U*bits;
 if(!dc){
  BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);b.bmiHeader.biWidth=384;
  b.bmiHeader.biHeight=-256;b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
  dc=CreateCompatibleDC(NULL);
  HBITMAP bm=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&bits,NULL,0);
  if(!bm){DeleteDC(dc);dc=NULL;return;}
  SelectObject(dc,bm);SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));
  SetTextColor(dc,GOLD);SetBkColor(dc,INK);
 }
 memcpy(bits,pixels,sizeof pixels);
 if(radio){
  RECT r={193,66,383,194};FillRect(dc,&r,GetStockObject(BLACK_BRUSH));
  DrawTextW(dc,L"Connect in launcher\nUse Exit to return",-1,&r,DT_CENTER);
 }
 if(fps>=0){
  wchar_t t[32];swprintf(t,32,L" %d FPS ",fps);
  TextOutW(dc,192*flip,0,t,(int)wcslen(t));
  if(!flip)for(int y=0;y<16;y++)memset(useStage+y*192,0,56);
 }
 GdiFlush();memcpy(pixels,bits,sizeof pixels);
}
