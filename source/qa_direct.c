/* Launch two processes with "host" and "join". Third argument sets a test code. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <wchar.h>
#define pause_ms(n) Sleep(n)
#else
#include <unistd.h>
#define pause_ms(n) usleep((n)*1000)
#endif
typedef uint32_t U;
typedef unsigned char B;
#include "direct.h"
int main(int argc,char**argv){
 if(argc<2)return 2;
 int role=strcmp(argv[1],"host")?2:1;
 if(!netStart(role,"127.0.0.1",argc>2?argv[2]:"test-only")){
#ifdef _WIN32
  fprintf(stderr,"winerr %lu\n",GetLastError());
#endif
  return 3;
 }
 int tx=0,rx=0;
 for(int i=0;i<5000&&!net.error;i++){
  B buf[520]={0};int n=netGet(buf);
  if(net.ready&&tx<100){
   B packet[512];memset(packet,tx+role,sizeof packet);netPut(30,packet,512);tx++;
  }
  if(n){
   if(n!=516||buf[3]!=30)return 4;
   for(int j=4;j<n;j++)if(buf[j]!=rx+3-role)return 5;
   if(++rx==100){pause_ms(100);break;}
  }
  pause_ms(2);
 }
 printf("role %d ready %u sent %d received %d error %u\n",role,net.ready,tx,rx,net.error);
 int result=rx==100&&tx==100?0:6;netStop();return result;
}
