#include <assert.h>
#include <stdio.h>
#include "calibration.h"
int main(void){
 Taps t={0};
 assert(!captureTap(&t,500));
 assert(captureTap(&t,1031)&&!captureTap(&t,1036));
 assert(captureTap(&t,1541)&&captureTap(&t,2199)&&captureTap(&t,2525));
 assert(medianTap(&t)==36);
 assert(captureTap(&t,3033)&&medianTap(&t)==33);
 assert(recommendedDelay(33,0)==19&&recommendedDelay(156,2)==21);
 assert(recommendedDelay(-40,0)==0&&recommendedDelay(-90,1)==7);
 puts("PASS calibration warm-up, repeat filtering, median, timing bounds");
}
