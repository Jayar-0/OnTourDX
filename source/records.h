/* YGHE track table. Accept only pointers to its 26 known rows.
   Return an ASCII title, never a filesystem or arbitrary memory string. */
static int currentTrack(char title[64]){
 U p=read4(0x20f3c2c);
 if(p<0x20db900||p>=0x20db900+26*0x174||(p-0x20db900)%0x174)return -1;
 for(int i=0;i<48;i++){
  int c=read1(p+0xc0+i);
  if(!c){title[i]=0;return i?(int)((p-0x20db900)/0x174):-1;}
  if(c<32||c>126||c==34||c==92)return -1;
  title[i]=(char)c;
 }
 return -1;
}
#ifdef _WIN32
static int peakTrack=-1;
static U peakScore,peakStreak;
static char peakName[64];
static void historyPath(Path p){
 p[0]=0;if(pathFor(p,assisted(),0))wcscat(p,L".plays");
}
static void finishPlay(void){
 if(peakTrack>=0&&peakScore&&diskEnabled){
  Path path;historyPath(path);
  FILE*f=_wfopen(path,L"ab");
  if(f){fprintf(f,"%d %u %u %s\n",peakTrack,peakScore,peakStreak,peakName);fclose(f);}
 }
 peakTrack=-1;peakScore=peakStreak=0;
}
static int updateRecord(int live){
 char title[64];int track=live?currentTrack(title):-1;
 if(track!=peakTrack)finishPlay();
 if(track<0)return -1;
 U p=read4(0x20f0d74);
 if(p>=0x20f0000&&p<0x23fff80&&read4(p)==0x20cdf5c){
  U s=read4(p+0x48),n=read4(p+0x50);
  if(s<100000000&&n<100000){
   if(peakScore&&s<peakScore)finishPlay();
   peakTrack=track;strcpy(peakName,title);
   if(s>peakScore)peakScore=s;
   if(n>peakStreak)peakStreak=n;
  }
 }
 return track;
}
static void showRecords(HWND owner){
 Path path;historyPath(path);
 U scores[26]={0},streaks[26]={0};char names[26][64]={{0}};
 FILE*f=_wfopen(path,L"rb");
 if(f){
  char line[150],name[64];int t;U s,n;
  while(fgets(line,sizeof line,f)){
   if(sscanf(line,"%d %u %u %63[^\r\n]",&t,&s,&n,name)!=4||t<0||t>=26)continue;
   if(s>scores[t]){scores[t]=s;streaks[t]=n;strcpy(names[t],name);}
  }
  fclose(f);
 }
 if(peakTrack>=0&&peakScore>scores[peakTrack]){
  scores[peakTrack]=peakScore;streaks[peakTrack]=peakStreak;strcpy(names[peakTrack],peakName);
 }
 char text[2048];int off=snprintf(text,sizeof text,"Profile %d  /  %s  /  Top 10 attempts\nAll difficulties, including unfinished runs\n\n",profile+1,assisted()?"Mods":"Normal");
 for(int i=0;i<10;i++){
  int t=0;for(int k=1;k<26;k++)if(scores[k]>scores[t])t=k;
  if(!scores[t]){if(!i)strcat(text,"No scores yet.");break;}
  off+=snprintf(text+off,sizeof text-off,"%s   %u pts   %u streak\n",names[t],scores[t],streaks[t]);scores[t]=0;
 }
 MessageBoxA(owner,text,"On Tour DX   /   Best attempt per song",MB_OK);
}
#endif
