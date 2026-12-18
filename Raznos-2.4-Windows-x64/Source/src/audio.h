#pragma once
#include "base.h"
struct Voice{int type;float age,gain,low;};
Voice sounds[36];int sndIndex;
enum Sound{SHOT,RIFLE,ROCKET,BOOM,CHIP,FALL,LOAD,CLICK,STEP,HORN,GLINT,DOOR,SWISH,CRY};
void play(int type,float gain=1){
 if(volume>0)sounds[sndIndex++%36]={type,.00001f,gain,0};
}
float engine,rumble;
void mixSound(short* buf,int count){
 static U state=1233;static float phase=0,air=0;
 for(int i=0;i<count;i++){
  state=state*1664525u+1013904223;float noise=(int(state>>16)-32768)/32768.f;
  air+=.033f*(noise-air);
  float q=air*(.038f+rumble*.8f);
  if(engine>0){phase+=(45+engine*2)*TAU/44100;if(phase>TAU)phase-=TAU;q+=.07f*sn(phase)+.045f*sn(phase*2)+air*.2f;}
  for(auto& v:sounds)if(v.age>0){
   float t=v.age;v.age+=1.f/44100;float end=.13f,w=0;
   v.low+=(noise-v.low)*(v.type==BOOM?.042f:.26f);
   switch(v.type){
    case SHOT:case RIFLE:end=v.type==SHOT?.37f:.21f;w=1.17f*v.low+sn(t*(950-1200*t))*.38f+noise*cut(1-35*t)*.81f;break;
    case ROCKET:end=.53f;w=.83f*v.low+.32f*sn(t*(240+180*t));break;
    case BOOM:end=1.48f;w=2.7f*v.low+.48f*sn(t*(350-105*t))+noise*cut(1-14*t)*.59f;break;
    case FALL:end=.77f;w=v.low*(.45f+.32f*sn(t*45));break;
    case LOAD:case CHIP:end=.13f;w=.17f*noise+.15f*sn(t*12044)+v.low*.33f;break;
    case CLICK:end=.085f;w=.14f*sn(t*3890);break;
    case STEP:end=.19f;w=.32f*v.low+.09f*sn(t*510);break;
    case HORN:end=1.84f;w=(sn(t*1280)+sn(t*1697))*.12f*cut(t*8);break;
    case GLINT:end=.7f;w=.22f*(sn(t*4860)+sn(t*7280));break;
    case SWISH:end=.26f;w=.88f*v.low*sn(t*12)+.06f*sn(t*(3000-2750*t));break;
    case CRY:{
     end=1.18f;float phase=TAU*(t*(324+152*t-121*t*t)+.18f*sn(t*39)+.024f*noise);
     w=cut(t*22)*(.17f*sn(phase)+.28f*sn(2*phase)+.15f*sn(3*phase)+.07f*sn(5*phase)+.12f*v.low);break;}
    case DOOR:end=.32f;w=sn(t*349)*.41f+v.low*.44f;break;
   }
   q+=w*v.gain*sq(1-t/end);if(t>=end)v.age=0;
  }
  buf[i]=short(cut(q*volume,-1,1)*29800);
 }
}
