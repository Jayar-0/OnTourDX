static U crcFeed(U c,const unsigned char*p,U n){
 static U table[256];
 if(!table[1])for(U j=0;j<256;j++){
  U v=j;for(int k=0;k<8;k++)v=(v>>1)^((v&1)?0xedb88320u:0);
  table[j]=v;
 }
 while(n--)c=(c>>8)^table[(c^*p++)&255];
 return c;
}
static U checksum(const unsigned char*p,U n){return ~crcFeed(~0u,p,n);}
#include "devices.h"
#include "discord.h"
#include "launcher.h"
#include "windowgl.h"
#include "extra.h"
static HWND wnd;
static int requestSettings,resize;
static double due;
static void windowSize(void){
 MONITORINFO m={sizeof m};GetMonitorInfoW(MonitorFromWindow(wnd,MONITOR_DEFAULTTONEAREST),&m);
 DWORD style=full?WS_POPUP:WS_OVERLAPPEDWINDOW;
 SetWindowLongPtrW(wnd,GWL_STYLE,style|WS_VISIBLE);
 RECT work=full?m.rcMonitor:m.rcWork;
 int maxW=work.right-work.left,maxH=work.bottom-work.top;
 RECT target={0,0,384*scale,256*scale};AdjustWindowRect(&target,style,0);
 int w=target.right-target.left,h=target.bottom-target.top;
 if(full||w>maxW)w=maxW;if(full||h>maxH)h=maxH;
 SetWindowPos(wnd,HWND_TOP,work.left+(maxW-w)/2,work.top+(maxH-h)/2,w,h,SWP_FRAMECHANGED|SWP_SHOWWINDOW);
 resize=0;
}
static int quitting;
static int down(int key){return GetAsyncKeyState(key)&0x8000;}
static LRESULT CALLBACK windowProc(HWND h,UINT msg,WPARAM key,LPARAM data){
 if(msg==WM_DESTROY){vkStop();vkActive=0;quitting=1;return 0;}
 if(msg==WM_KEYDOWN&&!(data&(1u<<30))){
 if(key==VK_F9){hitGuide=(hitGuide+1)%3;preferences(1);}
 if(key==VK_F5){resetHighway();preferences(1);due=0;}
 if(key==VK_F7){endSound();showRecords(h);due=0;}
 if(key==VK_F8)requestSettings=AUDIO+1;
 if(key==VK_F6)requestSettings=3;
 if(key==VK_F1)requestSettings=1;
 if(key==VK_F11){full=!full;resize=1;preferences(1);}
 if(key==VK_F2&&app.count){selectPad((app.index+1)%app.count);app.locked=1;}
 if(key==VK_F3)requestSettings=2;
 if(key==VK_F4&&app.learning){skipOptional(&app.lesson,app.raw);finishLesson();}
 if(key==VK_ESCAPE){if(app.learning)app.learning=0;else DestroyWindow(h);}
 return 0;}
 return DefWindowProcW(h,msg,key,data);
}
static const char *activeRenderer(void){
 return vkActive?"Vulkan":gpu?"OpenGL":"Software";
}
static void logRenderer(void){
 const char *name="CPU";
 VkPhysicalDeviceProperties props;
 if(vkActive){
  vkx.GetPhysicalDeviceProperties(vkx.card,&props);
  name=props.deviceName;
 }else if(gpu)name=(const char*)glGetString(GL_RENDERER);
 sessionNote("renderer=%s adapter=%.200s resolution_index=%d fps_index=%d",
             activeRenderer(),name?name:"unknown",hd,fpsMode);
}
static void recoverVulkan(const char *why){
 sessionNote("Vulkan failure at %s stage_error=%d, trying OpenGL",why,vkFailed);
 vkStop();
 vkActive=visible3=pendingPair=0;
 startGL(wnd);
 due=0;
}
static int createWindow(void){
 SetProcessDPIAware();
 HINSTANCE inst=GetModuleHandleW(NULL);
 WNDCLASSW wc={0};wc.style=CS_OWNDC;wc.lpfnWndProc=windowProc;wc.hInstance=inst;
 wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1));wc.hCursor=LoadCursorW(0,MAKEINTRESOURCEW(32512));wc.lpszClassName=L"OnTourDX100";
 RegisterClassW(&wc);
 int scale=GetSystemMetrics(SM_CYSCREEN)>840&&GetSystemMetrics(SM_CXSCREEN)>1160?3:2;
 DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
 RECT r={0,0,384*scale,256*scale};AdjustWindowRect(&r,style,0);
 wnd=CreateWindowW(wc.lpszClassName,L"On Tour DX | 1.4.2",style|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,inst,NULL);
 if(wnd){
  windowSize();
  if(software==2){
   vkActive=vkInit(wnd);
   if(!vkActive)recoverVulkan("startup");
  }else startGL(wnd);
  logRenderer();
 }timeBeginPeriod(1);
 return wnd!=NULL;
}
/* Keep presentation deadlines independent of ARM9 timing and mixing. */
static double clockMs(void){
 static LARGE_INTEGER freq; LARGE_INTEGER t;
 if(!freq.QuadPart)QueryPerformanceFrequency(&freq);
 QueryPerformanceCounter(&t);return t.QuadPart*1000.0/freq.QuadPart;
}
static void waitUntil(double target){
 for(;;){
  double left=target-clockMs();
  if(left<=0)return;
  if(left>1.4)Sleep((DWORD)(left-.7));
  else YieldProcessor();
 }
}
static unsigned shown,rate;
static void recordSwap(void){
 static ULONGLONG start;
 ULONGLONG now=GetTickCount64();if(!start)start=now;
 shown++;
 if(now-start>=500){rate=(unsigned)(shown*1000/(now-start));shown=0;start=now;}
}
static int present(void){
 if(!wnd&&!createWindow()){sessionNote("window creation failed");stop=1;return 0;}
 MSG m;while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
 if(quitting){sessionNote("window closed");return 0;}
 if(net.error){sessionNote("connection lost");MessageBoxW(wnd,L"Connection lost. Restart the launcher to reconnect.",L"On Tour DX",MB_OK|MB_ICONINFORMATION);return 0;}
 if(requestSettings){
  int page=requestSettings-1;requestSettings=0;
  endSound();ShowWindow(wnd,SW_HIDE);configure(1,page);loadedStage=0;ShowWindow(wnd,SW_SHOW);
  SetForegroundWindow(wnd);resize=1;due=0;
 }
 setRenderSize();if(resize)windowSize();
 RECT r;GetClientRect(wnd,&r);int w=r.right,h=r.bottom;
 int dw=w,dh=h;
 if(w*2>h*3)dw=h*3/2;else dh=w*2/3;
 int solo=playing()&&!menuMode&&soloView==1;
 if(solo){dw=w;dh=h;if(w*4>h*3)dw=h*3/4;else dh=w*4/3;}
 else if(soloView==2&&playing()&&!menuMode){dw=w;dh=h;if(w*9>h*16)dw=h*16/9;else dh=w*9/16;}
 int dx=(w-dw)/2,dy=(h-dh)/2;
 int fast=!net.ready&&GetForegroundWindow()==wnd&&down(VK_TAB);
 if(!!fast!=skipSound){skipSound=!!fast;endSound();due=0;}
 double nowMs=clockMs();
 static double worstLate;
 if(due&&!fast&&nowMs-due>worstLate)worstLate=nowMs-due;
 if(!due||nowMs-due>60||fast)due=nowMs;
 if(!fast)waitUntil(due);
 double stepMs=tickMs*100.0/speedPercent[net.ready?0:practiceSpeed];
 double tickStart=due;due+=stepMs;
 app.focused=GetForegroundWindow()==wnd;touch=0;
 ULONGLONG now=GetTickCount64();
 if(app.focused&&!IsIconic(wnd)&&w&&h){
 app.keys=readKeys();
 U prior=app.guitar.held;
 wndPlaying=1;pollDevice(now);wndPlaying=0;
 U nav=navigate(app.guitar.held,app.guitar.held&~prior);
 POINT pt;GetCursorPos(&pt);ScreenToClient(wnd,&pt);
 pt.x-=dx;pt.y-=dy;
 int px=dw?pt.x*384/dw:0;
 if(!solo&&down(VK_LBUTTON)&&pt.x>=0&&pt.x<dw&&pt.y>=0&&pt.y<dh&&(px>=192)!=swapLCD)
 touch=(255-pt.y*256/dh)*16|((px%192)*16<<12)|(1<<24);
 else touch=nav;
 }else neutral();
 int live=playing()&&!menuMode;
 static ULONGLONG sampleAt;
 if(now>=sampleAt){
  sessionNote("renderer=%s 3D=%d fps=%u late_ms=%.0f audio_gaps=%u song=%d multiplayer=%d focused=%d",
              activeRenderer(),gxW,rate,worstLate,dxUnderruns(),live,!!net.ready,!!app.focused);
  worstLate=0;sampleAt=now+30000;
 }
 int track=updateRecord(live);
 int activity=live;
 if(discordOn&&shareTitle&&track>=0&&currentTrack(discordTitle)==track)activity=track+2;
 if(!live||pipeDX!=INVALID_HANDLE_VALUE||!discordOn)pollDX(now,activity);
 mixFrame();
 guardRadio();
 static wchar_t old[320];
 wchar_t title[320];
 if(app.learning&&app.lesson.step<ACTIONS){
 const wchar_t*names[]={L"Green",L"Red",L"Yellow",L"Blue",L"Strum up",L"Strum down",L"Orange",L"Start",L"Back",L"Whammy"};
 swprintf(title,320,L"Mapping | %ls | F4 skip optional | Esc cancel",names[app.lesson.step]);
 }else swprintf(title,320,L"On Tour DX 1.4.2  |  %ls  |  F1 settings   F3 guitar   F6 mods   F7 records   F8 audio   F11 fullscreen",current()?current()->label:L"Keyboard");
 if(wcscmp(old,title)){SetWindowTextW(wnd,title);wcscpy(old,title);}
 if(!IsIconic(wnd)){
 raster();drawExtras();delayDisplay(live);if(live)drawHitGuide();navMarker();
 if(gpu||vkActive){
  if(showFPS||(radioMenu()&&!net.ready))gpuLabels(showFPS?(int)rate:-1,swapLCD,(radioMenu()&&!net.ready));
  static double fraction;
  /* Skip repeat frames first if the audio producer falls behind. */
  int mode=fast||!app.focused||(soundOnline&&dxBuffered()<960)?0:fpsMode;
  int cap=caps[mode],budget=frameBudget(mode,stepMs,&fraction);
  uploadUI=1;
  double begin=clockMs();
  for(int part=0;;part++){

   if(vkActive){
    int ok;
    if(part){
     /* A repeat must leave time for the next input and audio update. */
     double left=due-clockMs()-1.5;
     if(left<=0||(soundOnline&&dxBuffered()<480))break;
     ok=vkRepeat((uint64_t)(left*1000000.),w,h,dx,dy,dw,dh,solo,swapLCD,smooth);
    }
    else if(dxMenu){
     composeHD(swapLCD);
     ok=vkFrame(highImage,2*gxH,gxW,w,h,dx,dy,dw,dh,solo,swapLCD,smooth);
    }else ok=vkDisplay(pixels,useStage,u16(io+108),w,h,dx,dy,dw,dh,solo,swapLCD,smooth);
    if(!ok){
     recoverVulkan("presentation");
     logRenderer();
     break;
    }
    if(!vkPresented)break;
   }else{
   if(solo){gBindFramebuffer(FB,0);glDisable(GL_SCISSOR_TEST);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);glEnable(GL_SCISSOR_TEST);glScissor(dx,h-dy-dh,dw,dh);}
   gpuScreen(dx-(solo&&swapLCD?dw:0),h-dy-dh,solo?2*dw:dw,dh,swapLCD,smooth);
   if(solo)glDisable(GL_SCISSOR_TEST);
   SwapBuffers(glDC);
   }
   recordSwap();
   uploadUI=0;
   if(!mode||(cap&&part+1>=budget))break;
   double at=clockMs();
   double next=cap?tickStart+stepMs*(part+1)/budget:at;
   double cost=at-begin;
   if(next>=due-1.5-cost||at>=due-1.5-cost)break;
   if(cap)waitUntil(next);
   begin=clockMs();
   if(begin>=due-1.0)break;
  }
 }else{
  recordSwap();
 BITMAPINFO info={0};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
 int imgW=hd?2*gxH:384,imgH=hd?gxW:256;info.bmiHeader.biWidth=imgW;info.bmiHeader.biHeight=-imgH;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
 static U reversed[384*256];U*image=pixels;
 if(hd){composeHD(swapLCD);image=highImage;}else if(swapLCD){
  for(int y=0;y<256;y++)for(int x=0;x<384;x++)reversed[y*384+x]=pixels[y*384+(x+192)%384];
  image=reversed;
 }
 HDC dc=GetDC(wnd);
 if(dx){rectFill(dc,0,0,dx,h,0);rectFill(dc,dx+dw,0,w-dw-dx,h,0);}
 if(dy){rectFill(dc,0,0,w,dy,0);rectFill(dc,0,dy+dh,w,h-dh-dy,0);}
 SetStretchBltMode(dc,smooth?HALFTONE:COLORONCOLOR);
 if(smooth)SetBrushOrgEx(dc,0,0,NULL);
 StretchDIBits(dc,dx,dy,dw,dh,solo&&swapLCD?imgW/2:0,0,solo?imgW/2:imgW,imgH,image,&info,DIB_RGB_COLORS,SRCCOPY);
 if((radioMenu()&&!net.ready)){
  const wchar_t *msg=L"Connect in launcher";
  RECT r={dx+(swapLCD?0:dw/2),dy+dh/4,dx+(swapLCD?dw/2:dw),dy+3*dh/4};
  FillRect(dc,&r,GetStockObject(BLACK_BRUSH));SetBkColor(dc,0);SetTextColor(dc,GOLD);
  DrawTextW(dc,msg,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 }
 if(showFPS){wchar_t str[48];swprintf(str,48,L" %u FPS ",rate);SetTextColor(dc,GOLD);SetBkColor(dc,INK);TextOutW(dc,dx+4,dy+4,str,(int)wcslen(str));}
 ReleaseDC(wnd,dc);
 }
 }
 return 1;
}
