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
static const wchar_t caption[]=L"On Tour DX   /   1.0.0";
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
  text(d,title,28,19,L"On Tour DX",white);
  text(d,normal,408,32,L"v1.0.0",orange);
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
 wc.hCursor=LoadCursorW(NULL,IDC_ARROW);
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
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE prev,PWSTR tail,int show){
 SetProcessDPIAware();
 int force=!!(GetAsyncKeyState(VK_SHIFT)&0x8000);
 DWORD n=GetModuleFileNameW(NULL,home,N);
 if(!n||n>=N||!wcsrchr(home,L'\\'))return fail(L"Move the extracted folder to a shorter path.");
 *wcsrchr(home,L'\\')=0;
 if(!path(python,home,L"runtime\\python.exe")||!path(script,home,L"kit\\prepare.py")||!exists(python)||!exists(script))
  return fail(L"Extract the entire ZIP first. Keep runtime, kit and packages beside OnTourDX.exe.");
 wchar_t local[N];
 if(FAILED(SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA,NULL,0,local))||!path(cache,local,L"OnTourPC\\LocalBuild"))
  return fail(L"Cannot find your local app data folder.");
 int result=SHCreateDirectoryExW(NULL,cache,NULL);
 if(result!=ERROR_SUCCESS&&result!=ERROR_ALREADY_EXISTS)return fail(L"Cannot create the local build folder.");
 path(last,cache,L"game-path.dat");path(game,cache,L"OnTourDX.exe");
 HANDLE lock=CreateMutexW(NULL,TRUE,L"Local\\OnTourDXSetup100");
 if(!lock||GetLastError()==ERROR_ALREADY_EXISTS)return fail(L"Another On Tour DX setup is already open.");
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
 STARTUPINFOW si={0};si.cb=sizeof(si);PROCESS_INFORMATION pi={0};
 StringCchPrintfW(cmd,4*N,L"\"%ls\" \"%ls\"",game,rom);
 if(!CreateProcessW(game,cmd,NULL,NULL,FALSE,0,NULL,home,&si,&pi))
  return fail(L"Cannot start the local game. Close it and hold Shift while reopening On Tour DX to rebuild.");
 CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return 0;
}
