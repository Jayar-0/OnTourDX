static int checkUpdates;
/* Native settings window. The engine remains paused during configuration. */
static int full,scale=3,smooth,showFPS,swapLCD,configTab,hot,selected,confirmed,running;
static wchar_t prefs[640],gameFile[32768];
static HWND config;

#include "catalog.h"
#include "winpaint.h"
enum{VIDEO=0,CONTROL=1,MODS=2,HOME=3,AUDIO=5,PROFILE=6,KEYS=7,PRESENCE=8,ONLINE_PAGE=9};
static int keyboard[10]={'A','S','D','F','G',VK_UP,VK_DOWN,VK_RETURN,VK_BACK,VK_SPACE};
static int keyCapture=-1;
static int initialized,validPrefs;
enum { NAV_COUNT=9 };
static const int navID[]={41,111,1,2,46,43,26,44,109};
static const int navPage[]={HOME,ONLINE_PAGE,VIDEO,CONTROL,KEYS,AUDIO,MODS,PROFILE,PRESENCE};
static const wchar_t *navText[]={L"Home",L"Multiplayer",L"Video",L"Guitar",L"Keyboard",L"Audio",L"Mods",L"Profiles",L"Discord"};
static const wchar_t *rateName[]={L"100%",L"90%",L"80%",L"75%",L"60%",L"50%"};
static const wchar_t *helpKey[]={L"Green",L"Red",L"Yellow",L"Blue",L"Orange / Power",L"Strum up",L"Strum down",L"Start / Pause",L"Back / Power",L"Whammy"};
/* Four reserved slots keep v1 preset files compatible. */
static int reservedSlots[4];
static int *v1Opt[]={&master,&bufferMode,reservedSlots,reservedSlots+1,reservedSlots+2,reservedSlots+3};
static const wchar_t *v1Key[]={L"Master",L"Buffer"};
static const int v1Max[]={100,2,3,80,5,1},v1Def[]={100,0};
static const int stdKeys[10]={'A','S','D','F','G',VK_UP,VK_DOWN,VK_RETURN,VK_BACK,VK_SPACE};
static int reservedKey(int k){
 return k<8||k>=255||k==VK_TAB||k==VK_ESCAPE||k==VK_MENU||k==VK_LWIN||k==VK_RWIN||(k>=VK_F1&&k<=VK_F12);
}
static void resetKeys(void){memcpy(keyboard,stdKeys,sizeof keyboard);}
static U readKeys(void){
 U held=0;
 for(int j=0;j<10;j++)if(GetAsyncKeyState(keyboard[j])&0x8000)held|=ACT(j);
 return held;
}
static const wchar_t *fields[]={L"Fullscreen",L"Scale",L"Smoothing",L"FPS",L"Swap",L"QuietStage",L"HD1440",L"Software",L"FrameLimit29",L"RawSprites29",L"NoteSpeed29",L"Highway29"};
static int*values[]={&full,&scale,&smooth,&showFPS,&swapLCD,&quietStage,&hd,&software,&fpsMode,&rawSprites,&speedIndex,&highway};
static int*modValue[]={&profile,&unlockAll,&noFail,&autoMode,&practiceSpeed,&flipFrets,&soloView,&delayIndex,&volume[0],&volume[1],&volume[2],&autoPower,&customStage,&streakHUD};
static const int modCount[]={3,2,2,3,6,2,3,22,5,5,5,2,2,2};
static const wchar_t*modKey[]={L"Profile",L"Unlock",L"NoFail",L"Assist",L"Practice",L"Reverse",L"View",L"Delay",L"Guitar",L"Backing",L"Other",L"AutoPower",L"CustomStage",L"Streak"};
static void preferences(int save){
 wchar_t buf[40];DWORD n=playerRoot(prefs,570);
 if(!n||n>=570){validPrefs=0;return;}
 validPrefs=1;
 wcscat(prefs,L"\\OnTourPC");CreateDirectoryW(prefs,NULL);wcscat(prefs,L"\\display.ini");
 for(int i=0;i<2;i++){
  if(save){swprintf(buf,40,L"%d",*v1Opt[i]);WritePrivateProfileStringW(L"Ultimate",v1Key[i],buf,prefs);}
  else {U v=GetPrivateProfileIntW(L"Ultimate",v1Key[i],v1Def[i],prefs);*v1Opt[i]=v<=(U)v1Max[i]?(int)v:v1Def[i];}
 }
 int invalid=0;
 for(int i=0;i<10;i++){
  wchar_t k[24];swprintf(k,24,L"Button%d",i);
  if(save){swprintf(buf,40,L"%d",keyboard[i]);WritePrivateProfileStringW(L"Keyboard",k,buf,prefs);}
  else{
   keyboard[i]=GetPrivateProfileIntW(L"Keyboard",k,stdKeys[i],prefs);
   invalid|=reservedKey(keyboard[i]);
   for(int j=0;j<i;j++)invalid|=keyboard[j]==keyboard[i];
  }
 }
 if(invalid)resetKeys();
 if(save)paths(1);
 if(save){swprintf(buf,40,L"%d",hitGuide);WritePrivateProfileStringW(L"Video",L"HitGuide",buf,prefs);}
 else{U mode=GetPrivateProfileIntW(L"Video",L"HitGuide",0,prefs);hitGuide=mode<3?mode:0;}
 for(int i=0;i<14;i++){
  if(save){swprintf(buf,40,L"%d",*modValue[i]);WritePrivateProfileStringW(L"Mods",modKey[i],buf,prefs);}
  else{int d=i>=8&&i<=10?4:0;U val=GetPrivateProfileIntW(L"Mods",modKey[i],d,prefs);*modValue[i]=val<modCount[i]?val:d;}
 }
 for(int i=0;i<12;i++){
  if(save){swprintf(buf,40,L"%d",*values[i]);WritePrivateProfileStringW(L"Video",fields[i],buf,prefs);}
  else {U v=GetPrivateProfileIntW(L"Video",fields[i],*values[i],prefs);*values[i]=i==1?(v>=1&&v<=6?v:3):i==6?(v<=4?v:0):i==7?(v<=2?v:0):i==8?(v<=5?v:0):i==10?(v<8?v:0):i==11?(v<4?v:0):!!v;}
 }
 if(save){
  WritePrivateProfileStringW(L"Discord",L"SongTitle",shareTitle?L"1":L"0",prefs);
  WritePrivateProfileStringW(L"Discord",L"PresenceV1",discordOn?L"1":L"0",prefs);
 }else{
  shareTitle=!!GetPrivateProfileIntW(L"Discord",L"SongTitle",0,prefs);
  /* Older builds wrote Enabled=0 even when the feature was unavailable. */
  wchar_t previous[24];
  GetPrivateProfileStringW(L"Discord",L"ApplicationID",L"",previous,24,prefs);
  int fallback=validID(previous)?!!GetPrivateProfileIntW(L"Discord",L"Enabled",0,prefs):1;
  discordOn=!!GetPrivateProfileIntW(L"Discord",L"PresenceV1",fallback,prefs);
 }
 if(save&&current()){
 swprintf(buf,40,L"%u",current()->key);WritePrivateProfileStringW(L"Input",L"Device",buf,prefs);
 swprintf(buf,40,L"%d",current()->slot);WritePrivateProfileStringW(L"Input",L"Slot",buf,prefs);
 }
}
#include "calibration.h"
static Taps calibration;
static ULONGLONG tapStart;
#include "pages.h"
#include "manage.h"
static U setupHeld;
static int direction=1,busy;
static int cycle(int v,int n){return (v+direction+n)%n;}
static void switchTab(int page){
 if(app.learning)return;
 editing=0;configTab=page;keyCapture=-1;selected=hot=0;
}
static void learnPad(int justBar){
 if(!current()){note(L"Connect a guitar and choose Next device.");return;}
 neutral();app.learning=app.locked=1;readPad(current(),&app.raw);beginLesson(&app.lesson,app.raw);
 if(justBar){app.lesson.map=app.profile;app.lesson.step=9;}
 if(justBar==2){
  app.lesson.backOnly=1;app.lesson.step=8;app.lesson.map.code[GO_BACK]=-1;
 }
}
static void chooseGame(void){
 if(pickLocal(gameFile,L"Choose your USA On Tour file",L"Nintendo DS (*.nds)\0*.nds\0\0")){
  inspectRom();
  if(!readyRom)MessageBoxW(config,L"Choose the original 128 MiB US YGHE .nds file.",L"Unsupported version",MB_OK|MB_ICONWARNING);
 }
}
static void finishTaps(int apply){
 int n=calibration.n,ms=medianTap(&calibration);
 calibration.active=0;endSound();selected=hot=0;
 if(!apply)return;
 if(n<4){note(L"Tap four times or more to calibrate.");return;}
 int delay=recommendedDelay(ms,bufferMode);
 wchar_t t[360];
 swprintf(t,360,L"%d taps measured. Apply %ls +%d ms\n\nThe original setting includes the chosen buffer. Scoring still follows the game clock.",n,delay>15?L"Video":L"Audio",delay>15?(int)((delay-15)*tickMs+.5):delay*10);
 if(MessageBoxW(config,t,L"On Tour DX   /   Timing estimate",MB_OKCANCEL|MB_ICONINFORMATION)==IDOK){
   delayIndex=delay;note(L"Timing updated.");
 }
}
static void activate(int k){
 editing=0;
 if(!running&&!launcherManaged()&&k==127){
  if(net.api){note(L"Disconnect from multiplayer first.");return;}
  if(app.learning||calibration.active)return;
  preferences(1);checkUpdates=1;DestroyWindow(config);return;
 }
 if(!running&&k==126){switchTab(ONLINE_PAGE);return;}
 if(!running&&configTab==ONLINE_PAGE&&k>=112&&k<=125){onlineAction(k);return;}
 if(calibration.active){if(k==107)finishTaps(0);return;}
 if(k==106){
  if(!master){note(L"Raise Master volume to calibrate.");return;}
  endSound();soundOnline=dxOpen(bufferMode);
  if(!soundOnline||!dxPulses(master)){note(L"Check the audio output.");return;}
  tapStart=GetTickCount64();calibration=(Taps){.active=1};return;
 }
 if(app.learning&&k!=15&&(k!=16||app.lesson.backOnly))return;
 for(int j=0;j<NAV_COUNT;j++)if(k==navID[j]&&(!running||k!=111)){switchTab(navPage[j]);return;}
 if(k>=27&&k<=40){
  int j=k-27;
  if(!running||(j>=5&&j!=11))*modValue[j]=cycle(*modValue[j],modCount[j]);
 }
 if((k==22||k==23)&&(running?(gpu||vkActive):software!=1)){
  if(rawSprites)rawSprites=0;
  else if(k==22)speedIndex=cycle(speedIndex,8);
  else highway=cycle(highway,4);
 }
 if(k==21&&(running?(gpu||vkActive):software!=1))rawSprites=!rawSprites;
 if(k==20&&(running?(gpu||vkActive):software!=1))fpsMode=cycle(fpsMode,6);
 /* Saved values are 0 OpenGL, 1 Software, 2 Vulkan. Cycle in reverse order. */
 if(k==19&&!running)software=(software+3-direction)%3;
 if(k>=3&&k<=9){
  int*p=values[k-3];
  *p=k==4?cycle(*p-1,6)+1:k==9?(direction>0?((int[]){2,0,3,4,1})[hd]:((int[]){1,4,0,2,3})[hd]):!*p;
  if(k==4)full=0;
  if(k==8){visible3=pendingPair=0;}
 }
 if((k==10||k==11)&&app.count){selectPad(cycle(app.index,app.count));app.locked=1;app.note=NULL;}
 if(k==78)learnPad(2);
 if(k==12||k==13)learnPad(k==13);
 if(k==14&&current()){writeProfile(current(),NULL);selectPad(app.index);note(L"Default controls restored.");}
 if(k==15){app.learning=0;neutral();}
 if(k==16&&app.learning){skipOptional(&app.lesson,app.raw);finishLesson();}
 if(k==17&&!running)chooseGame();
 if(k==24){
  discordOn=!discordOn;retryDX=0;rejectedDX=0;
  if(!discordOn)closeDX();
 }
 if(k==25&&discordOn){
  shareTitle=!shareTitle;
  if(!shareTitle&&lastDX>1){closeDX();retryDX=0;}
 }
 if(k==108&&discordOn){closeDX();retryDX=0;rejectedDX=0;}
 if(k==47){preferences(1);note(validPrefs&&plainFile(prefs)?L"Settings saved.":L"Check the settings folder.");}
 if(k==59)resetHighway();
 if(k==110)hitGuide=cycle(hitGuide,3);
 if((k==60||k==61)&&!running){
  resetHighway();if(software!=2)software=0;quietStage=0;full=1;hd=k==60?3:1;fpsMode=k==60?0:4;showFPS=1;
 }
 if(k==63&&pickLocal(stagePath,L"Choose a 24-bit BMP",L"Bitmap image (*.bmp)\0*.bmp\0\0")){
  HBITMAP b=LoadImageW(NULL,stagePath,IMAGE_BITMAP,192,256,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
  if(b){customStage=1;quietStage=0;DeleteObject(b);note(L"Stage selected.");}
  else{customStage=0;note(L"Cannot load this bitmap.");}
 }
 if(k==64&&!running){autoPower=autoMode=practiceSpeed=noFail=0;unlockAll=0;}
 if(k==65)master=((master/5-direction+21)%21)*5;
 if(k==66)bufferMode=cycle(bufferMode,3);
 if(k==69){
  endSound();soundOnline=dxOpen(bufferMode);
  if(!soundOnline||!dxTest(master))note(L"Check your Windows audio device.");
  else note(master?L"Stereo check   /   Left, then right.":L"Master volume is muted.");
 }
 if(k==76){bufferMode=0;master=100;delayIndex=0;volume[0]=volume[1]=volume[2]=4;}
 if(k==77)resetKeys();
 if(k>=80&&k<=89)keyCapture=k-80;
 if(k>=90&&k<=92)switchTab(k==90?CONTROL:k==91?VIDEO:MODS);
 if(k>=94&&k<=96&&!running)profile=k-94;
 if(k==97)showRecords(config);
 if(k==98)openSaves();
 if(k==99)backupSaves();
 if(k>=100&&k<=105&&(k<103||!running))preset((k-100)%3,k<103);
 if(k==18){
  if(!running&&net.api&&(!net.ready||net.error)){switchTab(ONLINE_PAGE);return;}
  if(!running){
   inspectRom();
   if(!readyRom){chooseGame();if(!readyRom)return;}
  }
  endSound();preferences(1);confirmed=1;DestroyWindow(config);return;
 }
}
static void actConfig(int k,int dir){
 if(busy||!k)return;
 keyCapture=-1;busy=1;direction=dir;
 activate(k);
 busy=0;direction=1;hot=0;
 if(IsWindow(config))InvalidateRect(config,NULL,FALSE);
}
static void tabMove(int dir){
 for(int j=0;j<NAV_COUNT;j++)if(configTab==navPage[j]){
  int i=(j+dir+NAV_COUNT)%NAV_COUNT;
  if(running&&i==1)i=(i+dir+NAV_COUNT)%NAV_COUNT;
  switchTab(navPage[i]);return;
 }
}
static void focusMove(int dir){
 if(!tabCount)return;
 int p=dir==1?-1:0;
 for(int i=0;i<tabCount;i++)if(tabOrder[i]==selected)p=i;
 selected=tabOrder[(p+dir+tabCount)%tabCount];
}
static void configPad(void){
 int learning=app.learning;
 app.keys=0;pollDevice(GetTickCount64());
 U held=app.guitar.held,pressed=held&~setupHeld;setupHeld=held;
 if(editing||learning||app.learning||!pressed||keyCapture>=0)return;
 if(pressed&ACT(GO_START)){actConfig(18,1);return;}
 if(pressed&ACT(BLUE_F)){tabMove(1);return;}
 if(pressed&ACT(RED_F)){selected=18;return;}
 if(pressed&ACT(GREEN_F)){actConfig(selected?selected:18,1);return;}
 int dir=!!(pressed&ACT(PICK_DOWN))-!!(pressed&ACT(PICK_UP));
 if(dir)focusMove(dir);
}
static RECT viewRect(HWND h){
 RECT r;GetClientRect(h,&r);
 int w=r.right,d=r.bottom;
 if(w*UIH>d*UIW)w=d*UIW/UIH;else d=w*UIH/UIW;
 int x=(r.right-w)/2,y=(r.bottom-d)/2;return (RECT){x,y,x+w,y+d};
}
static void drawWindow(HWND h){
 PAINTSTRUCT ps;HDC d=BeginPaint(h,&ps);
 static HDC dc;static HBITMAP bm;
 if(!dc){
  dc=CreateCompatibleDC(d);bm=CreateCompatibleBitmap(d,UIW,UIH);SelectObject(dc,bm);
 }
 paintConfig(dc);
 RECT r=viewRect(h),client;GetClientRect(h,&client);
 if(r.top||r.left)rectFill(d,0,0,client.right,client.bottom,INK);
 if(r.right-r.left==UIW&&r.bottom-r.top==UIH)BitBlt(d,r.left,r.top,UIW,UIH,dc,0,0,SRCCOPY);
 else{
  SetStretchBltMode(d,HALFTONE);SetBrushOrgEx(d,0,0,NULL);
  StretchBlt(d,r.left,r.top,r.right-r.left,r.bottom-r.top,dc,0,0,UIW,UIH,SRCCOPY);
 }
 EndPaint(h,&ps);
}
static LRESULT CALLBACK configProc(HWND h,UINT msg,WPARAM key,LPARAM data){
 if(editing&&msg==WM_CHAR){entryInput(h,key);InvalidateRect(h,NULL,FALSE);return 0;}
 if(editing&&msg==WM_KEYDOWN){
  if(key==VK_ESCAPE||key==VK_RETURN||key==VK_TAB){
   if(key==VK_TAB){editing=selected=editing==121?122:121;}else editing=0;
   InvalidateRect(h,NULL,FALSE);
  }
  return 0;
 }
 if(msg==WM_ERASEBKGND)return 1;
 if(msg==WM_CLOSE){DestroyWindow(h);return 0;}
 if(msg==WM_PAINT){drawWindow(h);return 0;}
 if(msg==WM_DROPFILES){
  HDROP drop=(HDROP)key;
  wchar_t file[PATH_LEN]={0};UINT n=DragQueryFileW(drop,0,NULL,0);
  if(!busy&&!running&&!app.learning&&!calibration.active&&n&&n<PATH_LEN&&DragQueryFileW(drop,0,file,PATH_LEN)){
   wchar_t*ext=wcsrchr(file,L'.');
   if(ext&&!_wcsicmp(ext,L".nds")){
    wcscpy(gameFile,file);inspectRom();switchTab(HOME);
   }else note(L"Drop a supported game file (.nds).");
  }
  DragFinish(drop);InvalidateRect(h,NULL,FALSE);return 0;
 }
 if(busy)return DefWindowProcW(h,msg,key,data);
 if(msg==WM_TIMER&&!running)netTick();
 if(msg==WM_TIMER)pollDX(GetTickCount64(),running?DX_SETTINGS:DX_LAUNCHER);
 if(calibration.active){
  if(msg==WM_TIMER){
   app.focused=GetForegroundWindow()==h;
   if(app.focused){
    app.keys=0;pollDevice(GetTickCount64());
    U held=app.guitar.held;
    if((held&~setupHeld)&(ACT(PICK_UP)|ACT(PICK_DOWN)))captureTap(&calibration,dxTime());
    setupHeld=held;
   }
   if(dxTime()>=5990||GetTickCount64()-tapStart>8000){
    busy=1;finishTaps(1);busy=0;
   }
   InvalidateRect(h,NULL,FALSE);return 0;
  }
  if(msg==WM_KEYDOWN&&!(data&(1u<<30))){
   if(key==VK_SPACE)captureTap(&calibration,dxTime());
   if(key==VK_ESCAPE)finishTaps(0);
   InvalidateRect(h,NULL,FALSE);return 0;
  }
 }
 if(msg==WM_TIMER){
  {
   app.focused=GetForegroundWindow()==h;
   int wasLearning=app.learning;U old=app.guitar.held;int prev=selected,last=configTab;
   if(app.focused)configPad();
   if(IsWindow(h)&&(wasLearning||(!running&&(configTab==ONLINE_PAGE||net.api))||configTab==CONTROL||configTab==PRESENCE||old!=app.guitar.held||selected!=prev||configTab!=last||app.note)){
    if(app.note&&GetTickCount64()>=app.noteEnd)app.note=NULL;
    InvalidateRect(h,NULL,FALSE);
   }
  }
  return 0;
 }
 if(msg==WM_MOUSEMOVE||msg==WM_LBUTTONUP||msg==WM_RBUTTONUP){
  POINT p={(short)LOWORD(data),(short)HIWORD(data)};RECT r=viewRect(h);int old=hot;hot=0;
  if(PtInRect(&r,p)){
   p.x=(p.x-r.left)*UIW/(r.right-r.left);p.y=(p.y-r.top)*UIH/(r.bottom-r.top);
   for(int k=1;k<BUTTONS;k++)if(PtInRect(&hitbox[k],p))hot=k;
  }
  if(msg==WM_MOUSEMOVE){
   if(old!=hot){if(!editing)selected=0;InvalidateRect(h,NULL,FALSE);}
   if(hot)SetCursor(LoadCursorW(NULL,MAKEINTRESOURCEW(32649)));
  }else if(hot)actConfig(hot,msg==WM_RBUTTONUP?-1:1);
  return 0;
 }
 if(msg==WM_KEYDOWN&&!(data&(1u<<30))){
  if(keyCapture>=0){
   if(key==VK_ESCAPE)keyCapture=-1;
   else if(reservedKey((int)key))note(L"This key is reserved.");
   else{
    int old=keyboard[keyCapture];
    for(int i=0;i<10;i++)if(keyboard[i]==(int)key)keyboard[i]=old;
    keyboard[keyCapture]=(int)key;keyCapture=-1;
   }
  }else if(key==VK_ESCAPE){if(app.learning)actConfig(15,1);else DestroyWindow(h);}
  else if(key==VK_TAB||key==VK_UP||key==VK_DOWN)focusMove(key==VK_UP||(key==VK_TAB&&(GetKeyState(VK_SHIFT)&0x8000))?-1:1);
  else if(key==VK_LEFT||key==VK_RIGHT)tabMove(key==VK_LEFT?-1:1);
  else if(key==VK_RETURN||key==VK_SPACE)actConfig(selected?selected:18,1);
  if(IsWindow(h))InvalidateRect(h,NULL,FALSE);
  return 0;
 }
 return DefWindowProcW(h,msg,key,data);
}
static int configure(int live,int page){
 running=live;confirmed=hot=selected=busy=0;keyCapture=-1;configTab=page;
 HINSTANCE inst=GetModuleHandleW(NULL);
 if(!initialized){
  initialized=1;SetProcessDPIAware();directories();
  wchar_t mode[16]={0};
  if(straightToGame&&GetEnvironmentVariableW(L"RECOMPLAUNCHER_MODE",mode,16)==10&&!wcscmp(mode,L"bigpicture"))full=1;
  preferences(0);paths(0);findRom();
  app.index=-1;findPads();
  U id=GetPrivateProfileIntW(L"Input",L"Device",0,prefs),slot=GetPrivateProfileIntW(L"Input",L"Slot",999,prefs);
  for(int j=0;j<app.count;j++)if(app.devices[j].key==id&&app.devices[j].slot==slot){selectPad(j);app.locked=1;}
  WNDCLASSW c={0};c.hInstance=inst;c.lpfnWndProc=configProc;c.lpszClassName=L"DXUltimate10";
  c.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1));c.hCursor=LoadCursorW(NULL,MAKEINTRESOURCEW(32512));RegisterClassW(&c);
  fontSetup();
 }
 neutral();setupHeld=~0u;
 if(!live&&straightToGame){
  if(!readyRom||!validPrefs)return 0;
  return 1;
 }
 DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
 RECT r={0,0,UIW,UIH},screen;AdjustWindowRect(&r,style,0);SystemParametersInfoW(SPI_GETWORKAREA,0,&screen,0);
 int w=r.right-r.left,h=r.bottom-r.top,mw=screen.right-screen.left,mh=screen.bottom-screen.top;
 if(w>mw)w=mw;if(h>mh)h=mh;
 config=CreateWindowW(L"DXUltimate10",L"On Tour DX   /   1.4.1",style,screen.left+(mw-w)/2,screen.top+(mh-h)/2,w,h,NULL,NULL,inst,NULL);
 if(!config)return 0;
 if(!live)DragAcceptFiles(config,TRUE);
 ShowWindow(config,SW_SHOW);SetForegroundWindow(config);SetTimer(config,1,25,NULL);
 MSG m;while(IsWindow(config)&&GetMessageW(&m,NULL,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}
 calibration.active=0;app.learning=0;neutral();endSound();
 if(!confirmed){preferences(0);paths(0);if(!discordOn){closeDX();retryDX=0;}}
 return confirmed;
}
