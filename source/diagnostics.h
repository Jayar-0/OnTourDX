/* Only the outer launcher creates and rotates the local log. No game paths,
   account details, controller identifiers, network addresses or dumps. */
#include <stdarg.h>
static HANDLE sessionLog=INVALID_HANDLE_VALUE;
static ULONGLONG sessionStart;
static void sessionNote(const char *fmt,...){
 if(sessionLog==INVALID_HANDLE_VALUE)return;
 char msg[512],line[640];DWORD wrote;
 va_list ap;va_start(ap,fmt);
 int len=vsnprintf(msg,sizeof msg,fmt,ap);va_end(ap);
 if(len<0)return;
 int n=snprintf(line,sizeof line,"+%llums frame=%u %s\r\n",
                (unsigned long long)(GetTickCount64()-sessionStart),frames,msg);
 if(n>0&&n<(int)sizeof line)WriteFile(sessionLog,line,(DWORD)n,&wrote,NULL);
}
static void sessionOpen(void){
 wchar_t folder[640];
 DWORD n=playerRoot(folder,560);
 if(!n||n>=560)return;
 wcscat(folder,GetEnvironmentVariableW(L"RECOMPLAUNCHER_DATA",NULL,0)?L"\\logs\\runtime.log":L"\\OnTourPC\\Logs\\runtime.log");
 sessionLog=CreateFileW(folder,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                        NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
 sessionStart=GetTickCount64();
 sessionNote("runtime started");
}
