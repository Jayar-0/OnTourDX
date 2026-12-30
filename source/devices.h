/* Windows controller adapters. XInput for legacy guitar mode. WinMM for
   Windows joysticks, including button/hat and axis-based USB adapters. */
#ifndef TEST_INPUT_ADAPTERS
#include <mmsystem.h>
#include <xinput.h>
#endif
#include <wchar.h>
enum { X_SLOTS=4,MAX_DEVICES=X_SLOTS+16 };
typedef struct {
 int slot,subtype,preferred;
 U key;
 wchar_t label[140];
 JOYCAPSW caps;
} Device;
typedef struct {
 Device devices[MAX_DEVICES];
 int count,index,locked,custom,learning,focused,booted,hover;
 U keys,flash;
 Guitar guitar;
 Bindings profile;
 Lesson lesson;
 RawPad raw;
 const wchar_t *note;
 ULONGLONG noteEnd,pulseEnd,scanAt,drawAt;
} Interface;
static Interface app;
static Device *current(void){
 return app.index>=0&&app.index<app.count?&app.devices[app.index]:NULL;
}
static void note(const wchar_t *msg){
 app.note=msg;app.noteEnd=GetTickCount64()+3600;
}
static int guitarType(int n){return n==6||n==7||n==11;}
static int normAxis(DWORD v,UINT low,UINT high){
 if(high<=low)return 0;
 if(v<=low)return -32768;
 if(v>=high)return 32767;
 return (int)(((uint64_t)(v-low)*65535)/(high-low))-32768;
}
static RawPad xboxInput(const XINPUT_GAMEPAD *gp){
 RawPad p={gp->wButtons,{gp->sThumbLX,gp->sThumbLY,gp->sThumbRX,gp->sThumbRY,
                gp->bLeftTrigger*257-32768,gp->bRightTrigger*257-32768}};
 return p;
}
static RawPad usbInput(const JOYINFOEX *j,const JOYCAPSW *c){
 RawPad p={j->dwButtons,{0}};
 if((c->wCaps&JOYCAPS_HASPOV)&&j->dwPOV<36000){
  U octant=((j->dwPOV+2250)/4500)&7;
  p.buttons|=PHYSICAL(32+octant/2);
  if(octant&1)p.buttons|=PHYSICAL(32+((octant/2+1)&3));
 }
 p.axis[0]=normAxis(j->dwXpos,c->wXmin,c->wXmax);
 p.axis[1]=normAxis(j->dwYpos,c->wYmin,c->wYmax);
 if(c->wCaps&JOYCAPS_HASZ)p.axis[2]=normAxis(j->dwZpos,c->wZmin,c->wZmax);
 if(c->wCaps&JOYCAPS_HASR)p.axis[3]=normAxis(j->dwRpos,c->wRmin,c->wRmax);
 if(c->wCaps&JOYCAPS_HASU)p.axis[4]=normAxis(j->dwUpos,c->wUmin,c->wUmax);
 if(c->wCaps&JOYCAPS_HASV)p.axis[5]=normAxis(j->dwVpos,c->wVmin,c->wVmax);
 return p;
}
static int readPad(const Device *d,RawPad *out){
 *out=(RawPad){0};
 if(!d)return 0;
 if(d->slot<X_SLOTS){
  XINPUT_STATE state={0};
  if(XInputGetState(d->slot,&state)!=ERROR_SUCCESS)return 0;
  *out=xboxInput(&state.Gamepad);
 }else{
  JOYINFOEX j={0};j.dwSize=sizeof j;j.dwFlags=JOY_RETURNALL|JOY_RETURNPOVCTS;
  if(joyGetPosEx(d->slot-X_SLOTS,&j)!=JOYERR_NOERROR)return 0;
  *out=usbInput(&j,&d->caps);
 }
 return 1;
}
static int profilePath(const Device *d,wchar_t *path,int create){
 wchar_t dir[600];
 DWORD n=playerRoot(dir,540);
 if(!d||!n||n>=540)return 0;
 wcscat(dir,L"\\OnTourPC");
 if(create&&!CreateDirectoryW(dir,NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return 0;
 return swprintf(path,640,L"%ls\\guitar-%ls-%08X.bin",dir,d->slot<X_SLOTS?L"xi":L"usb",d->key)>0;
}
static int readProfile(const Device *d,Bindings *b){
 wchar_t path[660];
 if(!profilePath(d,path,0))return 0;
 FILE *f=_wfopen(path,L"rb");
 if(!f)return 0;
 Bindings incoming={0};
 int ok=fread(&incoming,1,sizeof incoming,f)==sizeof incoming&&fgetc(f)==EOF&&validBindings(&incoming);
 fclose(f);
 if(ok)*b=incoming;
 return ok;
}
static int writeProfile(const Device *d,const Bindings *b){
 wchar_t path[660],tmp[680];
 if(!profilePath(d,path,1))return 0;
 if(!b)return DeleteFileW(path)||GetLastError()==ERROR_FILE_NOT_FOUND;
 if(!validBindings(b))return 0;
 if(swprintf(tmp,680,L"%ls.%lu.tmp",path,(unsigned long)GetCurrentProcessId())<0)return 0;
 FILE *f=_wfopen(tmp,L"wb");
 if(!f)return 0;
 int ok=fwrite(b,1,sizeof *b,f)==sizeof *b;
 if(fclose(f)!=0)ok=0;
 if(ok&&MoveFileExW(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return 1;
 DeleteFileW(tmp);return 0;
}
static void neutral(void){
 app.keys=0;app.flash=0;app.pulseEnd=0;
 clearHeld(&app.guitar);
}
static void selectPad(int index){
 app.index=index;
 Device *d=current();
 app.learning=0;
 neutral();
 app.raw=(RawPad){0};
 app.profile=defaults(d&&d->slot<X_SLOTS);
 app.custom=readProfile(d,&app.profile);
 if(d)readPad(d,&app.raw);
 if(d&&!app.custom&&d->slot<X_SLOTS)detectRest(&app.profile,app.raw.axis[2]);
}
static void findPads(void){
 int old=current()?current()->slot:-1,oldIndex=app.index,oldCount=app.count;
 U oldKey=current()?current()->key:0;
 int same=-1,best=-1;
 UINT num=joyGetNumDevs();
 if(num>16)num=16;
 app.count=0;
 for(int i=0;i<X_SLOTS+(int)num;i++){
  Device dev={0};dev.slot=i;
  if(i<X_SLOTS){
   XINPUT_CAPABILITIES caps={0};
   if(XInputGetCapabilities(i,0,&caps)!=ERROR_SUCCESS)continue;
   dev.subtype=caps.SubType;
   dev.preferred=guitarType(dev.subtype);
   dev.key=((U)dev.subtype<<8)|(U)i;
   swprintf(dev.label,140,L"XInput %ls %d",dev.preferred?L"guitar":L"controller",i+1);
  }else{
   int n=i-X_SLOTS;
   JOYCAPSW *c=&dev.caps;
   if(joyGetDevCapsW(n,c,sizeof *c)!=JOYERR_NOERROR)continue;
   c->szPname[MAXPNAMELEN-1]=0;
   dev.key=checksum((const unsigned char *)c->szPname,(U)wcslen(c->szPname)*sizeof(wchar_t))^((U)c->wMid<<16)^c->wPid;
   swprintf(dev.label,140,L"USB %d   /   %ls",n+1,c->szPname[0]?c->szPname:L"Windows joystick");
  }
  RawPad probe;
  if(!readPad(&dev,&probe))continue;
  if(dev.slot==old&&dev.key==oldKey)same=app.count;
  if(best<0||dev.preferred>app.devices[best].preferred)best=app.count;
  app.devices[app.count++]=dev;
 }
 if(same<0)app.locked=0;
 if(same>=0&&(app.locked||app.learning||app.devices[same].preferred>=app.devices[best].preferred)){
  app.index=same;
 }else if(best>=0||old>=0){
  int mapping=app.learning;
  selectPad(best);
  if(mapping)note(L"Guitar disconnected. Mapping canceled.");
  else if(old>=0&&same<0)note(current()?L"Controller changed. Check the selected device.":L"Controller unplugged. Keyboard is still available.");
  else if(current())note(L"Controller detected. Try the green fret and strum bar.");
 }else app.index=-1;
 if(oldCount!=app.count||oldIndex!=app.index)app.drawAt=0;
}
static void finishLesson(void){
 if(!app.learning||app.lesson.step!=ACTIONS)return;
 app.learning=0;
 neutral();
 if(validBindings(&app.lesson.map)){
  app.profile=app.lesson.map;app.custom=1;
  note(writeProfile(current(),&app.profile)?L"Mapping saved. Play a chord and strum to check it.":L"Mapping works for this session. Windows could not save it.");
 }else note(L"Mapping incomplete. Previous controls kept.");
}
static void pollDevice(ULONGLONG now){
 if(!app.focused)return;
 /* Keep device enumeration off the song path. */
 if(now>=app.scanAt&&(!wndPlaying||!playing()||!current())){
  findPads();
  app.scanAt=now+1300;
 }
 if(current()&&!readPad(current(),&app.raw)){
  selectPad(-1);app.locked=0;app.scanAt=now+160;
  note(L"Controller disconnected. Keyboard still works.");
 }
 if(app.learning){
  learn(&app.lesson,app.raw);finishLesson();return;
 }
 U active=app.keys;int bar=0;
 if(current()){
  active|=actions(&app.profile,app.raw);
  bar=expression(&app.profile,app.raw);
 }
 if(app.keys&ACT(WHAMMY))bar=100;
 U prev=app.guitar.strokes;
 if(wndPlaying)active=assistedControls(active);
 playSample(&app.guitar,active,bar);
 if(app.guitar.strokes!=prev){
  app.flash=ACT(app.guitar.lastPick);
  app.pulseEnd=now+105;app.drawAt=0;
 }else if(now>=app.pulseEnd)app.flash=0;
}
