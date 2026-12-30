/* One 48-bit physical input mask per sample. Buttons use 0..31, hat
   directions 32..35 and low/high axis switches 36..47. The two backends
   use their own button order and have separate profiles. */
enum { GREEN_F, RED_F, YELLOW_F, BLUE_F, ORANGE_F, PICK_UP, PICK_DOWN,
       GO_START, GO_BACK, DIGITAL_COUNT, WHAMMY= DIGITAL_COUNT, ACTIONS };
enum { AXES=6, MAP_VERSION=0x15300001 };
#define ACT(n) (1u<<(n))
#define PHYSICAL(n) (UINT64_C(1)<<(n))
typedef struct {uint64_t buttons; int axis[AXES];} RawPad;
typedef struct {U version; int code[DIGITAL_COUNT],whammy,rest,full;} Bindings;
static int magnitude(int x){return x<0?-x:x;}
static Bindings defaults(int xbox){
 Bindings xi={MAP_VERSION,{12,13,15,14,8,0,1,4,5},2,-32767,32767};
 Bindings usb={MAP_VERSION,{0,1,3,2,4,32,34,7,6},-1,0,0};
 return xbox?xi:usb;
}
static int validBindings(const Bindings *b){
 if(b->version!=MAP_VERSION||b->whammy < -1||b->whammy>=AXES)return 0;
 if(b->rest < -32768||b->rest>32767||b->full < -32768||b->full>32767)return 0;
 if(b->whammy>=0&&magnitude(b->rest-b->full)<2048)return 0;
 uint64_t taken=0;
 for(int i=0;i<DIGITAL_COUNT;i++){
  int k=b->code[i];
  if(k==-1&&(i==ORANGE_F||i==GO_BACK||i==GO_START))continue;
  if(k<0||k>=48||(taken&PHYSICAL(k)))return 0;
  taken|=PHYSICAL(k);
 }
 return 1;
}
static uint64_t physicalMask(RawPad sample){
 uint64_t bits=sample.buttons;
 for(int i=0;i<AXES;i++){
  if(sample.axis[i]<-18000)bits|=PHYSICAL(36+2*i);
  if(sample.axis[i]>18000)bits|=PHYSICAL(37+2*i);
 }
 return bits;
}
static U actions(const Bindings *b,RawPad sample){
 uint64_t bits=physicalMask(sample);U held=0;
 for(int k=0;k<DIGITAL_COUNT;k++){
  int idx=b->code[k];
  if(idx>=0&&idx<48&&(bits&PHYSICAL(idx)))held|=ACT(k);
 }
 return held;
}
static int expression(const Bindings *b,RawPad sample){
 if(b->whammy<0||b->whammy>=AXES||b->rest==b->full)return 0;
 int range=b->full-b->rest,travel=sample.axis[b->whammy]-b->rest;
 if(range<0){range=-range;travel=-travel;}
 int low=range/20+64,high=range-range/25;
 if(travel<=low)return 0;
 if(travel>=high)return 100;
 return ((travel-low)*100+(high-low)/2)/(high-low);
}
static void detectRest(Bindings *b,int value){
 if(value>24000){b->rest=value;b->full=-32768;}
 else if(value< -24000){b->rest=value;b->full=32767;}
 else if(magnitude(value)<4000){b->rest=value;b->full=32767;}
}
static const int sequence[ACTIONS]={GREEN_F,RED_F,YELLOW_F,BLUE_F,PICK_UP,PICK_DOWN,ORANGE_F,GO_START,GO_BACK,WHAMMY};
typedef struct {
 Bindings map;
 int backOnly,step,release,duplicate,axis,best;
 uint64_t prior,waitFor;
 RawPad neutral;
} Lesson;
static void beginLesson(Lesson *l,RawPad sample){
 memset(l,0,sizeof *l);
 l->map=defaults(0);
 for(int i=0;i<DIGITAL_COUNT;i++)l->map.code[i]=-1;
 l->prior=physicalMask(sample);l->axis=-1;l->neutral=sample;
}
static void skipOptional(Lesson *l,RawPad sample){
 if(l->backOnly||l->step<6||l->step>=ACTIONS)return;
 if(sequence[l->step]==WHAMMY){l->map.whammy=-1;l->map.rest=l->map.full=0;}
 l->step++;
 l->duplicate=0;l->prior=physicalMask(sample);l->neutral=sample;
}
/* Wait for release after each button. For the optional whammy, learn
   resting position, polarity and range in one press/release cycle. */
static void learn(Lesson *l,RawPad sample){
 if(l->step>=ACTIONS)return;
 uint64_t bits=physicalMask(sample),fresh=bits&~l->prior;
 l->prior=bits;
 if(l->release){
  if(bits&l->waitFor)return;
  l->release=0;l->neutral=sample;
  return;
 }
 int action=sequence[l->step];
 if(action==WHAMMY){
  for(int i=0;i<AXES;i++){
   int delta=magnitude(sample.axis[i]-l->neutral.axis[i]);
   if(delta>=2048&&delta>l->best){
    l->axis=i;l->best=delta;
    l->map.whammy=i;l->map.rest=l->neutral.axis[i];l->map.full=sample.axis[i];
   }
  }
  if(l->axis>=0&&magnitude(sample.axis[l->axis]-l->map.rest)<=l->best/20+64)l->step++;
  return;
 }
 if(!fresh)return;
 int key=0;
 while(!(fresh&PHYSICAL(key)))key++;
 l->release=1;l->waitFor=PHYSICAL(key);
 for(int i=0;i<DIGITAL_COUNT;i++)if(l->map.code[i]==key){l->duplicate=1;return;}
 l->duplicate=0;l->map.code[action]=key;l->step=l->backOnly?ACTIONS:l->step+1;
}
