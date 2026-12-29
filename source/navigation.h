/* Use the last complete touch LCD to locate rows, then send a normal
   contact with a release gap. No menu state or score memory is edited. */
static int goldPixel(int x,int y){
 U c=pixels[y*384+192+x];
 return (c>>16&255)>223&&(c>>8&255)>165&&(c&255)<170;
}
static int rows[9],rowN,rowAt,manualNav,navX=96,navY=120,showNav,menuMode;
static U navPress;
static int navTicks,navWait;
static int menuRows(void){
 int start=-1,n=0;
 for(int y=52;y<=220;y++){
  if(y<220&&goldPixel(30,y)&&goldPixel(160,y)){if(start<0)start=y;}
  else if(start>=0){
   if(y-start>=12&&y-start<=42&&n<9)rows[n++]=(start+y)/2;
   start=-1;
  }
 }
 return n;
}
static U digitizer(int x,int y){return ((255-y)*16)|((x*16)<<12)|(1<<24);}
static void contact(int x,int y){
 navPress=digitizer(x,y);navTicks=6;navWait=10;
}
static int playing(void){return (read4(0x4000000)&0x1007)==0x1005;}
static U navigate(U held,U edge){
 int count=menuRows();
 int menu=!playing()||count>=2;
 if(menu!=menuMode||count!=rowN){
  if(menu!=menuMode){manualNav=showNav=navTicks=navWait=0;}
  rowAt=0;rowN=count;menuMode=menu;
 }
 if(!menu)return nextSwipe();
 barPhase=penGap=swipe=0;keys=1023;
 if(navWait)navWait--;
 if(edge&ACT(ORANGE_F)){manualNav=!manualNav;showNav=1;}
 if(manualNav){
  navX+=3*(!!(held&ACT(BLUE_F))-!!(held&ACT(YELLOW_F)));
  navY+=3*(!!(held&ACT(PICK_DOWN))-!!(held&ACT(PICK_UP)));
  navX=clampi(navX,2,189);navY=clampi(navY,2,253);
 }else{
  int dir=!!(edge&ACT(PICK_DOWN))-!!(edge&ACT(PICK_UP));
  if(rowN&&dir){
   showNav=1;rowAt=(rowAt+rowN+dir)%rowN;
  }
  navX=96;navY=rowN?rows[rowAt]:120;
 }
 if(!navWait){
  if(edge&(ACT(GO_BACK)|ACT(RED_F)))contact(45,242);
  else if(edge&ACT(GO_START))contact(143,242);
  else if(edge&ACT(GREEN_F)){
   showNav=1;
   if(!rowN&&!manualNav)contact(143,242);
   else contact(navX,navY);
  }else if(!manualNav&&(edge&ACT(YELLOW_F)))contact(96,55);
  else if(!manualNav&&(edge&ACT(BLUE_F)))contact(96,188);
 }
 if(navTicks){navTicks--;return navPress;}
 return 0;
}
static void navMarker(void){
 if(!menuMode||!showNav||(!rowN&&!manualNav))return;
 int x=manualNav?navX:25,y=navY;
 for(int j=-6;j<=6;j++)for(int i=-6;i<=6;i++){
  int xx=x+i,yy=y+j;
  if(xx<0||xx>=192||yy<0||yy>=256)continue;
  int d=manualNav?magnitude(i)+magnitude(j):magnitude(j)+i;
  if(manualNav?(d>=4&&d<=6):(i>=-4&&d<=3))
   pixels[yy*384+192+xx]=(manualNav?d==5:d<2&&i>-4)?0x00ffff:0x101820;
 }
}
