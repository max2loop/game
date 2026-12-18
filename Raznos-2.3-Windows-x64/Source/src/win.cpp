#include "ui.h"
using P=void*;
using Str=const wchar_t*;
using Proc=I64(*)(P,U,Size,I64);
struct Point{int x,y;};
struct Rect{int x,y,r,b;};
struct WindowClass{
 U style;Proc callback;int clsExtra,wndExtra;P instance,icon,cursor,background;Str menu,name;
};
struct Msg{P wnd;U msg;Size w;I64 l;U timestamp;Point pt;U priv;};
struct PixelFormat{unsigned short size,version; U flags;B pixel,bits,red,rs,green,gs,blue,bs,alpha,as,acc,ar,ag,ab,aa,depth,stencil,aux,layer,res;U layerMask,visible,damage;};
struct WaveFormat{unsigned short format,channels;U rate,bytes;unsigned short align,bits,extra;};
struct WaveBuf{short* data;U length,recorded;Size user;volatile U flags;U loops;P next;Size reserved;};
static_assert(sizeof(WindowClass)==72&&sizeof(Msg)==48&&sizeof(PixelFormat)==40&&sizeof(WaveBuf)==48);
extern "C" {
P GetModuleHandleW(Str);
void ExitProcess(U) __attribute__((noreturn));
void Sleep(U);
int QueryPerformanceCounter(I64*);
int QueryPerformanceFrequency(I64*);
int SetProcessDPIAware();
int GetSystemMetrics(int);
int MessageBoxA(P,const char*,const char*,U);
unsigned short RegisterClassW(const WindowClass*);
P CreateWindowExW(U,Str,Str,U,int,int,int,int,P,P,P,P);
P LoadCursorW(P,Str);
P CreateIcon(P,int,int,B,B,const B*,const B*);
P GetDC(P);
I64 DefWindowProcW(P,U,Size,I64);
int PeekMessageW(Msg*,P,U,U,U);
int TranslateMessage(const Msg*);
I64 DispatchMessageW(const Msg*);
int GetClientRect(P,Rect*);
int GetWindowRect(P,Rect*);
int AdjustWindowRect(Rect*,U,int);
int GetCursorPos(Point*);
int ClientToScreen(P,Point*);
int ScreenToClient(P,Point*);
int SetCursorPos(int,int);
int ShowCursor(int);
int SetWindowPos(P,P,int,int,int,int,U);
I64 SetWindowLongPtrW(P,int,I64);
int ChoosePixelFormat(P,const PixelFormat*);
int SetPixelFormat(P,int,const PixelFormat*);
int SwapBuffers(P);
P wglCreateContext(P);
int wglMakeCurrent(P,P);
P wglGetProcAddress(const char*);
U waveOutOpen(P*,U,const WaveFormat*,Size,Size,U);
U waveOutPrepareHeader(P,WaveBuf*,U);
U waveOutWrite(P,WaveBuf*,U);
}
P hwnd,dc,device;Rect prevRect;
void fatal(const char* txt){MessageBoxA(hwnd,txt,"Raznos | Error",0x10);ExitProcess(1);}
Point middle(){
 Point pt={sw/2,sh/2};ClientToScreen(hwnd,&pt);return pt;
}
void capture(bool on){
 if(locked==on)return;
 locked=on;ShowCursor(!on);Point a=middle();SetCursorPos(a.x,a.y);
}
void fullscreen(){
 full=!full;
 if(full)GetWindowRect(hwnd,&prevRect);
 SetWindowLongPtrW(hwnd,-16,full?0x90000000u:0x10cf0000u);
 Rect r=full?Rect{0,0,GetSystemMetrics(0),GetSystemMetrics(1)}:prevRect;
 SetWindowPos(hwnd,0,r.x,r.y,r.r-r.x,r.b-r.y,0x24);
}
void key(int k,bool state){Bind::input(k,state);}
I64 windowProc(P wnd,U msg,Size w,I64 l){
 switch(msg){
 case 0x10:case 2:quit=true;return 0;
 case 7:focused=true;break;
 case 8:memset(Bind::down,0,256);focused=false;pauseGame();memset(held,0,sizeof(held));memset(tap,0,sizeof(tap));break;
 case 0x104:case 0x105:if(w==121){key(121,msg==0x104);return 0;}break;
 case 0x100:if(!((l>>30)&1)||w==8)Net::typing((int)w);key((int)w,true);return 0;
 case 0x101:key((int)w,false);return 0;
 case 0x201:case 0x202:key(1,msg==0x201);return 0;
 case 0x204:case 0x205:key(2,msg==0x204);return 0;
 case 0x207:case 0x208:key(4,msg==0x207);return 0;
 case 0x20b:case 0x20c:key((w>>16)==1?5:6,msg==0x20b);return 1;
 case 0x20a:wheel=(short)(w>>16);return 0;
 case 0x14:return 1;
 }
 return DefWindowProcW(wnd,msg,w,l);
}
P gameIcon(P app){
 static U c[32*32];static B mask[128];
 for(int y=0;y<32;y++)for(int x=0;x<32;x++){
  int a=x-(y-8)/4;
  c[y*32+x]=(y>=7&&y<=24&&a>=5&&a<26&&(a-5)%7<5)?0xffffac27:0xff14212c;
 }
 return CreateIcon(app,32,32,1,32,mask,(B*)c);
}
void window(){
 SetProcessDPIAware();
 P inst=GetModuleHandleW(nullptr);WindowClass wc={0x23,windowProc,0,0,inst,gameIcon(inst),LoadCursorW(0,(Str)32512),0,0,L"RaznosGame"};
 if(!RegisterClassW(&wc))fatal("Unable to create the game window.");
 int dx=GetSystemMetrics(0),dy=GetSystemMetrics(1);
 sw=mn(1600,mn(dx*.9f,dy*1.48f));sh=sw*9/16;
 Rect r={0,0,sw,sh};AdjustWindowRect(&r,0xcf0000,0);
 int w=r.r-r.x,h=r.b-r.y;
 hwnd=CreateWindowExW(0,wc.name,L"РАЗНОС",0x10cf0000,(dx-w)/2,(dy-h)/2,w,h,nullptr,nullptr,inst,nullptr);
 if(!hwnd)fatal("Unable to start window.");
 Net::windowHandle=hwnd;
 dc=GetDC(hwnd);
 PixelFormat pf={};pf.size=40;pf.version=1;pf.flags=0x25;pf.bits=32;pf.depth=24;
 int fmt=ChoosePixelFormat(dc,&pf);
 if(!fmt||!SetPixelFormat(dc,fmt,&pf)||!wglMakeCurrent(dc,wglCreateContext(dc)))fatal("OpenGL 3.3 or later is required. Check your graphics driver.");
 #define GLPROC(t,n,...) gl##n=(decltype(gl##n))wglGetProcAddress("gl" #n);if((Size)gl##n<4||(Size)gl##n==~Size(0))fatal("OpenGL 3.3 required: gl" #n);
 API3(GLPROC)
 auto interval=(int(*)(int))wglGetProcAddress("wglSwapIntervalEXT");if(Size(interval)>3&&Size(interval)!=~Size(0))interval(1);
}
constexpr int BFR=768,BUFS=4;
WaveBuf wb[BUFS];short samples[BUFS][BFR];
void audioInit(){
 WaveFormat f={1,1,44100,88200,2,16,0};
 if(waveOutOpen(&device,~0u,&f,0,0,0)){device=0;return;}
 for(int j=0;j<BUFS;j++){
  wb[j].data=samples[j];wb[j].length=2*BFR;
  if(waveOutPrepareHeader(device,wb+j,sizeof(WaveBuf))){device=0;return;}
 }
}
void audioUpdate(){
 if(!device)return;
 static int j=0;
 for(int k=0;k<BUFS;k++){
  if(wb[j].flags&16)break;
  mixSound(samples[j],BFR);waveOutWrite(device,wb+j,sizeof(WaveBuf));j=(j+1)%BUFS;
 }
}
extern "C" void start(){
 Bind::load();window();startRender();initUI();reset(false);audioInit();
 I64 freq,t,prev;QueryPerformanceFrequency(&freq);QueryPerformanceCounter(&prev);float timer=0;int ct=0;
 while(!quit){
  Msg msg;
  while(PeekMessageW(&msg,0,0,0,1)){
   if(msg.msg==18)quit=true;
   TranslateMessage(&msg);DispatchMessageW(&msg);
  }
  if(quit)break;
  Rect r;GetClientRect(hwnd,&r);
  if(r.r<32||r.b<32||!focused){
   if(Net::session){
    Sleep(12);QueryPerformanceCounter(&t);float dt=cut((t-prev)/(double)freq,0,.075);prev=t;
    Net::poll(dt);int steps=1+int(dt*75);for(int i=0;i<steps;i++)Net::tick(dt/steps);Net::flush();
   }else{Sleep(36);QueryPerformanceCounter(&prev);}
   continue;
  }
  sw=r.r;sh=r.b;
  Point m;GetCursorPos(&m);
  if(locked){
   Point center=middle();mdx=m.x-center.x;mdy=m.y-center.y;
   if(mdx||mdy)SetCursorPos(center.x,center.y);
  }else{
   ScreenToClient(hwnd,&m);mxUI=m.x*900.f/sh;myUI=m.y*900.f/sh;
  }
  QueryPerformanceCounter(&t);float dt=(t-prev)/(double)freq;prev=t;
  timer+=dt;ct++;if(timer>=.5f){fps=int(ct/timer+.5);timer=0;ct=0;}
  stepFrame(cut(dt,.0001,.075));audioUpdate();SwapBuffers(dc);
  if(dt<.003f)Sleep(1);
 }
 Net::stop();capture(false);ExitProcess(0);
}
