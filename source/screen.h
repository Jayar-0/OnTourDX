static int uploadUI=1;
static void drawMotion(int flip){
 if(highway&&motionLimit){
  static const float tint[][3]={{.06f,.20f,.42f},{.32f,.08f,.45f},{.04f,.6f,.16f},{.85f,.05f,.07f},{.95f,.67f,.03f},{.06f,.3f,1}};
  glDisable(T);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
  glBegin(GL_QUADS);
  for(int i=0;i<4;i++){
   const float*c=tint[highway==3?2+i:highway-1];
   glColor4f(c[0],c[1],c[2],highway==3?.28f:.55f);
   for(int k=0;k<4;k++){
    float z=k<2?117:222,l=i-2+((k==1||k==2)?.98f:.02f);
    glVertex2f(flip-1+(96+l*pitchAt(z))/192.f,1-z/128.f);
   }
  }
  glEnd();glEnable(T);glColor4f(1,1,1,1);
 }
 if(!movingN)return;
 static U id;
 if(!id){glGenTextures(1,&id);glBindTexture(T,id);filtering(1);glTexImage2D(T,0,GL_RGBA8,1536,1536,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);}
 glBindTexture(T,id);
 if(uploadUI){
  scaleSprites();
  glTexSubImage2D(T,0,0,0,1536,3*(atlasY+rowHeight),0x80e1,GL_UNSIGNED_BYTE,scaledSprites);
 }
 glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 glColor4f(1,1,1,1);
 glBegin(GL_QUADS);
 for(int i=0;i<movingN;i++){
  Item q=moving[i];
  int warp=speedIndex&&(q.key&4095)>=0x400&&(q.key&4095)!=0x40b;
  int step=warp?2:q.h;
  for(int j=0;j<q.h;j+=step){
   for(int k=0;k<4;k++){
    int right=k==1||k==2,row=j+(k>=2?step:0);
    float px=q.x+right*q.w,py=q.y+row;
    float x=warp?scrollX(px,py):px,y=warp?scrollY(py):py;
    glTexCoord2f((q.tex%512+right*q.w)/512.f,(q.tex/512+row)/512.f);
    glVertex2f(flip-1+x/192.f,1-y/128.f);
   }
  }
 }
 glEnd();
}
/* Draw LCD art, the last complete stage, then foreground sprites. */
static void quad(int side,float u0,float v0,float u1,float v1){
 float x=side-1;
 glBegin(GL_QUADS);
 glTexCoord2f(u0,v0);glVertex2f(x,1);glTexCoord2f(u1,v0);glVertex2f(x+1,1);
 glTexCoord2f(u1,v1);glVertex2f(x+1,-1);glTexCoord2f(u0,v1);glVertex2f(x,-1);
 glEnd();
}
static void gpuScreen(int dx,int dy,int dw,int dh,int flip,int linear){
 if(batching){glEnd();batching=0;}
 gBindFramebuffer(FB,0);
 glViewport(dx,dy,dw,dh);glDisable(GL_DEPTH_TEST);glEnable(T);
 glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
 glBindTexture(T,uiTex);filtering(linear);
 if(uploadUI){
 static U art[384*256];
 for(int y=0;y<256;y++)for(int x=0;x<384;x++){
  int k=384*y+x;
  art[k]=pixels[k]|((x<192&&useStage[y*192+x])?0:0xff000000u);
 }
 glTexSubImage2D(T,0,0,0,384,256,0x80e1,GL_UNSIGNED_BYTE,art);
 }
 glColor4f(1,1,1,1);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);
 quad(flip,0,0,.5f,1);quad(1-flip,.5f,0,1,1);
 glEnable(GL_ALPHA_TEST);glEnable(GL_BLEND);
 if(visible3&&render3D()&&first>=0&&(u16(io)&0x108)==0x108){
  glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
  U b=u16(io+108);float l=(b&31)/16.f;if(l>1)l=1;
  float c=(b>>14)==2?1-l:1;
  glColor4f(c,c,c,1);
  glBindTexture(T,planes[first]);filtering(linear);quad(flip,0,1,1,0);
  if(second>=0){glBindTexture(T,planes[second]);filtering(linear);quad(flip,0,1,1,0);}
  glColor4f(1,1,1,1);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
  glBindTexture(T,uiTex);quad(flip,0,0,.5f,1);
 }
 drawMotion(flip);
 if(dxMenu){
  static U logo;glDisable(GL_ALPHA_TEST);glDisable(GL_BLEND);glColor4f(1,1,1,1);
  if(!logo){glGenTextures(1,&logo);glBindTexture(T,logo);filtering(1);glTexImage2D(T,0,GL_RGB8,1080,1440,0,0x80e1,GL_UNSIGNED_BYTE,dxPanel);}
  glBindTexture(T,logo);quad(flip,0,0,1,1);glEnable(GL_ALPHA_TEST);glEnable(GL_BLEND);
  if(pixels[0]!=dxSmall[0]){glBindTexture(T,uiTex);glBegin(GL_QUADS);float x=flip-1;glTexCoord2f(0,0);glVertex2f(x,1);glTexCoord2f(.15625f,0);glVertex2f(x+.3125f,1);glTexCoord2f(.15625f,.0625f);glVertex2f(x+.3125f,.875f);glTexCoord2f(0,.0625f);glVertex2f(x,.875f);glEnd();}
 }
 if(started){
  gBindFramebuffer(FB,fb);glViewport(0,0,gxH,gxW);
  glEnable(GL_DEPTH_TEST);gBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 }
}
