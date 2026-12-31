#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdio.h>
#include <wchar.h>
#include <strsafe.h>
#define N 4096
static wchar_t home[N],cache[N],last[N],rom[N],python[N],script[N],game[N],cmd[4*N];
static HANDLE reader,worker,job;
static DWORD progress;
static int cancelled;
static HFONT title,normal;
static const wchar_t caption[]=L"On Tour DX   /   1.4.2";
static int fail(const wchar_t *s){MessageBoxW(NULL,s,caption,MB_ICONERROR);return 1;}
static int path(wchar_t *out,const wchar_t *dir,const wchar_t *leaf){
 return SUCCEEDED(StringCchPrintfW(out,N,L"%ls\\%ls",dir,leaf));
}
static int buildError(int code){
 wchar_t log[N],detail[650]={0},message[1200];
 path(log,cache,L"build.log");
 FILE *f=_wfopen(log,L"rb");
 if(f&&code==5){
  char tail[2049]={0};
  fseek(f,0,SEEK_END);long size=ftell(f);
  fseek(f,size>2048?size-2048:0,SEEK_SET);
  size_t n=fread(tail,1,2048,f);
  while(n&&(tail[n-1]=='\r'||tail[n-1]=='\n'))tail[--n]=0;
  char *line=strrchr(tail,'\n');line=line?line+1:tail;
  if(strlen(line)>600)line[600]=0;
  MultiByteToWideChar(CP_UTF8,0,line,-1,detail,650);
 }
 if(f)fclose(f);
 StringCchPrintfW(message,1200,L"Setup stopped at %lu%% (exit %d).\n\n%ls\n\nOpen the local build log?",
                  progress,code,detail[0]?detail:L"Close any older copy and make sure you extracted the complete ZIP.");
 if(MessageBoxW(NULL,message,caption,MB_YESNO|MB_ICONERROR)==IDYES)
  ShellExecuteW(NULL,L"open",log,NULL,NULL,SW_SHOWNORMAL);
 return 1;
}
static int exists(const wchar_t *p){
 DWORD a=GetFileAttributesW(p);
 return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_DIRECTORY);
}
static void text(HDC d,HFONT f,int x,int y,const wchar_t *s,COLORREF c){
 SelectObject(d,f);SetTextColor(d,c);TextOutW(d,x,y,s,(int)wcslen(s));
}
static void fill(HDC d,int x,int y,int w,int h,COLORREF col){
 RECT r={x,y,x+w,y+h};SetDCBrushColor(d,col);FillRect(d,&r,GetStockObject(DC_BRUSH));
}
static LRESULT CALLBACK window(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_TIMER){
  DWORD count=0,n=0;
  BYTE data[64];
  if(PeekNamedPipe(reader,NULL,0,NULL,&count,NULL)&&count&&
     ReadFile(reader,data,count>64?64:count,&n,NULL)&&n){
   for(DWORD i=0;i<n;i++)if(data[i]<=100&&data[i]>progress)progress=data[i];
   InvalidateRect(h,NULL,FALSE);
  }
  if(WaitForSingleObject(worker,0)==WAIT_OBJECT_0)DestroyWindow(h);
  return 0;
 }
 if(m==WM_PAINT){
  PAINTSTRUCT paint;HDC d=BeginPaint(h,&paint);
  SetBkMode(d,TRANSPARENT);fill(d,0,0,526,204,RGB(16,16,19));
  COLORREF white=RGB(248,246,243),orange=RGB(255,85,45);
  DrawIconEx(d,27,9,(HICON)GetClassLongPtrW(h,GCLP_HICON),56,56,0,NULL,DI_NORMAL);
  text(d,title,94,19,L"On Tour DX",white);
  text(d,normal,408,32,L"v1.4.2",orange);
  const wchar_t *s=progress<4?L"Checking your game file":progress<6?L"Preparing the compiler":progress<12?L"Preparing translation tools":
      progress<25?L"Preparing game startup":progress<49?L"Checking game and save routines":
      progress<63?L"Translating game code":progress<74?L"Assembling game code":progress<92?L"Building audio":
      progress<98?L"Linking the game":L"Opening the launcher";
  text(d,normal,30,81,s,white);
  wchar_t percent[12];StringCchPrintfW(percent,12,L"%lu%%",progress);
  text(d,normal,451,81,percent,white);
  fill(d,30,119,466,6,RGB(57,57,64));fill(d,30,119,466*progress/100,6,orange);
  text(d,normal,30,149,L"First setup can take several minutes. Keep this window open.",RGB(186,186,194));
  EndPaint(h,&paint);return 0;
 }
 if(m==WM_CLOSE){
  if(MessageBoxW(h,L"Stop setup? Your saves will stay in place.",caption,MB_YESNO|MB_DEFBUTTON2)==IDYES){
   cancelled=1;TerminateJobObject(job,1);
  }
  return 0;
 }
 if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
 return DefWindowProcW(h,m,w,l);
}
static int build(HINSTANCE inst,int force){
 SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};HANDLE writer;
 if(!CreatePipe(&reader,&writer,&sa,0)||!SetHandleInformation(reader,HANDLE_FLAG_INHERIT,0))return 1;
 HANDLE null=CreateFileW(L"NUL",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,NULL);
 if(null==INVALID_HANDLE_VALUE)return 1;
 STARTUPINFOW si={0};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;
 si.hStdInput=si.hStdError=null;si.hStdOutput=writer;
 PROCESS_INFORMATION pi={0};
 StringCchPrintfW(cmd,4*N,L"\"%ls\" -I -B -X utf8 \"%ls\" \"%ls\" \"%ls\"%ls",python,script,rom,cache,force?L" --rebuild":L"");
 job=CreateJobObjectW(NULL,NULL);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits={0};
 limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 if(!job||!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof(limits)))return 1;
 if(!CreateProcessW(python,cmd,NULL,NULL,TRUE,CREATE_NO_WINDOW|CREATE_SUSPENDED,NULL,home,&si,&pi))return 1;
 CloseHandle(writer);CloseHandle(null);worker=pi.hProcess;
 if(!AssignProcessToJobObject(job,worker)){TerminateProcess(worker,1);return 1;}
 WNDCLASSW wc={0};wc.hInstance=inst;wc.lpszClassName=L"OnTourDXLocalBuild";wc.lpfnWndProc=window;
 wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1));wc.hCursor=LoadCursorW(NULL,IDC_ARROW);
 if(!RegisterClassW(&wc))return 1;
 title=CreateFontW(-34,0,0,0,700,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
 normal=CreateFontW(-16,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
 DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
 RECT r={0,0,526,204};AdjustWindowRect(&r,style,FALSE);
 HWND h=CreateWindowW(wc.lpszClassName,caption,style,(GetSystemMetrics(SM_CXSCREEN)-526)/2,
  (GetSystemMetrics(SM_CYSCREEN)-204)/2,r.right-r.left,r.bottom-r.top,NULL,NULL,inst,NULL);
 if(!h||!SetTimer(h,1,125,NULL)||ResumeThread(pi.hThread)==(DWORD)-1)return 1;
 CloseHandle(pi.hThread);
 MSG msg;DWORD start=GetTickCount();int visible=0;
 while(GetMessageW(&msg,NULL,0,0)>0){
  TranslateMessage(&msg);DispatchMessageW(&msg);
  if(!visible&&GetTickCount()-start>450&&IsWindow(h)){ShowWindow(h,SW_SHOW);visible=1;}
 }
 DWORD status=1;GetExitCodeProcess(worker,&status);
 CloseHandle(job);CloseHandle(worker);CloseHandle(reader);
 DeleteObject(normal);DeleteObject(title);return (int)status;
}
/* RecompLauncher captures UTF-8 from the bundled builder. Never open a
   picker, progress window or error dialog during a background job. */
static int managed,preparing,direct,showMenu;
static wchar_t dataRoot[N];
static int setupError(int code,const char *message){
 DWORD written;
 WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),message,(DWORD)strlen(message),&written,NULL);
 return code;
}
static int runPreparation(void){
 STARTUPINFOW si={0};si.cb=sizeof(si);
 PROCESS_INFORMATION pi={0};
 if(FAILED(StringCchPrintfW(cmd,4*N,L"\"%ls\" -I -B -X utf8 \"%ls\" --prepare \"--game=%ls\"",python,script,rom)))
  return setupError(21,"The game path is too long.\n");
 SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};
 HANDLE sink=CreateFileW(L"NUL",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,NULL);
 if(sink==INVALID_HANDLE_VALUE)return setupError(21,"Cannot initialize setup input.\n");
 si.dwFlags=STARTF_USESTDHANDLES;
 si.hStdInput=sink;
 HANDLE self=GetCurrentProcess();
 if(!DuplicateHandle(self,GetStdHandle(STD_OUTPUT_HANDLE),self,&si.hStdOutput,0,TRUE,DUPLICATE_SAME_ACCESS))
  si.hStdOutput=sink;
 si.hStdError=si.hStdOutput;
 BOOL started=CreateProcessW(python,cmd,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,home,&si,&pi);
 if(si.hStdOutput!=sink)CloseHandle(si.hStdOutput);
 CloseHandle(sink);
 if(!started)
  return setupError(21,"Cannot start the bundled Python. Reinstall the full Windows ZIP.\n");
 CloseHandle(pi.hThread);
 DWORD status=21;
 WaitForSingleObject(pi.hProcess,INFINITE);GetExitCodeProcess(pi.hProcess,&status);
 CloseHandle(pi.hProcess);return (int)status;
}
/* Stay outside the game process so a native crash still leaves an exit code. */
#include <psapi.h>
static HANDLE report=INVALID_HANDLE_VALUE;
static ULONGLONG reportStart;
static void reportLine(const char *fmt,...){
 if(report==INVALID_HANDLE_VALUE)return;
 char detail[220],line[288];DWORD written;
 va_list ap;va_start(ap,fmt);
 int len=vsnprintf(detail,sizeof detail,fmt,ap);va_end(ap);
 if(len<0)return;
 int n=snprintf(line,sizeof line,"+%llums %s\r\n",(unsigned long long)(GetTickCount64()-reportStart),detail);
 if(n>0&&n<(int)sizeof line)WriteFile(report,line,(DWORD)n,&written,NULL);
}
static void openReport(const wchar_t *local){
 wchar_t dir[N],old[N],current[N];
 if(!path(dir,*dataRoot?dataRoot:local,*dataRoot?L"logs":L"OnTourPC\\Logs"))return;
 if(!CreateDirectoryW(dir,NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return;
 const wchar_t *names[]={L"runtime.log",L"runtime-1.log",L"runtime-2.log",L"runtime-3.log"};
 for(int i=3;i>=1;i--){
  if(!path(current,dir,names[i-1])||!path(old,dir,names[i]))return;
  if(!MoveFileExW(current,old,MOVEFILE_REPLACE_EXISTING)&&GetLastError()!=ERROR_FILE_NOT_FOUND)return;
 }
 report=CreateFileW(current,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                    NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
 reportStart=GetTickCount64();
 SYSTEMTIME utc;GetSystemTime(&utc);
 reportLine("On Tour DX 1.4.2 %04u-%02u-%02uT%02u:%02u:%02uZ managed=%d",
            utc.wYear,utc.wMonth,utc.wDay,utc.wHour,utc.wMinute,utc.wSecond,managed);
}
static DWORD watchGame(HANDLE process){
 while(WaitForSingleObject(process,30000)==WAIT_TIMEOUT){
  PROCESS_MEMORY_COUNTERS_EX mem={0};
  mem.cb=sizeof mem;
  if(GetProcessMemoryInfo(process,(PROCESS_MEMORY_COUNTERS*)&mem,sizeof mem))
   reportLine("private_MiB=%llu working_set_MiB=%llu peak_MiB=%llu",
     (unsigned long long)(mem.PrivateUsage>>20),(unsigned long long)(mem.WorkingSetSize>>20),
     (unsigned long long)(mem.PeakWorkingSetSize>>20));
 }
 DWORD code=1;
 if(GetExitCodeProcess(process,&code))reportLine("process exit=0x%08lX",code);
 else reportLine("cannot read exit code");
 if(report!=INVALID_HANDLE_VALUE)CloseHandle(report);
 CloseHandle(process);
 return code;
}
static int parseLaunch(void){
 int argc=0;LPWSTR *argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 if(!argv)return 0;
 int valid=1;
 for(int i=1;i<argc;i++){
  if(!wcscmp(argv[i],L"--prepare"))preparing=1;
  else if(!wcscmp(argv[i],L"--play"))direct=1;
  else if(!wcscmp(argv[i],L"--menu"))showMenu=1;
  else if(!wcsncmp(argv[i],L"--game=",7)){
   const wchar_t *file=argv[i]+7;
   DWORD n=*file?GetFullPathNameW(file,N,rom,NULL):0;
   if(!n||n>=N||wcschr(rom,L'"'))valid=0;
  }
 }
 LocalFree(argv);
 wchar_t flag[3];
 managed=GetEnvironmentVariableW(L"RECOMPLAUNCHER",flag,3)==1&&flag[0]=='1';
 DWORD n=GetEnvironmentVariableW(L"RECOMPLAUNCHER_DATA",dataRoot,N);
 if((managed||direct||preparing)&&!n)return 0;
 if(n>=500||(direct&&preparing))return 0;
 return valid;
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE prev,PWSTR tail,int show){
 SetProcessDPIAware();
 int force=!!(GetAsyncKeyState(VK_SHIFT)&0x8000);
 if(!parseLaunch())return setupError(21,"Check RECOMPLAUNCHER_DATA and use a shorter game path.\n");
 DWORD n=GetModuleFileNameW(NULL,home,N);
 if(!n||n>=N||!wcsrchr(home,L'\\'))return preparing?setupError(21,"Shorten the install path.\n"):fail(L"Move the extracted folder to a shorter path.");
 *wcsrchr(home,L'\\')=0;
 if(!path(python,home,L"runtime\\python.exe")||!path(script,home,L"kit\\prepare.py")||!exists(python)||!exists(script))
  return preparing?setupError(21,"Missing build tools. Reinstall the Windows ZIP.\n"):fail(L"Extract the entire ZIP first. Keep runtime, kit and packages beside OnTourDX.exe.");
 HANDLE lock=CreateMutexW(NULL,TRUE,L"Local\\OnTourDXSetup100");
 if(!lock||GetLastError()==ERROR_ALREADY_EXISTS)return preparing?setupError(22,"Close other copies of On Tour DX and try again.\n"):fail(L"Another On Tour DX setup is already open.");
 if(preparing)return runPreparation();
 wchar_t local[N];
 if(*dataRoot){
  if(!path(cache,dataRoot,L"cache\\LocalBuild"))return 21;
 }else if(FAILED(SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA,NULL,0,local))||!path(cache,local,L"OnTourPC\\LocalBuild"))
  return fail(L"Cannot find your local app data folder.");
 if(!path(last,cache,L"game-path.dat")||!path(game,cache,L"OnTourDX.exe"))return 21;
 if(direct){
  if(!path(rom,dataRoot,L"game\\YGHE.nds")||!exists(rom)||!exists(game))return 20;
 }else{
 int result=SHCreateDirectoryExW(NULL,cache,NULL);
 if(result!=ERROR_SUCCESS&&result!=ERROR_ALREADY_EXISTS)return fail(L"Cannot create the local build folder.");
 int argc;LPWSTR *argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 if(argv&&argc>1&&lstrcmpiW(argv[1],L"--rebuild")==0)force=1;
 else if(argv&&argc>1&&GetFullPathNameW(argv[1],N,rom,NULL)>=N)rom[0]=0;
 if(argv)LocalFree(argv);
 if(!force&&!*rom){
  FILE *f=_wfopen(last,L"rb");
  if(f){size_t nr=fread(rom,sizeof(wchar_t),N-1,f);rom[nr]=0;fclose(f);}
 }
 if(!*rom||wcschr(rom,L'"')||!exists(rom)){
  *rom=0;
  OPENFILENAMEW of={0};of.lStructSize=sizeof(of);of.lpstrFile=rom;of.nMaxFile=N;
  of.lpstrTitle=L"On Tour DX  /  Choose your original US game file (YGHE, 128 MiB)";
  of.lpstrFilter=L"Nintendo DS game (*.nds)\0*.nds\0\0";
  of.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
  if(!GetOpenFileNameW(&of))return CommDlgExtendedError()?fail(L"Cannot open the game file picker."):0;
 }
 int code=build(inst,force);
 if(cancelled)return 0;
 if(code==2){DeleteFileW(last);return fail(L"Choose an unmodified US Guitar Hero On Tour .nds (YGHE, 128 MiB). Extract it first, then reopen On Tour DX.");}
 if(code==3)return fail(L"Free at least 2 GB on your Windows drive and try again.");
 if(code==4)return fail(L"A build tool is missing or damaged. Extract the complete ZIP again.");
 if(code||!exists(game))return buildError(code);
 FILE *f=_wfopen(last,L"wb");if(f){fwrite(rom,sizeof(wchar_t),wcslen(rom),f);fclose(f);}
 }
 STARTUPINFOW si={0};si.cb=sizeof(si);PROCESS_INFORMATION pi={0};
 StringCchPrintfW(cmd,4*N,L"\"%ls\" \"%ls\"%ls",game,rom,direct&&!showMenu?L" --play":L"");
 openReport(local);
 if(!CreateProcessW(game,cmd,NULL,NULL,FALSE,0,NULL,home,&si,&pi)){
  reportLine("launch failed, Windows error %lu",GetLastError());
  return fail(L"Cannot start the local game. Close it and hold Shift while reopening On Tour DX to rebuild.");
 }
 CloseHandle(pi.hThread);
 DWORD resultCode=watchGame(pi.hProcess);
 if(resultCode==71&&!managed){
  if(!path(script,home,L"kit\\update.py")||!exists(script))return fail(L"Missing updater. Extract the full setup ZIP again.");
  StringCchPrintfW(cmd,4*N,L"\"%ls\" -I -B -X utf8 \"%ls\"",python,script);
  if(!CreateProcessW(python,cmd,NULL,NULL,FALSE,CREATE_NEW_CONSOLE,NULL,home,&si,&pi))
   return fail(L"Could not start the updater.");
  CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
  return 0;
 }
 return direct?(int)resultCode:0;
}
