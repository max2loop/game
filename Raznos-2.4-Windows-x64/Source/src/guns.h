#pragma once
#include "game.h"
void weaponView(){
 if((Net::playing?Net::dead():!soloHP)||driving>=0||mode==ROOMS||mode==LOBBY_SCREEN||mode==MENU||((mode==SETTINGS||mode==HOW)&&backTo==MENU))return;
 nb=0;
 float rel=weapon!=KNIFE&&reload>0?sn(PI*reload/reloadSecs[weapon]):0;
 float drop=swapAnim*swapAnim*5+rel*.13f+sprint*.09f;
 float bob=sn(pl.step)*walkAmt*(1-.82f*aim);
 float dx=weapon==2?.295f:.241f;
 float dy=weapon==2?.233f:weapon==1?.207f:.183f;
 float height=weapon==2?.175f:weapon==1?.124f:.079f;
 Frame f=frame({dx*(1-aim)+.013f*bob,-lerp(dy,height,aim)-drop+.009f*ab(bob)+.0027f*sn(tm*2.8f),-.48f+kick*.063f+rel*.065f-.078f*aim},-.087f*(1-aim)-.14f*rel-.38f*sprint,kick*.079f-.26f*rel-swapAnim).roll(-.58f*rel-.095f*bob);
 constexpr U gun=0x323d49,edge=0x566373,black=0x1b222a,accent=0xe98029,glove=0x272d31,sleeve=0x706447;
 V muzzle={};
 auto b=[&](float x,float y,float z,float w,float h,float d,U c){box(f,{x,y,z},{w,h,d},c);};
 auto tube=[&](float y,float z,float radius,float len,U c){for(int i=0;i<4;i++)box(f.local({0,y,z}).roll(i*PI/4),{},{radius*2,radius*.832f,len},c);};
 auto hand=[&](V p,float a){
  Frame g=f.local(p).pitch(a);box(g,{0,-.074,.12},{.129,.134,.32},sleeve);
  box(g,{0,-.063,.004},{.132,.128,.088},black);box(g,{0,-.035,-.054},{.116,.13,.115},glove);
  for(int j=0;j<4;j++)box(g,{-.033f,.016f,-.104f+.027f*j},{.075,.066,.023},0x434945);
  box(g,{.058,.01,-.058},{.036,.049,.097},0x353c3b);
 };
 if(throwing.id){
  float t=throwing.power;
  f=frame({.215f+.065f*t,-.175f-drop+.056f*t,-.51f+.085f*t},-.2f,.15f).roll(-.16f);
  hand({.015f,-.044f,.054f},.45f);
  U paint=grenadeColor[throwing.id-4];
  b(0,0,-.078,.115,.155,.112,gun);
  b(0,.039,-.078,.119,.046,.117,paint);
  b(0,.09,-.078,.07,.045,.072,edge);
  b(.053,.042,-.078,.018,.138,.034,black);
  float pull=throwing.pulled?cut(t*6):0;
  if(pull<1){
   float x=-.063f-.26f*pull;
   for(int j=0;j<10;j++){float a=j*TAU/10;
    box(f.local({x+.022f*cs(a),.092f+.022f*sn(a),-.068f}).roll(a),{},{.006,.017,.007},0xd8d9c7);
   }
   if(throwing.pulled)hand({x-.046f,.059f-.14f*pull,.011f},.32f);
  }
 }else if(weapon==KNIFE){
  float t=1-kick,slash=sn(PI*t);
  f=frame({.219f-.354f*slash,-.205f-drop+.126f*slash+.012f*bob,-.49f-.16f*slash},
          -.59f+slash*1.52f,.37f-.38f*slash).roll(-.36f+slash*1.12f);
  hand({.01f,-.044f,.017f},.6f);
  b(0,0,0,.066,.074,.26,black);
  for(int j=0;j<6;j++)b(0,0,.097f-.036f*j,.071,.081,.013,edge);
  b(0,0,.134,.072,.077,.022,accent);
  b(0,.008,-.137,.075,.166,.029,black);b(0,0,-.155,.06,.122,.016,accent);
  for(int j=0;j<18;j++){
   float w=1-cut((j-10)*.113f),z=-.171f-.016f*j,h=.105f*w;
   b(0,.05f-h*.5f,z,.023,h,.0163,0x829eaa);
   b(0,.054f-h,z,.026,.014f*w,.0163,0xd3e0e5);
   if(j<12)b(.012f,.026,z,.003,.012,.0163,0x394857);
  }
  f=frame({-.3f,.03f*slash-.253f-drop,-.54f},.3,.22).roll(.29);hand({0,0,0},.36f);
 }else if(weapon==0){
  hand({.006,-.085,.06},.67);
  hand({-.077f,-.098f-rel*.23f,.017},.52f);
  box(f.local({0,-.101,.073}).pitch(.21),{},{.084,.205,.107},black);
  b(0,-.028,-.033,.092,.063,.331,gun);
  b(0,.014,-.028f+kick*.04f,.087,.07,.337,edge);
  b(0,.051,-.032f+kick*.04f,.074,.009,.336,gun);
  b(0,-.018,.132,.087,.024,.044,accent);
  for(int i=0;i<6;i++)b(0,.02,.034f+i*.014f+kick*.04f,.089,.056,.006,gun);
  b(0,.059,-.17,.012,.014,.025,black);
  for(int i=-1;i<=1;i+=2)b(.023f*i,.063,.084,.019,.019,.034,black);
  tube(.01,-.205,.023,.043,black);muzzle={0,.01,-.24};
 }else if(weapon==1){
  hand({.016,-.11,.168},.71);hand({-.065f,-.085f-rel*.17f,-.278f+rel*.28f},.47);
  b(0,0,.053,.107,.116,.416,gun);b(0,.036,.055,.113,.044,.409,edge);
  b(0,-.023,.278,.102,.127,.117,black);
  b(0,-.021,.336,.089,.095,.006,gun);
  b(0,-.062,.081,.099,.034,.36,black);
  b(0,.003,-.276,.097,.097,.3,0x96643a);
  b(0,.046,-.27,.094,.035,.317,gun);
  for(int i=0;i<13;i++)b(0,.069,-.353f+.043f*i,.106,.014,.022,black);
  for(int i=0;i<6;i++)b(0,.003,-.188f-.037f*i,.103,.038,.016,0x55391e);
  b(0,.001,-.417,.108,.122,.039,black);
  tube(0,-.513,.027,.169,edge);tube(0,-.608,.037,.089,black);
  b(0,.051,-.455,.022,.1,.036,black);b(0,.106,-.455,.01,.025,.014,accent);
  Frame mag=f.local({0,-.156f-rel*.28f,-.078f+rel*.06f}).pitch(.21f);
  box(mag,{},{.078,.207,.123},black);box(mag,{0,-.032,0},{.083,.028,.127},accent);
  for(int i=0;i<3;i++)box(mag,{0,.029,-.035f+i*.036f},{.082,.071,.011},gun);
  b(0,.077,.062,.131,.035,.141,black);
  for(int i=-1;i<=1;i+=2)b(i*.056f,.124,.066,.015,.083,.05,gun);
  b(0,.166,.066,.123,.018,.05,gun);
  b(-.058,.005,.128,.014,.026,.13,black);b(-.064,.006,.11,.015,.021,.039,accent);
  b(-.056,-.022,.19,.018,.021,.022,0xd4d8c6);
  muzzle={0,0,-.67};
 }else{
  hand({.018,-.153,.126},.77);hand({-.094f,-.1f-rel*.15f,-.265f},.57);
  tube(0,0,.114,.91,0x58613a);tube(0,.218,.12,.17,0x96623e);
  for(int i=0;i<4;i++)tube(0,.326f-.22f*i,.123,.049,gun);
  tube(0,-.434,.133,.079,black);tube(0,-.405,.136,.021,accent);
  tube(0,.334,.125,.029,black);tube(0,-.151,.116,.039,0xb5ab59);
  b(-.112,.074,-.087,.041,.092,.264,black);
  b(0,.118,-.189,.081,.071,.067,gun);b(0,.161,-.189,.011,.036,.015,0xff8829);
  if(ammo[2]||reload>0&&rel<.5f){
   tube(0,-.527,.065,.21,edge);
   for(int i=0;i<10;i++)tube(0,-.63f-.033f*i,.131f-.0105f*i,.034,i==1?0xebbf55:0x87944e);
   tube(0,-.975,.027,.045,0x272d33);
  }
  muzzle={0,0,-.72};
 }
 if(flash>0&&weapon!=KNIFE){
  Frame g=f.local(muzzle).roll(rr(2));float a=flash/.074f;
  for(int i=0;i<4;i++)box(g.roll(i*.785f),{0,0,-.092},{.044f*a,.36f*a,.18f*a},0xff9416,1);
  box(g,{0,0,-.11},{.105,.093,.37f*a},0xffe98e,1);
 }
 glClear(256);upload();setup(vp2,camera(frame(),(63-aim*8)*PI/180,float(sw)/sh,.035,3),true);drawBoxes();
}
