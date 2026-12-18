import re, subprocess as sp
from pathlib import Path
src=Path('src/gl.h').read_text().split('#define FUNC')[0]
externals=[line.split()[-1] for line in sp.check_output(['nm','-u','build/raznos.o']).decode().splitlines()]
# Link the shipping object with a small headless window and input test fixture.
procvars=[line.split()[-1] for line in sp.check_output(['nm','build/raznos.o']).decode().splitlines() if ' B gl' in line]
Path('build/rename').write_text(''.join(f'{name} winptr_{name}\n' for name in procvars)+''.join(f'{name} test_{name}\n' for name in externals))
sp.run(['objcopy','--redefine-syms=build/rename','build/raznos.o','build/fixture.o'],check=True)
f=open('build/fixture.cpp','w')
f.write('''#include <cstring>
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <cassert>
#include <sys/socket.h>
#include <fcntl.h>
#include <unistd.h>
#include <netinet/in.h>
using U=unsigned;using B=unsigned char;using I64=long long;using P=void*;
#define API extern "C" __attribute__((ms_abi))
API void start();
API void _ZN4Bind4loadEv();
extern "C" B _ZN4Bind5savedE[];
API double test_sin(double a){return sin(a);}
API double test_cos(double a){return cos(a);}
API double test_tan(double a){return tan(a);}
API double test_atan2(double a,double b){return atan2(a,b);}
API P test_memset(P p,int c,unsigned long long n){return memset(p,c,n);}
API P test_memcpy(P p,const void* q,unsigned long long n){return memcpy(p,q,n);}
extern "C" P eglGetDisplay(P),eglCreateContext(P,P,P,int*),eglCreatePbufferSurface(P,P,int*);
extern "C" int eglInitialize(P,int*,int*),eglBindAPI(U),eglChooseConfig(P,int*,P*,int,int*),eglMakeCurrent(P,P,P,P);
const int sw=1280,sh=720;
int frames=0;I64 clockMs=0;
int mouseX=sw/2,mouseY=sh/2;
bool roomBound,roomClosed,copied;
unsigned short clip[20];
API int test_WSAStartup(unsigned short version,P){return version!=0x202;}
API int test_GetIpAddrTable(U* t,U* size,int){
 assert(*size>=28);
 t[0]=1;t[1]=0x0901a8c0;t[6]=1u<<16;
 return 0;
}
API int test_BCryptGenRandom(P,B* dest,U n,U flags){
 assert(n==8&&flags==2);
 for(U i=0;i<n;++i)dest[i]=i+1;
 return 0;
}
API I64 test_socket(int family,int type,int proto){return socket(family,type,proto);}
API int test_ioctlsocket(I64 fd,U cmd,U* value){
 assert(cmd==0x8004667e&&*value==1);
 return fcntl(fd,F_SETFL,O_NONBLOCK);
}
API int test_bind(I64 fd,const sockaddr_in* a,int n){
 assert(n==16&&ntohs(a->sin_port)==38642&&ntohl(a->sin_addr.s_addr)==0xc0a80109);
 sockaddr_in local=*a;
 local.sin_addr.s_addr=htonl(INADDR_LOOPBACK);local.sin_port=0;
 roomBound=bind(fd,(sockaddr*)&local,n)==0;
 return roomBound?0:-1;
}
API int test_listen(I64 fd,int backlog){return listen(fd,backlog);}
API I64 test_accept(I64 fd,P,P){return accept(fd,nullptr,nullptr);}
API int test_closesocket(I64 fd){roomClosed=true;return close(fd);}
API P test_GlobalAlloc(U flags,I64 n){assert(flags==2&&n==sizeof(clip));return clip;}
API P test_GlobalLock(P mem){assert(mem==clip);return mem;}
API P test_SetClipboardData(U type,P mem){
 assert(type==13&&mem==clip&&clip[4]=='-'&&clip[9]=='-'&&clip[14]=='-'&&clip[18]&&clip[19]==0);
 copied=true;return mem;
}
API int test_MessageBoxA(P,const char* s,const char*,U){fprintf(stderr,"ERROR: %s\\n",s);return 1;}
API void test_ExitProcess(U code){assert(frames>=13&&roomBound&&roomClosed&&copied);puts("Window, local room, copy and close simulation completed");exit(code);}
API int test_QueryPerformanceFrequency(I64* p){*p=1000;return 1;}
API int test_QueryPerformanceCounter(I64* p){*p=clockMs;return 1;}
API int test_GetSystemMetrics(int k){return k?900:1600;}
API int test_GetClientRect(P,int* r){r[2]=sw;r[3]=sh;return 1;}
API int test_GetCursorPos(int* r){r[0]=mouseX;r[1]=mouseY;return 1;}
using Callback=I64(__attribute__((ms_abi)) *)(P,U,unsigned long long,I64);
Callback callback;
API int test_RegisterClassW(char* p){callback=*(Callback*)(p+8);return 1;}
API int test_PeekMessageW(P,P,U,U,U){return 0;}
API U test_waveOutOpen(P*,U,P,P,P,U){return 1;}
''')
funcs=re.findall(r'X\((\w+),(\w+)([^)]*)\)',src)
for t,n,ps in funcs:
 args=ps[1:].split(',') if ps else []
 f.write(f'extern "C" {t} gl{n}({ps[1:]});\n')
 decl=','.join(f'{a} a{i}' for i,a in enumerate(args))
 passed=','.join(f'a{i}' for i,a in enumerate(args))
 f.write(f'API {t} test_gl{n}({decl}){{return gl{n}({passed});}}\n')
f.write('API P test_wglGetProcAddress(const char* name){\n')
for t,n,ps in funcs:f.write(f' if(!strcmp(name,"gl{n}"))return (P)test_gl{n};\n')
f.write('return nullptr;}\n')
f.write('''
static B config[24];static bool wrote;
API int test_RegGetValueW(P,P,P,U,U*,P data,U* size){
 if(*size==4||!wrote)return 2;
 assert(*size==24);memcpy(data,config,24);return 0;
}
API int test_RegSetKeyValueW(P,P,P,U type,P data,U size){
 assert(type==3&&size==24);memcpy(config,data,size);wrote=true;
 assert(config[0]=='S'&&config[1]=='W'&&config[15]=='T');return 0;
}
API int test_SwapBuffers(P){
 static B pixels[sw*sh*3];
 glReadPixels(0,0,sw,sh,0x1907,0x1401,pixels);
 assert(!glGetError());
 char name[256];sprintf(name,"build/window%d.ppm",frames);
 FILE* f=fopen(name,"wb");fprintf(f,"P6\\n%d %d\\n255\\n",sw,sh);
 for(int y=sh-1;y>=0;y--)fwrite(pixels+sw*y*3,1,sw*3,f);
 fclose(f);
 clockMs+=55;
 auto click=[](int x,int y){
  mouseX=x*sh/900;mouseY=y*sh/900;
  callback(0,513,0,0);callback(0,514,0,0);
 };
 switch(frames++){
 case 0:callback(0,256,13,0);break;
 case 1:callback(0,257,13,0);callback(0,256,'W',0);break;
 case 2:callback(0,513,0,0);break;
 case 4:callback(0,514,0,0);callback(0,256,27,0);break;
 case 5:callback(0,257,27,0);callback(0,256,27,0);break;
 case 6:callback(0,257,27,0);callback(0,256,27,0);break;
 case 7:callback(0,257,27,0);click(805,615);break;
 case 8:click(235,478);break;
 case 9:callback(0,256,'R',0);callback(0,257,'R',0);click(987,741);break;
 case 10:click(1055,226);break;
 case 11:click(1003,732);break;
 case 12:callback(0,256,27,0);callback(0,257,27,0);break;
 case 22:click(780,490);break;
 case 23:click(431,170);break;
 case 24:callback(0,256,'S',0);callback(0,257,'S',0);break;
 case 25:click(950,309);break;
 case 26:callback(0,256,'T',0);callback(0,257,'T',0);break;
 case 27:click(1160,810);break;
 case 28:assert(wrote);
 memset(_ZN4Bind5savedE,0,24);_ZN4Bind4loadEv();
 assert(!memcmp(config,_ZN4Bind5savedE,24));callback(0,16,0,0);break;
 }
 return 1;
}
int main(){
 setenv("EGL_PLATFORM","surfaceless",1);P disp=eglGetDisplay(0);int a,b;
 assert(eglInitialize(disp,&a,&b));
 eglBindAPI(0x30a2);
 int cfg[]={0x3033,1,0x3024,8,0x3023,8,0x3022,8,0x3025,24,0x3040,8,0x3038};
 int attr[]={0x3057,sw,0x3056,sh,0x3038};P conf;int n;
 assert(eglChooseConfig(disp,cfg,&conf,1,&n)&&n);
 P surf=eglCreatePbufferSurface(disp,conf,attr);
 P ctx=eglCreateContext(disp,conf,0,0);
 assert(eglMakeCurrent(disp,surf,surf,ctx));start();
}
''')
f.close()
content=Path('build/fixture.cpp').read_text()
with open('build/fixture.cpp','a') as f:
 for n in externals:
  if 'test_'+n+'(' not in content:f.write('API I64 test_'+n+'(){return 1;}\n')
sp.run('g++ -O2 -o build/fixture build/fixture.cpp build/fixture.o -l:libEGL.so.1 -l:libGL.so.1'.split(),check=True)
sp.run('./build/fixture',check=True)
