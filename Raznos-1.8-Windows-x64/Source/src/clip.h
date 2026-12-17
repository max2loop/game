#include "ui.h"
static B pixels[1280*720*3];
int main(){
 sw=960;sh=540;initEGL();startRender();initUI();reset(false);purchase(RPG);purchase(AUTO);soloKit.buy=0;
 FILE* s=fopen("build/game.pcm","wb");
 mode=PLAY;swapAnim=0;hint=0;
 constexpr int rate=25;
 for(int f=0;f<210;f++){
  if(f>=9&&f<30){pl.yaw+=.0205f;pl.pitch+=.0075f;}
  held[1]=f>=23&&f<45;
  if(f==48)tap['3']=true;
  if(f>=50&&f<62)pl.pitch-=.004f;
  if(f==65)tap[1]=true;
  if(f>95&&f<130){pl.yaw-=.018f;pl.pitch-=.0045f;}
  if(f==128)tap['1']=true;
  if(f==143||f==151)tap[1]=true;
  if(f==163)tap['E']=true;
  if(f>166)held['W']=true;
  if(f>183&&f<200)held['A']=true;else held['A']=false;
  stepFrame(1.f/rate);
  short a[44100/rate];mixSound(a,44100/rate);fwrite(a,2,44100/rate,s);
  glReadPixels(0,0,sw,sh,0x1907,UBYTE,pixels);
  if(f%25==0)fprintf(stderr,"frame %d, blocks %d, driving %d\n",f,score,driving);
  for(int y=sh-1;y>=0;y--)fwrite(pixels+sw*y*3,1,sw*3,stdout);
 }
 fclose(s);
}
