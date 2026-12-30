/* Launcher multiplayer page. All state is local to this launch. */
static int directMode,editing,friendOffset,friendCount;
static PeerID friendIDs[2048],picked;
static wchar_t friendNames[2048][164],address[16],room[31];
static const wchar_t *onlineHint;
static void loadFriends(void){
 onlineHint=steamLoad();friendOffset=friendCount=0;picked=0;
 if(onlineHint)return;
 st.pump();
 int n=st.count(st.friends,4);
 for(int i=0;i<n&&friendCount<2048;i++){
  PeerID id=st.at(st.friends,i,4);
  const char *name=st.name(st.friends,id);
  if(!id||!name||!MultiByteToWideChar(CP_UTF8,0,name,-1,friendNames[friendCount],164))continue;
  friendIDs[friendCount++]=id;
 }
 if(!friendCount)onlineHint=L"No friends loaded. Check Steam, then click Refresh.";
}
static void netTick(void){
 if(net.api&&!net.ready&&!net.error){B buf[520];netGet(buf);}
 else if(!net.api&&st.messages)st.pump();
}
static void entryChar(wchar_t c){
 wchar_t *s=editing==121?address:room;
 int len=(int)wcslen(s);
 if(c==8){if(len)s[len-1]=0;return;}
 int digit=c>='0'&&c<='9';
 int ok=editing==121?c=='.':(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='-'||c=='_';
 if((digit||ok)&&len<(editing==121?15:30)){s[len]=c;s[len+1]=0;}
}
static void entryInput(HWND h,WPARAM c){
 if(c==1){(editing==121?address:room)[0]=0;}
 else if(c==22){
  if(OpenClipboard(h)){
   HANDLE clip=GetClipboardData(CF_UNICODETEXT);
   const wchar_t *p=clip?GlobalLock(clip):NULL;
   if(p){
    SIZE_T max=GlobalSize(clip)/sizeof(wchar_t);
    (editing==121?address:room)[0]=0;
    for(SIZE_T i=0;i<max&&i<64&&p[i]&&p[i]!=10&&p[i]!=13;i++)entryChar(p[i]);
    GlobalUnlock(clip);
   }
   CloseClipboard();
  }
 }else entryChar((wchar_t)c);
 onlineHint=NULL;
}
static void onlineAction(int k){
 editing=0;onlineHint=NULL;
 if(k==125){netStop();room[0]=0;return;}
 if(net.api)return;
 if(k==113||k==114){directMode=k==114;return;}
 if(k==112){loadFriends();return;}
 if(k==119||k==120){
  if(k==119&&friendOffset>=4)friendOffset-=4;
  if(k==120&&friendOffset+4<friendCount)friendOffset+=4;
  picked=0;return;
 }
 if(k>=115&&k<=118){
  int i=friendOffset+k-115;
  if(i<friendCount)picked=friendIDs[i];
  return;
 }
 if(k==121||k==122){editing=selected=k;return;}
 if(k!=123&&k!=124)return;
 guest=k==124;
 if(directMode){
  char ip[16],code[31];
  WideCharToMultiByte(CP_UTF8,0,address,-1,ip,16,NULL,NULL);
  WideCharToMultiByte(CP_UTF8,0,room,-1,code,31,NULL,NULL);
  if(strlen(code)<8){onlineHint=L"Enter a room code with 8 to 30 characters.";return;}
  if(!netStart(guest+1,ip,code))onlineHint=guest?L"Check the host IPv4 address and network files.":L"Check the network files and UDP port 27222.";
 }else{
  if(!picked){onlineHint=L"Load friends and choose a player first.";return;}
  LARGE_INTEGER tick;QueryPerformanceCounter(&tick);
  if(!steamBegin(guest+1,picked,(PeerID)tick.QuadPart^((PeerID)GetCurrentProcessId()<<32))){
   netStop();onlineHint=L"Check Steam and refresh your friends list.";
  }
 }
}
static void netField(HDC dc,int id,int y,const wchar_t *caption,const wchar_t *s,const wchar_t *empty){
 label(dc,252,y,448,24,caption,7,SOFT,0);
 wchar_t t[48];swprintf(t,48,L"%ls%ls",s,editing==id?L"|":L"");
 int k=net.api?0:id;
 addTarget(k,252,y+29,448,45);rectFill(dc,252,y+29,448,45,CELL);
 label(dc,266,y+29,420,45,*t?t:empty,1,*t?WHITEISH:SOFT,0);
 if(editing==id)rectFill(dc,252,y+72,448,2,REDDX);
 focusRing(dc,k);
}
static void onlinePage(HDC dc){
 heading(dc,L"Multiplayer",L"Choose a connection. One player hosts and the other joins.");
 int locked=net.api!=NULL;
 button(dc,locked?0:113,232,130,239,45,L"Steam friends",directMode?0:2);
 button(dc,locked?0:114,481,130,239,45,L"Direct IP",directMode?2:0);
 rectFill(dc,directMode?481:232,173,239,2,REDDX);
 rectFill(dc,232,190,488,324,PANEL);
 rectFill(dc,738,130,358,384,PANEL);
 if(directMode){
  netField(dc,121,209,L"HOST IPv4   /   JOIN ONLY",address,L"Enter or paste the host address");
  netField(dc,122,304,L"ROOM CODE   /   BOTH PLAYERS",room,L"8 to 30 characters");
  label(dc,252,405,448,27,L"Use a LAN or private VPN with a trusted friend.",0,SOFT,0);
  label(dc,252,438,448,27,L"Share the same one-time code. Use UDP 27222.",0,SOFT,0);
 }else{
  label(dc,252,202,250,40,L"STEAM FRIENDS",7,SOFT,0);
  button(dc,locked?0:112,544,201,156,39,st.messages?L"Refresh":L"Load friends",2);
  if(!friendCount){
   label(dc,248,300,456,34,L"Choose a friend to play with",2,WHITEISH,1);
   label(dc,248,343,456,30,L"Sign in to Steam, then click Load friends.",0,SOFT,1);
   label(dc,248,379,456,30,L"Steam may show Spacewar during this test.",0,SOFT,1);
  }
  for(int j=0;j<4&&friendOffset+j<friendCount;j++){
   int i=friendOffset+j,y=252+51*j,k=locked?0:115+j;
   int active=picked==friendIDs[i];wchar_t t[32];
   addTarget(k,252,y,448,46);
   rectFill(dc,252,y,448,46,active?RGB(65,35,28):k&&hot==k?EDGE_COL:CELL);
   disc(dc,271,y+23,5,5,active?REDDX:SOFT);
   label(dc,287,y,275,46,friendNames[i],1,WHITEISH,0);
   swprintf(t,32,L"#%u",(U)friendIDs[i]);
   label(dc,569,y,126,46,t,7,SOFT,1);focusRing(dc,k);
  }
  if(friendCount>4){
   wchar_t t[48];swprintf(t,48,L"%d / %d",friendOffset/4+1,(friendCount+3)/4);
   button(dc,!locked&&friendOffset?119:0,252,465,136,36,L"Previous",0);
   label(dc,390,465,170,36,t,7,SOFT,1);
   button(dc,!locked&&friendOffset+4<friendCount?120:0,564,465,136,36,L"Next",0);
  }
 }
 COLORREF color=net.error?REDDX:net.ready?MINT:locked?GOLD:SOFT;
 disc(dc,764,160,5,5,color);
 label(dc,781,144,295,32,net.error?L"CONNECTION FAILED":net.ready?L"CONNECTED":locked?L"CONNECTING":L"OFFLINE",7,color,0);
 label(dc,758,192,318,42,locked?(guest?L"Joining a game":L"Hosting a game"):L"Choose your role",8,WHITEISH,0);
 label(dc,758,246,318,28,net.error?L"Disconnect and try again.":net.ready?L"Both players can launch now.":directMode?L"Use the same code on both PCs.":L"Select each other in the list.",0,SOFT,0);
 label(dc,758,279,318,28,net.ready?L"Open Multiplayer in the game.":directMode?L"Only the guest needs the host IP.":L"No IP or room code needed.",0,SOFT,0);
 rectFill(dc,758,338,318,1,EDGE_COL);
 if(locked){
  label(dc,758,356,318,52,net.ready?(guest?L"Choose Join in the game.":L"Choose Host in the game."):L"Check your friend's connection.",1,WHITEISH,0);
  button(dc,125,758,431,318,55,L"Disconnect",0);
 }else{
  button(dc,123,758,363,318,55,directMode?L"Direct Host":L"Steam Host",1);
  button(dc,124,758,431,318,55,directMode?L"Direct Join":L"Steam Join",0);
 }
 const wchar_t *hint=net.error?L"Check both players are using v1.4.1 and have chosen opposite roles.":net.ready?L"Connected. Click Launch game, then choose the same roles in Multiplayer.":locked?L"Waiting for the other player. Keep this launcher open.":onlineHint?onlineHint:directMode?L"Use letters, numbers, dashes or underscores. Never use a password.":L"Steam friends is experimental. Both players need the same version.";
 label(dc,234,536,860,44,hint,0,net.error||onlineHint?GOLD:net.ready?MINT:SOFT,0);
}
