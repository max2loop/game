#pragma once
using U=unsigned;
using B=unsigned char;
using I64=long long;
using Size=unsigned long long;
#ifdef WIN
extern "C" double sin(double),cos(double),atan2(double,double),tan(double),pow(double,double);
extern "C" void* memset(void*,int,Size);
extern "C" void* memcpy(void*,const void*,Size);
#else
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#endif
constexpr float PI=3.14159265f, TAU=6.28318531f;
inline float sn(float t){return sin(t);}
inline float cs(float t){return cos(t);}
inline float sq(float x){return x*x;}
inline float root(float x){return __builtin_sqrtf(x);}
inline float ab(float x){return x<0?-x:x;}
inline float mn(float x,float y){return x<y?x:y;}
inline float mx(float x,float y){return x>y?x:y;}
inline float cut(float x,float lo=0,float hi=1){return x<lo?lo:x>hi?hi:x;}
inline float lerp(float a,float b,float t){return a+(b-a)*t;}
inline int fl(float x){int i=(int)x;return i-(i>x);}
inline int iabs(int x){return x<0?-x:x;}
inline float wrap(float x){return x-TAU*fl((x+PI)/TAU);}
U seed=145;
U rnd(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
int ri(int n){return rnd()%n;}
float rf(){return (rnd()&65535)/65536.f;}
float rr(float range=1){return (rf()*2-1)*range;}
U hash(U n){n=(n^(n>>16))*0x7feb352du;n=(n^(n>>15))*0x846ca68bu;return n^(n>>16);}
struct V{
 float x,y,z;
 V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
 V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
 V operator-()const{return {-x,-y,-z};}
 V operator*(float a)const{return {x*a,y*a,z*a};}
 V operator/(float a)const{return *this*(1/a);}
 V& operator+=(V a){return *this=*this+a;}
 V& operator-=(V a){return *this=*this-a;}
 V& operator*=(float s){return *this=*this*s;}
 float len2()const{return x*x+y*y+z*z;}
 float len()const{return root(len2());}
 V unit()const{return *this/mx(.00001f,len());}
};
V xyz(float x,float y,float z){return{x,y,z};}
V uni(float d){return {d,d,d};}
V noise(float f=1){return {rr(f),rr(f),rr(f)};}
V rgb(U c){return {(c>>16)/255.f,((c>>8)&255)/255.f,(c&255)/255.f};}
V mix(V a,V b,float t){return a+(b-a)*t;}
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
V flat(V a){return {a.x,0,a.z};}
V pos(int x,int y,int z){return {x+.5f,y+.5f,z+.5f};}
constexpr V up={0,1,0},east={1,0,0},south={0,0,1};
V front(float yaw,float pitch=0){return {sn(yaw)*cs(pitch),sn(pitch),-cs(yaw)*cs(pitch)};}
V side(float yaw){return {cs(yaw),0,sn(yaw)};}
struct Frame{
 V p,x,y,z;
 V dir(V d)const{return x*d.x+y*d.y+z*d.z;}
 V at(V a)const{return p+dir(a);}
 Frame local(V a)const{return {at(a),x,y,z};}
 Frame pitch(float a)const{return {p,x,y*cs(a)+z*sn(a),z*cs(a)-y*sn(a)};}
 Frame yaw(float a)const{return {p,x*cs(a)+z*sn(a),y,z*cs(a)-x*sn(a)};}
 Frame roll(float a)const{return {p,x*cs(a)+y*sn(a),y*cs(a)-x*sn(a),z};}
};
Frame frame(V p={},float yaw=0,float pitch=0){V x=side(yaw),z=-front(yaw,pitch);return {p,x,cross(z,x),z};}
struct M{float a[16];};
M camera(Frame c,float vfov,float aspect,float n,float f){
 float h=1.f/tan(vfov*.5f),w=h/aspect,q=(n+f)/(n-f),l=2*n*f/(n-f);
 V a=c.x*w,b=c.y*h,d=c.z*q;
 return {{a.x,b.x,d.x,-c.z.x,a.y,b.y,d.y,-c.z.y,a.z,b.z,d.z,-c.z.z,-dot(a,c.p),-dot(b,c.p),l-dot(d,c.p),dot(c.z,c.p)}};
}
M lightCamera(V sun,V center,float r){
 V a=cross(up,sun).unit()/r,b=cross(sun,a),d=sun*(-1.f/290);
 return {{a.x,b.x,d.x,0,a.y,b.y,d.y,0,a.z,b.z,d.z,0,-dot(a,center),-dot(b,center),-dot(d,center),1}};
}
int sw=1280,sh=720;
float W=1600,H=900,mxUI,myUI;
bool held[256],tap[256],click,focused=true,quit=false,locked=false,full=false;
float mdx,mdy; int wheel;
void capture(bool on);
void fullscreen();
void fatal(const char* txt);
enum State{MENU,PLAY,PAUSED,HOW,SETTINGS,FINISHED,ROOMS,LOBBY_SCREEN};
State mode=MENU,backTo=MENU;
float sens=1,volume=.6f,fov=75,tm,gameTime;
bool shopping,toggleAim,aimLatch;
#ifdef MOBILE
bool gyroAvailable,gyroEnabled;
float gyroGain=1;
void tilt(float dx,float dy){
 if(gyroAvailable&&gyroEnabled&&mode==PLAY&&!shopping){
  mdx+=dx*gyroGain/.00205f;mdy+=dy*gyroGain/.00205f;
 }
}
#endif
bool shadows=true,showMap=true,showFPS=false;
int fps,score;
V eye,sun;
Frame view;
float lens;
bool challenge;
float remain;
char numberBuf[24][16]; int numberId;
const char* num(int n,int width=1){
 char* b=numberBuf[(numberId++)%24]+15;*b=0;do{*--b='0'+n%10;n/=10;}while(--width>0||n);return b;
}

namespace Net{
bool hosting,playing;
int activeSlot;
bool occupied(int car);
void record(int cell);
void effect(int kind,V p,V q);
void drawPlayers();
V cameraOffset,lookOffset;
}

bool rooftop=false;
constexpr int DECK=36;
int soloHP=100;
float soloSpawn,soloFlash;
namespace Net {
enum Rule{FREE,PLANT,DUO,DM};
int rule,mapId;
bool practice;
bool roundMode(){return rule==PLANT||rule==DUO;}
const char* title(int r){return r==FREE?"Песочница":r==PLANT?"Закладка бомбы":r==DUO?"Напарники":"Бой насмерть";}
const char* level(){return mapId?"Высота 47":"Северный район";}
V roofSite(int i){float d=i?1.f:-1.f;return {36*d,DECK,29*d};}
V site(int i){return rooftop?roofSite(i):V{i?34.f:-34.f,1,0};}
int sites(){return rule==DUO?1:rule==PLANT?2:0;}
bool dead();
void blastDamage(V p,float size,int owner);
void landing(float velocity);
bool spectator();
void drawObjective();
}

enum Item{SIDEARM,AUTO,RPG,KNIFE,FRAG,FLASHBANG,FIRE,SMOKE};
constexpr int starter=(1<<SIDEARM)|(1<<KNIFE);
constexpr int prices[]={0,2000,3800,0,300,200,500,300};
constexpr int maxCash=16000;
struct Wallet{
 int cash,items;float buy,blind;
 bool owns(int id)const{return U(id)<8&&(items&(1<<id));}
 void earn(int value){cash=cash+value>maxCash?maxCash:cash+value;}
 bool acquire(int id){
  if(U(id)>=8)return false;
  if(owns(id))return true;
  if(cash<prices[id])return false;
  cash-=prices[id];items|=1<<id;return true;
 }
};
Wallet soloKit;
namespace Net{ Wallet& bag(int i); }
Wallet& equipment(){return Net::playing?Net::bag(Net::activeSlot):soloKit;}
