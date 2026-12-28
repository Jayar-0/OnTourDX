static int present(void){
 static FILE*script;static unsigned next,x,y,button,st;
 static Guitar guitar;
 if(!script){script=fopen("actions","r");if(!script)return 0;}
 if(frames>=next){
  if(frames>1){
   raster();char name[64];sprintf(name,"%u.raw",frames);FILE*file=fopen(name,"wb");fwrite(pixels,1,sizeof pixels,file);fclose(file);
   printf("%d radio=%d\n",frames,radioMenu());fflush(stdout);
  }
  if(fscanf(script,"%u %u %u %u",&x,&y,&button,&next)!=4)return 0;
  st=frames;
 }
 if(x==999&&frames==st){hd=1;setRenderSize();}
 if(hd&&frames==st+20){raster();composeHD(0);FILE*f=fopen("hd.raw","wb");fwrite(highImage,1,sizeof highImage,f);fclose(f);hd=0;setRenderSize();}
 U age=frames-st;
 playSample(&guitar,age<20?button:0,0);
 touch=nextSwipe();
 if(x>=192&&x<384&&age<8)touch=(255-y)*16|((x-192)*16<<12)|(1<<24);
 guardRadio();
 return frames<30000;
}
