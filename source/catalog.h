#define PATH_LEN 4096
static wchar_t baseDir[PATH_LEN],dataDir[PATH_LEN],stagePath[PATH_LEN];
static wchar_t romStatus[96],keyFile[PATH_LEN];
static int readyRom;
static int makesPath(wchar_t*out,const wchar_t*parent,const wchar_t*leaf){
 if(!*parent||wcslen(parent)+wcslen(leaf)+2>=PATH_LEN){*out=0;return 0;}
 swprintf(out,PATH_LEN,L"%ls\\%ls",parent,leaf);return 1;
}
static int plainFile(const wchar_t*p){
 if(!p||!*p)return 0;
 DWORD a=GetFileAttributesW(p);
 return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_DIRECTORY);
}
static void toWide(wchar_t*out,int n,const char*src){
 if(!MultiByteToWideChar(CP_UTF8,0,src,-1,out,n))
  if(!MultiByteToWideChar(CP_ACP,0,src,-1,out,n))out[0]=0;
}
static const wchar_t *baseName(const wchar_t*p){
 const wchar_t*tail=wcsrchr(p,L'\\');return tail?tail+1:p;
}
static void directories(void){
 DWORD n=GetModuleFileNameW(NULL,baseDir,PATH_LEN);
 wchar_t *p=n&&n<PATH_LEN?wcsrchr(baseDir,L'\\'):NULL;
 if(p)*p=0;else baseDir[0]=0;
 wchar_t dir[PATH_LEN]={0};
 n=GetEnvironmentVariableW(L"LOCALAPPDATA",dir,PATH_LEN);
 if(n&&n<PATH_LEN&&makesPath(dataDir,dir,L"OnTourPC")){
  CreateDirectoryW(dataDir,NULL);makesPath(keyFile,dataDir,L"paths-v1.dat");
 }
 makesPath(stagePath,baseDir,L"stage.bmp");
}
static void paths(int save){
 if(!keyFile[0])return;
 FILE*f=_wfopen(keyFile,save?L"wb":L"rb");if(!f)return;
 wchar_t unused[1]={0}; wchar_t*names[]={gameFile,unused,stagePath};
 for(int i=0;i<3;i++){
  wchar_t buf[PATH_LEN]={0};unsigned n=0;
  if(save){
   n=(unsigned)wcslen(names[i]);if(n>=PATH_LEN)n=0;
   fwrite(&n,4,1,f);fwrite(names[i],2,n,f);
  }else{
   if(fread(&n,4,1,f)!=1||n>=PATH_LEN||fread(buf,2,n,f)!=n)break;
   if(i!=1&&(i==2||!*names[i])&&plainFile(buf))wcscpy(names[i],buf);
  }
 }
 fclose(f);
}
static void inspectRom(void){
 readyRom=0;
 if(!gameFile[0]){wcscpy(romStatus,L"Choose your US YGHE game file");return;}
 FILE*f=_wfopen(gameFile,L"rb");
 unsigned char block[352];
 if(f){
  readyRom=fread(block,1,sizeof block,f)==sizeof block&&checksum(block,sizeof block)==0x6c32927au&&
   !fseek(f,0,SEEK_END)&&ftell(f)==134217728L;
  fclose(f);
 }
 wcscpy(romStatus,readyRom?L"US / YGHE    •    128 MiB":L"Unsupported game file or size");
}
static void findRom(void){
 if(!gameFile[0]){
  wchar_t search[PATH_LEN];
  if(makesPath(search,baseDir,L"*.nds")){
   WIN32_FIND_DATAW item;HANDLE h=FindFirstFileW(search,&item);
   if(h!=INVALID_HANDLE_VALUE){
    int count=0;
    do{
     if(item.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)continue;
     if(++count>1){gameFile[0]=0;break;}
     makesPath(gameFile,baseDir,item.cFileName);
    }while(FindNextFileW(h,&item));FindClose(h);
   }
  }
 }
 inspectRom();
}
static int pickLocal(wchar_t*path,const wchar_t*title,const wchar_t*filter){
 wchar_t file[PATH_LEN]={0};OPENFILENAMEW d={0};
 d.lStructSize=sizeof d;d.hwndOwner=config;d.lpstrFile=file;d.nMaxFile=PATH_LEN;
 d.lpstrTitle=title;d.lpstrFilter=filter;
 d.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT|OFN_PATHMUSTEXIST;
 if(!GetOpenFileNameW(&d))return 0;
 wcscpy(path,file);return 1;
}
static void openDir(const wchar_t*dir){
 if(!*dir||((GetFileAttributesW(dir)==INVALID_FILE_ATTRIBUTES)&&!CreateDirectoryW(dir,NULL))||
    !(GetFileAttributesW(dir)&FILE_ATTRIBUTE_DIRECTORY)||
    (INT_PTR)ShellExecuteW(config,L"open",dir,NULL,NULL,SW_SHOWNORMAL)<=32)
   MessageBoxW(config,L"Unable to open the folder. Check its permissions.",L"On Tour DX",MB_OK|MB_ICONWARNING);
}
static void openSaves(void){
 wchar_t path[PATH_LEN];if(makesPath(path,dataDir,L"Saves"))openDir(path);
}
