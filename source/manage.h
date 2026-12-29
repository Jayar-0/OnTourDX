/* Keep backups separate from the rotating .bak used during game saves. */
static void backupSaves(void){
 wchar_t root[PATH_LEN],dest[PATH_LEN],sub[PATH_LEN],a[PATH_LEN],b[PATH_LEN],key[64];
 SYSTEMTIME st;GetLocalTime(&st);
 int copied=0,failed=0;
 swprintf(key,64,L"%04d-%02d-%02d_%02d-%02d-%02d-%03d",st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,st.wMilliseconds);
 if(!makesPath(root,dataDir,L"Backups")||(!CreateDirectoryW(root,NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)||
    !makesPath(dest,root,key)||!CreateDirectoryW(dest,NULL)||!makesPath(sub,dataDir,L"Saves")){
  note(L"Cannot create backup folder.");return;
 }
 if(running){
  flushSave();
  if(saveDirty){
   RemoveDirectoryW(dest);
   MessageBoxW(config,L"Backup paused. The latest progress could not be saved. Check free space and folder access, then try again.",L"On Tour DX",MB_OK|MB_ICONWARNING);
   return;
  }
 }
 const wchar_t*ext[]={L"sav",L"bak",L"sav.plays"};
 for(int slot=1;slot<=3;slot++)for(int mod=0;mod<2;mod++)for(int j=0;j<3;j++){
  swprintf(key,64,L"YGHE-%d%ls.%ls",slot,mod?L"-mods":L"",ext[j]);
  if(!makesPath(a,sub,key)||!plainFile(a))continue;
  if(makesPath(b,dest,key)&&CopyFileW(a,b,TRUE))copied++;else failed++;
 }
 if(!copied&&!failed){RemoveDirectoryW(dest);note(L"No saves yet. Finish a song first.");return;}
 wchar_t message[180];swprintf(message,180,L"Backed up %d file(s). %d failed.\nOpen the backup folder?",copied,failed);
 if(MessageBoxW(config,message,L"Save backup",MB_YESNO|(failed?MB_ICONWARNING:MB_ICONINFORMATION))==IDYES)openDir(dest);
}
static void preset(int slot,int write){
 int*list[50];int capsV[50],n=0;
 for(int i=0;i<12;i++){
  list[n]=values[i];capsV[n++]=((int[]){1,6,1,1,1,1,4,2,5,1,7,3})[i];
 }
 for(int i=1;i<14;i++){list[n]=modValue[i];capsV[n++]=modCount[i]-1;}
 for(int i=0;i<6;i++){list[n]=v1Opt[i];capsV[n++]=v1Max[i];}
 for(int i=0;i<10;i++){list[n]=&keyboard[i];capsV[n++]=254;}
 int tmp[50];wchar_t k[24],data[512];
 swprintf(k,24,L"Preset%d",slot+1);
 DWORD exists=GetPrivateProfileStringW(L"Presets",k,L"",data,512,prefs);
 if(write){
  if(exists&&MessageBoxW(config,L"Replace this settings preset?",L"On Tour DX",MB_OKCANCEL)!=IDOK)return;
  int len=0;
  for(int i=0;i<n;i++)len+=swprintf(data+len,512-len,L"%d,",*list[i]);
  note(WritePrivateProfileStringW(L"Presets",k,data,prefs)?L"Preset saved.":L"Could not save preset.");
  return;
 }
 if(!exists){note(L"Save this preset first.");return;}
 wchar_t *p=data;
 for(int i=0;i<n;i++){
  wchar_t *end;
  long v=wcstol(p,&end,10);
  if(end==p||*end!=','||v<0||v>capsV[i]||(i==1&&!v))goto bad;
  if(i>=n-10){
   if(reservedKey((int)v))goto bad;
   for(int j=n-10;j<i;j++)if(tmp[j]==v)goto bad;
  }
  tmp[i]=(int)v;p=end+1;
 }
 if(*p)goto bad;
 for(int i=0;i<n;i++)*list[i]=tmp[i];
 note(L"Preset loaded.");return;
bad:
 note(L"This preset is invalid. No changes made.");
}
