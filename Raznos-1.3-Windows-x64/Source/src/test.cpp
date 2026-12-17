#include "physics.h"
using P=void*;
extern "C" P eglGetDisplay(P),eglCreateContext(P,P,P,int*),eglCreatePbufferSurface(P,P,int*);
extern "C" int eglInitialize(P,int*,int*),eglBindAPI(U),eglChooseConfig(P,int*,P*,int,int*),eglMakeCurrent(P,P,P,P);
void fatal(const char*t){fprintf(stderr,"ERROR %s\n",t);exit(1);}
void capture(bool b){locked=b;}
void fullscreen(){full=!full;}
void initEGL(){
 setenv("EGL_PLATFORM","surfaceless",1);P disp=eglGetDisplay(0);int a,b;
 if(!eglInitialize(disp,&a,&b))fatal("EGL");
 eglBindAPI(0x30a2);
 int cfg[]={0x3033,1,0x3024,8,0x3023,8,0x3022,8,0x3025,24,0x3040,8,0x3038};
 int attr[]={0x3057,sw,0x3056,sh,0x3038};P conf;int n;
 if(!eglChooseConfig(disp,cfg,&conf,1,&n)||!n)fatal("config");
 P surf=eglCreatePbufferSurface(disp,conf,attr);
 P ctx=eglCreateContext(disp,conf,0,0);
 if(!eglMakeCurrent(disp,surf,surf,ctx))fatal("context");
}
void save(const char* name){
 static B pixels[4096*2400*3];glReadPixels(0,0,sw,sh,0x1907,UBYTE,pixels);
 FILE* f=fopen(name,"wb");fprintf(f,"P6\n%d %d\n255\n",sw,sh);
 for(int y=sh-1;y>=0;y--)fwrite(pixels+sw*y*3,1,sw*3,f);
 fclose(f);printf("%s GL error %u boxes %d\n",name,glGetError(),nb);
}
#if defined(TESTARENA)
#include "arenatest.h"
#elif defined(TESTROOM)
#include "roomtest.h"
#elif defined(CLIP)
#include "clip.h"
#elif !defined(FINAL)
int main(){
 initEGL();startRender();makeCity();
 eye={-6,7.8,12};view=frame(eye,.235,.06);lens=64*PI/180;
 nb=0;details();render();save("build/street.ppm");
 eye={-6,16,10};view=frame(eye,.32,-.13);lens=65*PI/180;
 render();save("build/above.ppm");
}
#else
#include "testall.h"
#endif
