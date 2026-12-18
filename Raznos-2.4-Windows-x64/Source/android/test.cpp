#define MOBILE
#include "physics.h"
#include <cassert>
bool leftFire=true;
void mobileHud();
void mobileEdit(int,const char*){}
void mobileCopy(const char*){}
void mobilePaste(char* s){*s=0;}
#include "ui.h"
#include "touch.h"
void capture(bool b){Touch::captureState(b);}
void fullscreen(){}
void fatal(const char* x){fprintf(stderr,"GL failure: %s\n",x);exit(1);}
using P=void*;
extern "C" P eglGetDisplay(P),eglCreateContext(P,P,P,int*),eglCreatePbufferSurface(P,P,int*);
extern "C" int eglInitialize(P,int*,int*),eglBindAPI(U),eglChooseConfig(P,int*,P*,int,int*),eglMakeCurrent(P,P,P,P);
void draw(){stepFrame(.015f);auto err=glGetError();if(err){printf("Error %x\n",err);exit(1);}}
void press(float x,float y){Touch::event(0,0,x,y);Touch::event(1,0,x,y);draw();}
void snap(const char* name){
 static B pixels[1280*720*4];glReadPixels(0,0,sw,sh,0x1908,UBYTE,pixels);
 FILE* f=fopen(name,"wb");fprintf(f,"P6\n%d %d\n255\n",sw,sh);
 for(int y=sh-1;y>=0;y--)for(int x=0;x<sw;x++)fwrite(pixels+4*(sw*y+x),1,3,f);
 fclose(f);
}
int main(){
 setenv("EGL_PLATFORM","surfaceless",1);P disp=eglGetDisplay(0);int a,b;
 assert(eglInitialize(disp,&a,&b)&&eglBindAPI(0x30a0));
 int cfg[]={0x3033,1,0x3040,64,0x3025,24,0x3024,8,0x3023,8,0x3022,8,0x3038};
 int attr[]={0x3057,sw,0x3056,sh,0x3038},settings[]={0x3098,3,0x3038};P conf;int n;
 assert(eglChooseConfig(disp,cfg,&conf,1,&n)&&n);
 P surf=eglCreatePbufferSurface(disp,conf,attr);
 assert(eglMakeCurrent(disp,surf,surf,eglCreateContext(disp,conf,0,settings)));
 shadows=false;startRender();initUI();reset(false);draw();
 remove("build/layout1.bin");Touch::load("build");
 press(230,650);assert(mode==HOW);press(1000,770);assert(Touch::editing);draw();
 snap("build/layout.ppm");
 auto drag=[](int x,int y,int a,int b){
  Touch::event(0,0,x,y);Touch::event(2,0,a,b);draw();Touch::event(1,0,a,b);draw();
 };
 drag(1450,495,840,540);assert(Touch::draft.p[5].x>0);
 press(1010,368); // scale +10
 press(1010,447);
 assert(Touch::draft.scale[5]==10&&Touch::draft.fade[5]==10);
 snap("build/edit21.ppm");
 drag(262,592,390,360);assert(Touch::draft.p[21].x>0);
 press(460,154);assert(Touch::page==1);drag(1440,500,800,540);assert(Touch::draft.p[3].x>0);
 press(635,154);assert(Touch::page==2);drag(1460,520,974,523);assert(Touch::draft.p[2].x>0);
 press(1200,155);assert(!Touch::editing);
 Touch::current={};Touch::load("build");
 assert(Touch::current.fade[5]==10&&Touch::current.scale[5]==10);
 assert(Touch::current.p[21].x>0&&Touch::current.p[5].x>0);
 press(1000,770);press(940,153);assert(!Touch::draft.p[5].x);
 press(810,153);assert(Touch::current.p[5].x>0);
 press(550,770);assert(mode==MENU);
 gyroAvailable=true;
 press(230,709);assert(mode==SETTINGS);press(1080,535);press(1080,650);
 assert(toggleAim&&gyroEnabled);snap("build/options21.ppm");
 press(550,770);assert(mode==MENU);
 press(235,390);assert(Net::practice);
 press(301,372);press(477,763);assert(mode==PLAY&&Net::count()==10);
 press(974,523);assert(shopping);press(473,661);assert(Shop::local().owns(FRAG));press(1146,100);assert(!shopping);
 for(int j=0;j<501;j++)Net::tick(.01f);
 draw();snap("build/mobile.ppm");
 press(1271,521);assert(held[2]);draw();assert(held[2]);
 press(1271,521);assert(!held[2]);
 toggleAim=false;Touch::event(0,0,1271,521);draw();assert(held[2]);
 Touch::event(1,0,1271,521);draw();assert(!held[2]);
 float before=pl.yaw;tilt(.125f,0);draw();assert(pl.yaw>before+.04f);
 leftFire=false;Touch::event(0,4,90,90);assert(held[1]);Touch::event(1,4,90,90);assert(!held[1]);Touch::clear();leftFire=true;
 V p=pl.p;float oldYaw=pl.yaw;
 Touch::event(0,1,390,360);Touch::event(2,1,390,220);
 Touch::event(0,2,900,520);Touch::event(2,2,1030,550);
 Touch::event(0,3,840,540);draw();
 assert(held['W']&&held[1]&&pl.yaw>oldYaw&&ammo[0]==11);
 for(int j=0;j<22;j++)Net::tick(.01f);assert((pl.p-p).len()>.1);
 Touch::clear();press(520,65);assert(mode==PAUSED);press(770,313);assert(mode==PLAY);
 Net::lobby();assert(mode==LOBBY_SCREEN);Net::cancel();
 press(235,478);assert(mode==ROOMS);
 puts("GLES 3, menu, shop, simultaneous touch, aim, movement, shooting and pause passed");
}
