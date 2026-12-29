/* UI coordinates are logical pixels. The final blit and pointer mapping
   share a single viewport on small desktops and in fullscreen. */
enum { UIW=1120, UIH=690, BUTTONS=128 };
static RECT hitbox[BUTTONS];
static int tabOrder[BUTTONS],tabCount;
static HFONT face[11];
#define INK RGB(15,15,17)
#define PANEL RGB(26,26,29)
#define CELL RGB(38,38,42)
#define EDGE_COL RGB(55,55,61)
#define WHITEISH RGB(249,245,237)
#define SOFT RGB(176,175,181)
#define REDDX RGB(255,82,39)
#define GOLD RGB(255,193,87)
#define MINT RGB(100,226,162)
static const COLORREF fretColor[]={RGB(74,221,132),RGB(255,76,84),RGB(255,204,59),RGB(62,158,255),RGB(255,126,38)};
static void rectFill(HDC dc,int x,int y,int w,int h,COLORREF c){
 RECT r={x,y,x+w,y+h};SetDCBrushColor(dc,c);FillRect(dc,&r,GetStockObject(DC_BRUSH));
}
static void fontSetup(void){
 const int size[]={15,17,21,31,14,46,76,15,24,63,19};
 for(int i=0;i<11;i++)face[i]=CreateFontW(-size[i],0,0,0,(i==0||i==7)?400:(i>=5&&i!=10)?900:650,
    i==5||i==6||i==9,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,
    i==7?L"Consolas":(i==5||i==6||i==9)?L"Impact":L"Segoe UI");
}
static void label(HDC dc,int x,int y,int w,int h,const wchar_t*s,int size,COLORREF c,int center){
 RECT r={x,y,x+w,y+h};SelectObject(dc,face[size]);SetTextColor(dc,c);
 DrawTextW(dc,s,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX|(center?DT_CENTER:0));
}
static void polygon(HDC dc,POINT*p,int n,COLORREF color){
 SelectObject(dc,GetStockObject(NULL_PEN));SelectObject(dc,GetStockObject(DC_BRUSH));
 SetDCBrushColor(dc,color);Polygon(dc,p,n);
}
static void drawQuad(HDC dc,int a,int b,int c,int d,int y,int z,COLORREF col){
 POINT p[4]={{a,y},{b,y},{d,z},{c,z}};polygon(dc,p,4,col);
}
static void disc(HDC dc,int x,int y,int rx,int ry,COLORREF col){
 SelectObject(dc,GetStockObject(NULL_PEN));SelectObject(dc,GetStockObject(DC_BRUSH));SetDCBrushColor(dc,col);
 Ellipse(dc,x-rx,y-ry,x+rx+1,y+ry+1);
}
static void addTarget(int id,int x,int y,int w,int h){
 if(id<=0||id>=BUTTONS)return;
 hitbox[id]=(RECT){x,y,x+w,y+h};
 if(tabCount<BUTTONS)tabOrder[tabCount++]=id;
}
static void focusRing(HDC dc,int id){
 if(id&&selected==id){RECT r=hitbox[id];InflateRect(&r,2,2);FrameRect(dc,&r,GetStockObject(WHITE_BRUSH));}
}
static void button(HDC dc,int id,int x,int y,int w,int h,const wchar_t*s,int style){
 addTarget(id,x,y,w,h);
 COLORREF bg=id&&id==hot?RGB(66,65,70):CELL,fg=id?WHITEISH:SOFT;
 if(style==1&&id){bg=id==hot?RGB(255,115,69):REDDX;fg=RGB(21,10,7);}
 if(style==2&&id){bg=id==hot?RGB(98,52,37):RGB(65,35,28);fg=RGB(255,140,97);}
 if(style==3){bg=WHITEISH;fg=INK;}
 rectFill(dc,x,y,w,h,bg);label(dc,x+5,y,w-10,h,s,style==1?10:1,fg,1);focusRing(dc,id);
}
static void field(HDC dc,int id,int x,int y,int w,const wchar_t*name,const wchar_t*value,int marked){
 rectFill(dc,x,y,w,54,PANEL);
 label(dc,x+14,y,w/2-17,54,name,0,id?WHITEISH:SOFT,0);
 button(dc,id,x+w/2-4,y+7,w/2-4,40,value,marked?2:0);
}
static void bar(HDC dc,int x,int y,int w,int h,int pct,COLORREF c){
 rectFill(dc,x,y,w,h,EDGE_COL);
 if(pct>0)rectFill(dc,x,y,w*clampi(pct,0,100)/100,h,c);
}
static void playArrow(HDC dc,int x,int y,COLORREF col){
 POINT p[3]={{x,y},{x+13,y+9},{x,y+18}};polygon(dc,p,3,col);
}
static void launcherLogo(HDC dc){
#if defined(DX_PRIVATE_LOGO) || defined(DX_LAUNCHER_LOGO)
 /* Average three-by-three samples once, including the transparent edges. */
 enum { W=342,H=330 };
 static U logo[W*H];
 static int ready;
 if(!ready){
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   U r=0,g=0,b=0;
   for(int j=0;j<3;j++)for(int i=0;i<3;i++){
    int sx=x*3+i-1,sy=y*3+j-1;
    U c=0x0f0f11;
    if((unsigned)sx<1024&&(unsigned)sy<988)c=mixDX(dxLogo[sy*1024+sx],c);
    r+=c>>16;g+=(c>>8)&255;b+=c&255;
   }
   logo[y*W+x]=((r+4)/9<<16)|((g+4)/9<<8)|(b+4)/9;
  }
  ready=1;
 }
 BITMAPINFO bi={0};
 bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
 bi.bmiHeader.biWidth=W;bi.bmiHeader.biHeight=-H;
 bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
 SetDIBitsToDevice(dc,664-W/2,29,W,H,0,0,0,H,logo,&bi,DIB_RGB_COLORS);
#else
 label(dc,232,140,864,100,L"On Tour DX",3,WHITEISH,1);
#endif
}
