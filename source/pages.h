/* Main window, re-used while the native game is suspended. */
static const wchar_t *onOff(int on){return on?L"On":L"Off";}
static const wchar_t *renderSize[]={L"Native",L"1440p",L"540p",L"720p",L"1080p"};
static const wchar_t *assistName[]={L"Manual",L"Auto-strum",L"Bot"};
static void keyName(int k,wchar_t out[48]){
 UINT code=MapVirtualKeyW(k,MAPVK_VK_TO_VSC);
 if(k>=VK_PRIOR&&k<=VK_DOWN)code|=256;
 if(!GetKeyNameTextW((LONG)code<<16,out,48))swprintf(out,48,L"Key %d",k);
}
static void sideBar(HDC dc){
 wchar_t t[100];
 rectFill(dc,0,0,208,UIH,RGB(21,21,23));
 rectFill(dc,207,0,1,UIH,EDGE_COL);
 label(dc,22,21,169,32,L"ON TOUR DX",10,WHITEISH,0);
 label(dc,23,53,169,18,L"V1.4.1  /  PC",7,SOFT,0);
 for(int i=0;i<NAV_COUNT;i++){
  int y=97+46*i+(i>=2?22:0);
  if(i==2)rectFill(dc,21,198,165,1,EDGE_COL);
  int id=running&&i==1?0:navID[i],on=configTab==navPage[i];
  addTarget(id,13,y,182,43);
  if(on||(id&&hot==id))rectFill(dc,13,y,182,43,on?RGB(62,34,28):CELL);
  if(on)rectFill(dc,13,y,3,43,REDDX);
  swprintf(t,100,L"%02d",i+1);
  label(dc,25,y,28,43,t,7,on?REDDX:SOFT,0);
  label(dc,58,y,135,43,navText[i],1,id?(on?RGB(255,140,99):WHITEISH):RGB(94,94,99),0);
  focusRing(dc,id);
 }
 rectFill(dc,21,548,165,1,EDGE_COL);
 label(dc,23,565,170,25,L"ACTIVE PROFILE",7,SOFT,0);
 swprintf(t,100,L"Player %d",profile+1);
 label(dc,22,586,166,37,t,8,WHITEISH,0);
 disc(dc,29,646,5,5,assisted()?GOLD:MINT);
 label(dc,44,628,155,36,assisted()?L"Mods save":L"Normal save",0,SOFT,0);
}
static void heading(HDC dc,const wchar_t*title,const wchar_t*description){
 label(dc,232,21,858,48,title,3,WHITEISH,0);
 label(dc,234,73,861,25,description,0,SOFT,0);
 rectFill(dc,232,109,864,1,EDGE_COL);
}
#include "netdialog.h"
static const wchar_t *rendererName(void){
 if(running)return vkActive?L"Vulkan":gpu?L"OpenGL":L"Software";
 return software==2?L"Vulkan":software?L"Software":L"OpenGL";
}
static void homePage(HDC dc){
 wchar_t t[180];
 launcherLogo(dc);
 if(!running&&!launcherManaged())button(dc,127,248,328,214,46,L"Check for updates",0);
 if(!running)button(dc,126,880,328,196,46,net.ready?(guest?L"Online  /  Join":L"Online  /  Host"):L"Multiplayer",net.ready?2:0);
 if(running)label(dc,232,363,864,23,L"GAME PAUSED",7,GOLD,1);
 rectFill(dc,232,399,864,85,PANEL);
 label(dc,251,407,356,24,L"GAME FILE",7,SOFT,0);
 label(dc,251,431,512,39,gameFile[0]?baseName(gameFile):romStatus,10,WHITEISH,0);
 if(!running)button(dc,17,878,420,197,42,gameFile[0]?L"Change file":L"Choose .nds",0);
 label(dc,738,425,124,34,readyRom?L"YGHE  /  OK":L"Setup needed",7,readyRom?MINT:GOLD,0);
 for(int i=0;i<3;i++){
  int x=232+i*293;
  rectFill(dc,x,500,278,90,hot==90+i?CELL:PANEL);
  addTarget(90+i,x,500,278,90);
  label(dc,x+18,512,230,26,((const wchar_t*[]){L"CONTROLLER",L"DISPLAY",L"PLAY MODE"})[i],7,SOFT,0);
  if(i==1)swprintf(t,180,L"%ls   /   %ls",rendererName(),renderSize[hd]);
  if(i==2)swprintf(t,180,L"%ls   /   %ls",assistName[autoMode],rateName[practiceSpeed]);
  label(dc,x+18,539,242,36,i?t:current()?current()->label:L"Keyboard",10,WHITEISH,0);
  focusRing(dc,90+i);
 }
}
static void videoPage(HDC dc){
 wchar_t t[70];
 heading(dc,L"Video",L"Original keeps the game’s note positions. Enhanced unlocks speed and highway styles on Vulkan and OpenGL.");
 const wchar_t *titles[]={L"Display mode",L"Window size",L"Scaling filter",L"Frame counter",L"Touchscreen",L"Stage graphics",L"3D resolution",L"Renderer",L"Frame limit",L"Notes",L"Note speed",L"Highway"};
 const wchar_t *limits[]={L"Original",L"120 FPS",L"144 FPS",L"165 FPS",L"240 FPS",L"Unlimited"};
 const wchar_t *speeds[]={L"1.00x",L"1.15x",L"1.25x",L"1.50x",L"1.75x",L"2.00x",L"0.75x",L"0.90x"};
 const wchar_t *styles[]={L"Original",L"Midnight blue",L"Purple",L"Fret colors"};
 int cpu=running?!(gpu||vkActive):software==1;
 swprintf(t,70,L"%d x %d",384*scale,256*scale);
 const wchar_t *options[]={full?L"Borderless":L"Windowed",t,smooth?L"Smooth":L"Sharp pixels",onOff(showFPS),swapLCD?L"Left":L"Right",quietStage?L"Dark":L"Original 3D",renderSize[hd],rendererName(),cpu?L"Original":limits[fpsMode],cpu||rawSprites?L"Original":L"Enhanced",cpu?L"Use GPU":rawSprites?L"Enable Enhanced":speeds[speedIndex],cpu?L"Use GPU":rawSprites?L"Enable Enhanced":styles[highway]};
 for(int k=0;k<12;k++){
  int id=(k==7&&running)||(k>=8&&cpu)?0:k>=7?12+k:3+k;
  field(dc,id,232+439*(k/6),128+62*(k%6),425,titles[k],options[k],0);
 }
 button(dc,59,232,519,258,44,L"Restore original notes",0);
 if(!running){
  button(dc,60,502,519,186,44,L"Performance",0);
  button(dc,61,700,519,188,44,L"1440p / 240 Hz",2);
 }
 label(dc,232,571,862,27,L"Frame limit affects presentation. The original game still updates at about 60 ticks per second.",0,SOFT,0);
}
static void modsPage(HDC dc){
 heading(dc,L"Mods",running?L"Save profiles and gameplay assists are locked during the original game.":L"Gameplay assists use separate saves. Unlock All leaves your real career results intact.");
 const wchar_t *views[]={L"Dual screens",L"Highway only",L"Wide 16:9"};
 const wchar_t *names[]={L"Unlock All",L"No Fail",L"Playing assist",L"Practice speed",L"Auto Star Power",L"Reverse frets",L"Gameplay view",L"Stage backdrop",L"Score and streak"};
 const wchar_t *opts[]={onOff(unlockAll),onOff(noFail),assistName[autoMode],rateName[practiceSpeed],onOff(autoPower),onOff(flipFrets),views[soloView],customStage?L"Custom BMP":L"Original",onOff(streakHUD)};
 int ids[]={28,29,30,31,38,32,33,39,40};
 for(int i=0;i<9;i++)field(dc,i<5&&running?0:ids[i],232+439*(i/5),128+62*(i%5),425,names[i],opts[i],*modValue[ids[i]-27]!=0);
 field(dc,110,671,376,425,L"Hit window  /  F9",hitGuide==1?L"Glow":hitGuide==2?L"Outline":L"Off",hitGuide!=0);
 button(dc,63,232,454,208,45,L"Choose stage BMP",0);
 label(dc,456,454,397,45,plainFile(stagePath)?baseName(stagePath):L"Use a portrait BMP for the 3D stage.",0,SOFT,0);
 button(dc,running?0:64,869,454,227,45,L"Disable assists",0);
 label(dc,234,550,860,29,L"F9 cycles the estimated hit window. Press orange or Back for power.",0,SOFT,0);
}
static void audioPage(HDC dc){
 wchar_t t[160],u[48],d[256];
 heading(dc,L"Audio",L"Try Safe if sound breaks up. Test stereo plays a short tone on the left, then the right.");
 const wchar_t *buffers[]={L"Balanced 40 ms",L"Low 20 ms",L"Safe 75 ms"};
 const wchar_t *levels[]={L"Muted",L"25%",L"50%",L"75%",L"100%"};
 swprintf(u,48,L"%d%%",master);
 field(dc,65,232,128,425,L"Master volume",u,0);
 field(dc,66,671,128,425,L"Game buffer",buffers[bufferMode],0);
 field(dc,35,232,190,425,L"Guitar",levels[volume[0]],0);
 field(dc,36,232,252,425,L"Backing track",levels[volume[1]],0);
 field(dc,37,232,314,425,L"Other sounds",levels[volume[2]],0);
 if(delayIndex>15)swprintf(t,160,L"Video +%d ms",(int)((delayIndex-15)*tickMs*100/speedPercent[practiceSpeed]+.5));
 else swprintf(t,160,L"Audio +%d ms",delayIndex*10);
 field(dc,34,671,190,425,L"Game calibration",t,delayIndex!=0);
 button(dc,69,671,321,201,42,L"Test stereo",2);button(dc,76,884,321,212,42,L"Reset audio",0);
 rectFill(dc,232,396,864,111,PANEL);toWide(d,256,dxDevice());
 label(dc,251,409,606,28,d,1,WHITEISH,0);
 button(dc,106,869,412,208,53,L"Tap to calibrate",2);
 swprintf(t,160,L"48 kHz stereo     /     Buffer underruns this session   %u",soundGaps+(soundOnline?dxUnderruns():0));
 label(dc,251,449,820,35,t,7,SOFT,0);
 label(dc,233,526,855,26,L"Click a level to cycle it. Right-click to go back. The three stem controls affect the original game.",0,SOFT,0);
}
static void guitarPage(HDC dc){
 wchar_t t[200];
 heading(dc,L"Guitar",L"Connect a controller and press a fret. Select the device that lights up below.");
 button(dc,10,232,128,658,49,current()?current()->label:L"Keyboard only",0);
 button(dc,11,903,128,193,49,L"Next device",0);
 const wchar_t *names[]={L"Green",L"Red",L"Yellow",L"Blue",L"Orange",L"Up",L"Down"};
 for(int i=0;i<7;i++){
  int x=233+124*i,on=!!(app.guitar.held&ACT(i));
  COLORREF col=i<5?fretColor[i]:WHITEISH;
  rectFill(dc,x,198,117,58,on?col:PANEL);rectFill(dc,x,253,117,3,col);
  label(dc,x,198,117,55,names[i],1,on?INK:WHITEISH,1);
 }
 int value=current()?expression(&app.profile,app.raw):0;
 if(app.learning&&app.lesson.step==9&&app.lesson.axis>=0)value=expression(&app.lesson.map,app.raw);
 swprintf(t,200,L"Whammy   %d%%",value);
 label(dc,233,269,180,44,t,1,WHITEISH,0);bar(dc,414,287,682,9,value,REDDX);
 if(app.learning&&app.lesson.step<ACTIONS){
  if(app.lesson.release)wcscpy(t,L"Release the control to continue.");
  else if(app.lesson.step==9)wcscpy(t,L"Press the whammy bar all the way, then release.");
  else swprintf(t,200,L"%lsPress %ls",app.lesson.duplicate?L"Already used.  ":L"",helpKey[sequence[app.lesson.step]]);
  label(dc,233,333,855,46,t,8,GOLD,0);
  button(dc,15,232,394,311,46,L"Cancel mapping",0);
  if(app.lesson.step>=6&&!app.lesson.backOnly)button(dc,16,561,394,338,46,L"Skip optional control",0);
 }else{
  label(dc,232,327,855,42,L"Release all controls before mapping. Leave the whammy bar at rest.",1,WHITEISH,0);
  button(dc,12,232,389,273,46,L"Map guitar",2);
  button(dc,13,518,389,288,46,L"Calibrate whammy",0);
  button(dc,14,819,389,277,46,L"Reset mapping",0);
  button(dc,78,232,452,273,46,L"Bind Back / Select",0);
  int power=!!(app.guitar.held&ACT(GO_BACK));
  label(dc,518,452,578,46,power?L"Star Power   /   Back detected":L"Press Back or Select to test Star Power.",1,power?GOLD:WHITEISH,0);
 }
}
static void discordPage(HDC dc){
 heading(dc,L"Discord",L"Show On Tour DX on your Discord profile while the desktop app is running.");
 const wchar_t*status=!discordOn?L"Sharing is off":!validID(discordID)?L"Missing application ID":
  acceptedDX?L"Discord accepted your status":rejectedDX?L"Discord declined the update. Retrying…":
  pipeDX==INVALID_HANDLE_VALUE?L"Waiting for Discord desktop…":L"Connecting to Discord…";
 rectFill(dc,232,130,864,108,PANEL);
 label(dc,254,144,520,26,L"RICH PRESENCE",7,SOFT,0);
 label(dc,254,175,600,45,status,8,acceptedDX?MINT:WHITEISH,0);
 button(dc,discordOn?108:0,874,161,198,46,L"Reconnect",0);
 button(dc,24,232,264,425,51,discordOn?L"Share game activity   /   On":L"Share game activity   /   Off",discordOn?2:0);
 button(dc,discordOn?25:0,671,264,425,51,shareTitle?L"Show song titles   /   On":L"Show song titles   /   Off",shareTitle&&discordOn?2:0);
 label(dc,232,349,860,32,L"By default, friends can see when you use the launcher, browse menus or play a song.",0,WHITEISH,0);
 label(dc,232,385,860,32,L"Song titles are optional. Your saves, scores and file paths stay on your PC.",0,SOFT,0);
 label(dc,232,433,860,32,L"If friends cannot see your status, check Activity Privacy in Discord settings.",0,SOFT,0);
 label(dc,232,470,860,32,L"Changes preview immediately. Save settings or launch the game to keep them.",0,SOFT,0);
}
static void keyboardPage(HDC dc){
 heading(dc,L"Keyboard",L"Select an action and press its new key. Assigning a key twice swaps the two controls.");
 for(int i=0;i<10;i++){
  wchar_t t[48];keyName(keyboard[i],t);
  field(dc,80+i,232+i/5*439,128+i%5*62,425,helpKey[i],i==keyCapture?L"Press a key":t,i==keyCapture);
 }
 button(dc,77,232,457,225,44,L"Reset keyboard",0);
 label(dc,232,522,855,25,L"Esc cancels. Tab and F1–F12 are reserved.",0,SOFT,0);
 label(dc,232,552,855,25,L"Original game shortcuts    F1 Video    F3 Guitar    F6 Mods    F7 Records    F8 Audio    F11 Fullscreen",0,SOFT,0);
}
static void profilePage(HDC dc){
 heading(dc,L"Profiles",L"Three local players. Each has separate normal and Mods careers.");
 for(int i=0;i<3;i++){
  int x=232+i*293;wchar_t t[70];swprintf(t,70,L"Player %d",i+1);
  rectFill(dc,x,131,278,134,PANEL);
  label(dc,x+16,144,236,40,t,8,WHITEISH,0);
  button(dc,running?0:94+i,x+16,198,246,47,profile==i?L"Active":L"Select player",profile==i?2:0);
 }
 button(dc,97,232,288,278,48,L"Game records",0);
 button(dc,98,525,288,278,48,L"Open saves",0);
 button(dc,99,818,288,278,48,L"Back up saves",2);
 label(dc,233,360,855,30,L"SETTINGS PRESETS",7,SOFT,0);
 for(int j=0;j<3;j++){
  int x=232+293*j;wchar_t t[52];swprintf(t,52,L"Preset %d",j+1);
  rectFill(dc,x,397,278,119,PANEL);label(dc,x+14,404,244,40,t,1,WHITEISH,0);
  button(dc,100+j,x+14,456,119,43,L"Save",0);button(dc,running?0:103+j,x+144,456,119,43,L"Load",0);
 }
 label(dc,234,536,855,28,L"Presets store video, audio, mods and keys. They leave your player, scores and Discord settings alone.",0,SOFT,0);
}
static void meterPage(HDC dc){
 heading(dc,L"Tap calibration",L"Tap Space or strum with each pulse. Let the first two go by. Esc cancels.");
 wchar_t t[160];
 int ms=dxTime(),n=calibration.n;
 rectFill(dc,232,140,864,346,PANEL);
 label(dc,264,171,800,40,L"LISTEN TO THE PULSES",7,SOFT,1);
 swprintf(t,160,L"%d / 10",n);label(dc,264,225,800,100,t,6,WHITEISH,1);
 for(int k=0;k<10;k++)rectFill(dc,334+k*67,354,58,9,k<n?REDDX:EDGE_COL);
 label(dc,265,400,798,38,ms<800?L"Get ready…":L"Follow the sound at a steady pace.",1,WHITEISH,1);
 button(dc,107,491,518,346,51,L"Cancel",0);
}
static void paintConfig(HDC dc){
 tabCount=0;memset(hitbox,0,sizeof hitbox);SetBkMode(dc,TRANSPARENT);
 rectFill(dc,0,0,UIW,UIH,INK);
 sideBar(dc);
 if(calibration.active){meterPage(dc);return;}
 switch(configTab){
 case ONLINE_PAGE:onlinePage(dc);break;
 case HOME:homePage(dc);break;
 case VIDEO:videoPage(dc);break;
 case CONTROL:guitarPage(dc);break;
 case KEYS:keyboardPage(dc);break;
 case AUDIO:audioPage(dc);break;
 case MODS:modsPage(dc);break;
 case PRESENCE:discordPage(dc);break;
 case PROFILE:profilePage(dc);break;
 }
 rectFill(dc,232,609,864,1,EDGE_COL);
 const wchar_t*text=running?L"Apply and resume":readyRom?L"Launch game":L"Choose game";
 if(!running&&net.api&&(!net.ready||net.error))button(dc,0,827,625,269,49,net.error?L"Connection failed":L"Waiting for player",0);
 else{button(dc,18,827,625,269,49,text,1);playArrow(dc,846,640,INK);}
 if(!running)button(dc,47,642,625,169,49,L"Save settings",0);
 if(app.note&&GetTickCount64()<app.noteEnd)label(dc,232,621,running?580:400,56,app.note,0,GOLD,0);
 else label(dc,232,623,running?580:400,50,running?L"Esc   Cancel changes and return":L"Tab   Move     /     Enter   Select     /     Esc   Exit",0,SOFT,0);
}
