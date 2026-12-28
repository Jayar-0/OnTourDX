/* Single producer / single consumer stereo queue. Indices count frames,
   not bytes. Unsigned subtraction is intentional, including after wrap. */
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>
enum { CAPACITY=16384, EDGE=96 };
typedef struct {
 _Atomic unsigned head,tail,gaps;
 int16_t samples[CAPACITY][2],last[2];
 unsigned prefill,fade;
 int ready;
} AudioFIFO;
static unsigned queued(AudioFIFO *q){
 unsigned read=atomic_load_explicit(&q->head,memory_order_acquire);
 return atomic_load_explicit(&q->tail,memory_order_acquire)-read;
}
static int enqueue(AudioFIFO *q,const int16_t *src,unsigned frames){
 if(frames>CAPACITY-queued(q))return 0;
 unsigned tail=atomic_load_explicit(&q->tail,memory_order_relaxed);
 unsigned i=tail&(CAPACITY-1),a=CAPACITY-i;
 if(a>frames)a=frames;
 memcpy(q->samples[i],src,a*4);
 if(a<frames)memcpy(q->samples,src+a*2,(frames-a)*4);
 atomic_store_explicit(&q->tail,tail+frames,memory_order_release);
 return 1;
}
static void pull(AudioFIFO *q,int16_t *out,unsigned frames){
 unsigned count=queued(q),head=atomic_load_explicit(&q->head,memory_order_relaxed);
 if(!q->ready && count>=q->prefill){q->ready=1;q->fade=EDGE;}
 unsigned n=!q->ready?0:count<frames?count:frames;
 for(unsigned j=0;j<n;j++){
  int16_t *v=q->samples[(head+j)&(CAPACITY-1)];
  if(q->fade)q->fade--;
  for(int c=0;c<2;c++) *out++=q->last[c]=v[c]*(int)(EDGE-q->fade)/EDGE;
 }
 atomic_store_explicit(&q->head,head+n,memory_order_release);
 if(n<frames){
  if(q->ready){atomic_fetch_add(&q->gaps,1);q->ready=0;q->fade=EDGE;}
  for(unsigned j=n;j<frames;j++){
   if(q->fade)q->fade--;
   for(int c=0;c<2;c++)*out++=q->last[c]*(int)q->fade/EDGE;
  }
 }
}
