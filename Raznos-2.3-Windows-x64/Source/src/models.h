#pragma once
#include "city.h"
float carDrop[6],carFall[6],carTilt[6];
float trainX=12,trainV=19,trainWait;bool derailed,freight;int trainBroken;
constexpr U dark=0x202732,rubber=0x171c24,chrome=0xc4cad0,amber=0xff952d;
#include "ragdoll.h"
void autoModel(Car a){
 Frame f=frame(a.p+up*(ab(sn(a.roll))*.62f+mx(0,-cs(a.roll))*1.02f),a.yaw).roll(a.roll);U c=a.hp<=0?0x493d39:a.paint;
 bool van=a.van;
 box(f,{0,1.18,0},{3.95,1.26,8.35},c);
 box(f,{0,.7,0},{4.1,.38,8.56},dark);
 box(f,{0,1.9,-2.98},{3.92,.34,2.1},c);
 box(f,{0,1.49,-4.21},{1.6,.59,.13},dark);
 box(f,{0,1.08,-4.34},{1.12,.34,.06},white);
 box(f,{0,1.08,4.32},{1.1,.38,.07},white);
 if(a.hp>0){
  box(f,{0,2.5,.4},{3.58,1.52,4.8},0x214054);
  box(f,{0,3.32,.4},{3.7,.28,4.95},c);
  if(van){box(f,{0,2.99,1.78},{3.86,2.68,4.9},0xe7dec8);box(f,{0,2.42,1.8},{3.91,.54,4.96},c);}
  for(int s=-1;s<=1;s+=2){
   for(int i=0;i<3;i++)box(f,{s*1.76,2.59,-1.92+i*2.32},{.21,1.45,.18},c);
   box(f,{s*2.05,2.33,-1.68},{.6,.3,.3},dark);
   box(f,{s*1.32,1.49,-4.22},{.96,.5,.16},0xffedb5,1);
   box(f,{s*1.38,1.48,4.21},{1,.44,.17},0xeb3722,.7);
   box(f,{s*1.99,1.55,-.16},{.09,.12,.58},chrome);
  }
 }
 for(int s=-1;s<=1;s+=2)for(int e=-1;e<=1;e+=2){
  Frame g=f.local({s*1.91,.77,e*2.73}).pitch(a.speed?tm*a.speed*.8f:0);
  for(int i=0;i<3;i++)box(g.pitch(i*PI/6),{},{.5,1.52,.88},rubber);
  box(g,{s*.26,0,0},{.08,.82,.82},0x9ca5ac);box(g,{s*.32,0,0},{.08,.44,.44},dark);
 }
}
void trainModel(){
 for(int i=0;i<6;i++){
  V p={trainX-i*23,13-carDrop[i],RAIL+.5f};
  Frame f=frame(p,PI*.5f).pitch(carTilt[i]);
  if(derailed&&i>=trainBroken-1&&i<=trainBroken+1)f=f.roll(.16f*(2-(i==trainBroken))).yaw(.09);
  U paint=i==0?0xea5526:i==trainBroken&&derailed?0x634237:0x107f90;
  box(f,{0,1,0},{5.25,1.24,22.94},dark);
  for(int s=-1;s<=1;s+=2)for(int k=0;k<2;k++)for(int b=-1;b<=1;b+=2)box(f,{2.61*s,.78,b*(6+2*k)},{.46,1.43,1.6},0x36434a);
  if(i&&freight){
   U cargo[]={0x3f657a,0xc3532f,0x297979,0xdda744,0x3c617f,0x9b4537};
   box(f,{0,3.98,0},{5.87,4.81,21.8},cargo[i]);
   for(int s=-1;s<=1;s+=2){
    for(int k=-10;k<=10;k++)box(f,{s*2.97,4,float(k)},{.14,4.63,.24},shade(cargo[i],.8));
    for(int k=0;k<2;k++)box(f,{0,1.71f+k*4.62f,s*10.86f},{6,.27,.25},steel&0xffffff);
    box(f,{s*3.072,4,0},{.08,1.35,5.86},0xf5ebd2);
    for(int k=0;k<3;k++)box(f,{s*3.13,4,-1.7f+k*1.65f},{.06,.87,.75},cargo[i]);
   }
   continue;
  }
  box(f,{0,2.62,0},{6,2.54,22.36},paint);
  box(f,{0,4.78,0},{5.94,2.6,22.25},0xece2c7);
  box(f,{0,6.32,0},{6.06,.65,22.46},0x586874);
  box(f,{0,3.24,0},{6.08,.38,22.47},i?0xf9aa38:0xffffff);
  for(int k=0;k<2;k++)box(f,{0,6.87,4-k*8},{3.78,.65,4.6},0x899093);
  for(int s=-1;s<=1;s+=2){
   for(int k=0;k<6;k++)box(f,{s*2.98,4.9,-9.03+3.51*k},{.1,1.87,2.85},i?0x254058:k<2?0x1d343e:paint);
   if(i){box(f,{s*3.04,3.75,8.85},{.1,4.36,2.85},0xe9b84e);box(f,{s*3.11,4.57,8.85},{.1,2.05,1.72},0x374555);}
   else{
    for(int k=0;k<7;k++)box(f,{s*3.08,4.8,-1+k*1.35},{.13,1.39,.6},dark);
    box(f,{s*1.36,4.89,-11.23},{2.5,1.93,.19},0x1b3d4d);
    box(f,{s*1.8,2.51,-11.31},{1.25,.78,.28},0xffecba,1);
   }
  }
  if(!i){box(f,{0,1.05,-11.5},{5.82,.77,.53},0xf3ab2c);box(f,{0,6.28,-11.24},{1.08,.46,.24},white,1);}
 }
}
// The same articulated frames drive the visible mesh and weapon collision.
struct Pose{Frame torso,head,legs[2],arms[2];};
Pose pose(const Person& a){
 float t=a.fall,bend=t*(1-t)*4,land=t*t*(3-2*t);
 float yaw=a.down?a.fallStartYaw+wrap(a.fallYaw-a.fallStartYaw)*cut(t*1.52f):a.yaw;
 float angle=land*PI*.5f;
 Frame feet=frame(a.p+up*(.36f*sn(angle)),yaw,angle);
 Frame body=feet.local({0,1.41f,0}).pitch(-.31f*bend).local({0,-1.41f,0});
 float walk=sn(a.stride)*.62f*(1-cut(t*2.7f));
 float pain=cut(a.pain*2);
 if(a.wound==2||a.wound==3)body=body.local({0,1.4,0}).pitch(-.48f*pain).roll((a.wound==2?1:-1)*.19f*pain).local({0,-1.4,0});
 else if(pain>0)body=body.local({0,1.4,0}).pitch(-.24f*pain).local({0,-1.4,0});
 Pose r={};r.torso=body;r.head=body.local({0,3.11f,-.03f-.14f*land}).pitch(-.18f*bend);
 for(int j=0;j<2;j++){
  float s=j?1:-1;
  r.legs[j]=feet.local({s*.27f,1.41f,0}).pitch(walk*s*(a.wound==2+j?1-.69f*pain:1)+.23f*bend).roll(s*.105f*land);
  float raise=a.down?(.89f+.13f*s)*bend:(a.panic>0?1:0);
  r.arms[j]=body.local({s*.67f,2.58f,0}).roll(s*(.55f*land+.54f*bend)).pitch(-s*walk+raise);
 }
 return r;
}
void npc(const Person& a){
 if(a.down){fallen[&a-people].draw(a.color,false);return;}
 Pose r=pose(a);
 if(a.burn>0){
  float fade=cut(a.burn*3);
  for(int j=0;j<14;j++){
   float t=gameTime*3.1f+j*.613f;t-=fl(t);
   float ang=j*2.39f;
   V q=a.p+up*(.75f+2.5f*t)+side(ang)*(.58f-.25f*t)-front(a.yaw)*t*.91f;
   cube(q,xyz(.32f,.68f,.32f)*((1-t*.76f)*fade),j%3?0xff651a:0xffda49,1);
  }
 }
 U hair=(a.color%3)?0x453531:0xd9a044,skin=0xe6a16c;
 box(r.torso,{0,2.02,0},{1.02,1.36,.63},a.color);
 box(r.head,{},{.88,.94,.85},skin);
 box(r.head,{0,.46,.03},{.97,.34,.93},hair);box(r.head,{0,.10,.41},{.93,.68,.27},hair);
 for(int j=0;j<2;j++){
  int s=j?1:-1;
  box(r.head,{.22f*s,.02,-.437},{.12,.15,.06},dark);
  Frame leg=r.legs[j],arm=r.arms[j];
  box(leg,{0,-.58,0},{.43,1.22,.5},0x2d4556);box(leg,{0,-1.21,-.08},{.47,.34,.72},dark);
  if(a.pain>0&&(a.wound==2+j||a.wound==5-j||(a.wound<2&&j==0))){
   V target=a.wound==2+j?leg.at({0,-.27,-.23}):a.wound>=4?r.torso.at({-s*.59f,2.25f,-.21f}):r.torso.at({.1f,1.92f,-.34f});
   V elbow=mix(arm.p,target,.5f)+r.torso.dir({.19f*s,-.14f,-.31f});
   rod(arm.p,elbow,.37,a.color);rod(elbow,target,.33,a.color);cube(target,uni(.36),skin);continue;
  }
  box(arm,{0,-.42,0},{.35,1.07,.49},a.color);box(arm,{0,-1,0},{.36,.39,.45},skin);
 }
}
#include "roof.h"
void details(){
 if(rooftop){skyline();return;}
 for(int i=0;i<propN;i++){
  Prop a=props[i];Frame f=frame(a.p,a.yaw);
  if(a.type==1){
   if(!at(a.p))continue;
   for(int d=-1;d<=1;d+=2){
    bool green=(int(gameTime/7)%2)==0;
    for(int j=0;j<3;j++){
     bool on=j==(green?2:0);box(f,{0,2.15f-1.42f*j,d*.59f},{1.08,1.03,.22},on?(j?0x5cf281:0xff422b):0x352f2d,on);
     box(f,{0,2.81f-1.42f*j,d*.74f},{1.33,.16,.53},dark);
    }
   }
  }else{
   for(int s=-1;s<=1;s+=2)box(f,{s*1.55,.07,0},{.31,1.2,1.1},dark);
   box(f,{0,.68,0},{4.56,.31,1.29},0x98603d);box(f,{0,1.37,.61},{4.56,.91,.26},0xb37744);
  }
 }
 for(int i=0;i<carN;i++)autoModel(cars[i]);
 for(int i=0;i<peopleN;i++)npc(people[i]);
 trainModel();
 // A distant belt of towers and stepped hills beyond the playable area.
 for(int i=0;i<164;i++){
  float a=i*TAU/164;U k=hash(i+55);
  V p=front(a)*(260+(k%75));float h=20+(k/74)%80;
  cube(p+up*(h*.5f-3),{22,h,22},0x6a8292);
  if(k%2)cube(p+up*(h-2),{15,10,14},0x536e7b);
  cube(front(a)*360,{45,float(110+(k%107)),43},0x608498);
 }
 for(int x=-160;x<=160;x+=80){
  for(int s=-1;s<=1;s+=2){
   V a=xyz(x,1,s*188);Frame f=frame(a),other=frame({a.z,1,a.x});
   for(int k=-3;k<=3;k++){
    box(f,{3.f*k,1.7,0},{2.96,.84,.22},k%2?white:0xb73b21);
    box(other,{0,1.7,3.f*k},{.22,.84,2.96},k%2?white:0xb73b21);
   }
  }
 }
 if(challenge)for(auto& t:targets)if(!t.gone){
  Frame f=frame(t.p).yaw(tm*1.5);
  box(f,{0,1,0},{3,6,3},0xeb5713,.9);
  for(int j=-1;j<=1;j++)box(f,{0,float(1+j),0},{3.2,.26,3.2},white,1);
 }
}
