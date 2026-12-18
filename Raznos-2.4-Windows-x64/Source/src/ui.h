#pragma once
#include "guns.h"
#include "coop.h"
#include "font.h"
asm(".pushsection .rodata\n.balign 16\n.globl atlas\natlas:\n.incbin \"build/atlas.bin\"\n.popsection");
extern "C" const B atlas[];
constexpr U ink=0x101a22,snow=0xf9faf4,orange=0xffac27,faded=0xc3ced3;
struct UV{float x,y,u,v;V c;float a;};
UV uiV[48000];int nu;
U uiProgram,uiVao,uiBuf,fontTex;
void initUI(){
 uiProgram=prog(R"(#version 330 core
 layout(location=0) in vec4 p;
 layout(location=1) in vec4 c;
 uniform float width;
 out vec2 uv;out vec4 color;
 void main(){gl_Position=vec4(p.x*2./width-1.,1.-p.y/450.,0.,1.);uv=p.zw/vec2(2048,1024);color=c;}
 )",R"(#version 330 core
 in vec2 uv;in vec4 color;out vec4 frag;uniform sampler2D atlas;
 void main(){frag=vec4(color.rgb,color.a*(uv.x<0.?1.:texture(atlas,uv).r));}
 )");
 uiVao=vao();uiBuf=buf();attr(0,4,sizeof(UV),0);attr(1,4,sizeof(UV),16);
 glGenTextures(1,&fontTex);glBindTexture(TEX,fontTex);
 glTexImage2D(TEX,0,0x8229,2048,1024,0,0x1903,UBYTE,atlas);texParam(0x2801,0x2601);texParam(0x2800,0x2601);
}
void quad(UV a,UV b,UV c,UV d){
 if(nu>47990)return;
 uiV[nu++]=a;uiV[nu++]=b;uiV[nu++]=c;uiV[nu++]=a;uiV[nu++]=c;uiV[nu++]=d;
}
UV uv(float x,float y,U c,float a=1){return{x,y,-5,0,rgb(c),a};}
void rect(float x,float y,float w,float h,U c,float a=1,float sl=0){
 quad(uv(x+sl,y,c,a),uv(x+w+sl,y,c,a),uv(x+w,y+h,c,a),uv(x,y+h,c,a));
}
void grad(float x,float y,float w,float h,U col,float a,float b,bool vertical=false){
 quad(uv(x,y,col,a),uv(x+w,y,col,vertical?a:b),uv(x+w,y+h,col,b),uv(x,y+h,col,vertical?b:a));
}
void line(float x,float y,float x2,float y2,float radius,U c,float a=1){
 float l=mx(.001,root(sq(x-x2)+sq(y-y2))),dx=(y2-y)/l*radius*.5,dy=(x-x2)/l*radius*.5;
 quad(uv(x+dx,y+dy,c,a),uv(x2+dx,y2+dy,c,a),uv(x2-dx,y2-dy,c,a),uv(x-dx,y-dy,c,a));
}
void point3(float x,float y,float x1,float y1,float x2,float y2,U col,float a=1){quad(uv(x,y,col,a),uv(x1,y1,col,a),uv(x2,y2,col,a),uv(x2,y2,col,a));}
int glyph(const char*& p){
 auto first=B(*p++);int c=first;
 if(c>=224){c=(first&15)*4096+(p[0]&63)*64+(p[1]&63);p+=2;}
 else if(c>=192)c=(first&31)*64+(*p++&63);
 if(c>=32&&c<=126)return c-32;
 if(c>=1040&&c<=1103)return c-1040+95;
 switch(c){case 1025:return 159;case 1105:return 160;case 215:return 161;case 8734:return 162;case 8226:return 163;case 8212:return 164;case 8594:return 165;}return 0;
}
float width(const char* s,float size,int f=0,float space=0){
 float r=0;while(*s){auto& g=glyphs[f][glyph(s)];r+=g.adv*size/(f?88:42)+space;}return r;
}
void text(const char* s,float x,float y,float size,U c=snow,int f=0,float align=0,float spacing=0,float a=1,float skew=0){
 x-=width(s,size,f,spacing)*align;
 float k=size/(f?88:42);V color=rgb(c);
 while(*s){
  auto& g=glyphs[f][glyph(s)];
  float t=g.top*k,u=g.x,v=g.y,b=t+g.h*k,w=g.w*k;
  quad({x-skew*t,y+t,u,v,color,a},{x+w-skew*t,y+t,u+g.w,v,color,a},{x+w-skew*b,y+b,u+g.w,v+g.h,color,a},{x-skew*b,y+b,u,v+g.h,color,a});
  x+=g.adv*k+spacing;
 }
}
void shadeText(const char* s,float x,float y,float size,U c=snow,int font=0,float align=0){
 text(s,x+1,y+2,size,0x101420,font,align,0,.8);text(s,x,y,size,c,font,align);
}
void flushUI(){
 glDisable(DEPTH);glDisable(CULL);glEnable(BLEND);glUseProgram(uiProgram);uniF(uiProgram,"width",W);
 glBindVertexArray(uiVao);glBindTexture(TEX,fontTex);glBindBuffer(ARRAY,uiBuf);glBufferData(ARRAY,nu*sizeof(UV),uiV,DYNAMIC);glDrawArrays(TRIS,0,nu);nu=0;
}
void badge(float x,float y,float s){
 for(int i=0;i<3;i++)rect(x+s*.275f*i,y,s*.195f,s*.78f,orange,1,s*.19f);
}
void arrow(float x,float y,float sz,U c){
 line(x-sz,y,x+sz,y,3,c);line(x+sz*.21f,y-sz*.82f,x+sz,y+1,3,c);line(x+sz*.21f,y+sz*.82f,x+sz,y-1,3,c);
}
bool over(float x,float y,float w,float h){return mxUI>=x&&mxUI<=x+w&&myUI>=y&&myUI<=y+h;}
bool button(const char* s,float x,float y,float w,int type=0){
 float h=type?69:56;bool hi=over(x,y,w,h);
 U c=type==1?ink:snow;
 if(type==1)rect(x,y,w,h,hi?0xffc859:orange,1,7);
 else if(type==2)rect(x,y,w,h,hi?0x45535b:0x26343e,.97,7);
 else if(hi){rect(x,y,w,h,0x2d3f48,.82,6);rect(x,y,5,h,orange,1,6);}
 text(s,x+24+(hi?5:0),y+(type?44:37),type?25:22,hi&&!type?orange:c);
 if(type==1||hi)arrow(x+w-37,y+h*.5,11,c);
 else if(type==2){
  float a=x+w-37,b=y+h*.5;
  for(int i=-1;i<2;i+=2){line(a+i*13,b,a,b+13,3,orange);line(a+i*13,b,a,b-13,3,orange);}
  rect(a-3,b-3,6,6,orange);
 }
 if(hi&&click){click=false;play(CLICK);return true;}return false;
}
void beginPlay(bool fresh,bool task){
 if(fresh)reset(task);mode=PLAY;capture(true);mdx=mdy=0;tap[1]=held[1]=false;
}
void hintBox(const char*,float);
#include "bindings.h"
#include "roomui.h"
#include "shop.h"
void home(){Net::stop();mode=backTo=MENU;capture(false);reset(false);}
void menu(){
 float x=mx(62,W*.074f);
 grad(0,0,W*.72f,900,0x08131e,.97,0);
 grad(0,0,W*.49f,900,0x08131e,.59,0);
 grad(0,710,W,190,0x07121a,0,.38,true);
 badge(x+7,107,26);
 text("ВОКСЕЛЬНАЯ ПЕСОЧНИЦА",x+50,124,16,snow,0,0,2.4);
 text("РАЗНОС",x-3,295,159,0x0c131d,1,0,-1,.74,.12f);
 text("РАЗНОС",x,289,159,snow,1,0,-1,1,.12f);
 float end=x+width("РАЗНОС",159,1,-1);rect(end+11,262,27,27,orange,1,4);
 if(button("Быстрая игра",x,350,364,1))Net::localLobby();
 if(button("Песочница",x,518,364)||tap[13])beginPlay(true,false);
 if(button("Сетевая игра",x,432,364,2))Net::openMenu();
 if(button("Испытание",x,575,364))beginPlay(true,true);
 if(button("Управление",x,632,364)){backTo=MENU;mode=HOW;
#ifndef MOBILE
 Bind::begin();
#endif
}
 if(button("Настройки",x,689,364)){backTo=MENU;mode=SETTINGS;}
 if(button("Выход",x,746,364))quit=true;
 rect(x+1,839,20,3,orange);text("СЕВЕРНЫЙ РАЙОН",x+37,846,15,snow,0,0,2);
 text("ДЕПО   /   2.4",W-60,846,16,snow,0,1,2);
}
void pauseMenu(){
 rect(0,0,W,H,0x08111c,.68);float x=W*.5f-209;
 badge(x,129,28);text(Net::playing&&!Net::practice?"СЕТЕВАЯ ИГРА":"ПАУЗА",x,244,Net::playing?63:85,snow,1);
 if(Net::playing&&!Net::practice){
  char code[20];Net::groups(Net::invite,code);
  text(code,x,274,19,orange);
  if(Net::small(Net::copyTime>0&&Net::copied?"Готово":"Копировать",x+266,245,152,false,34))Net::copyInvite();
  text("Мир продолжает жить, пока открыто меню.",W*.5,784,17,faded,0,.5f);
 }
 if(button("Продолжить",x,292,418,1)||tap[13])beginPlay(false,false);
 if(Net::playing){
  if(Net::hosting){if(button(Net::practice?"Сменить режим":"Вернуться в лобби",x,371,418,2)){Net::lobby();return;}}
  else if(button("Покинуть комнату",x,371,418,2)){home();return;}
 }else if(button("Начать заново",x,371,418,2))beginPlay(true,challenge);
 if(button("Управление",x,465,418)){mode=HOW;
#ifndef MOBILE
 Bind::begin();
#endif
backTo=PAUSED;}
 if(button("Настройки",x,527,418)){mode=SETTINGS;backTo=PAUSED;}
 if((!Net::playing||Net::hosting)&&button(Net::playing&&!Net::practice?"Закрыть комнату":"В главное меню",x,589,418))home();
 if(button("Выйти из игры",x,651,418))quit=true;
}
void slider(const char* label,float y,float& v,float min,float max,int scale){
 float x=W*.5f-320;
 text(label,x,y,22);
 float t=(v-min)/(max-min);
 rect(x+335,y-10,230,4,0x47535c);rect(x+335,y-10,230*t,4,orange);rect(x+329+230*t,y-19,12,22,snow);
 text(num(int(v*scale+.5f)),x+640,y,21,orange,0,1);
 if(held[1]&&over(x+318,y-33,265,50))v=lerp(min,max,cut((mxUI-x-335)/230));
}
bool toggle(const char* label,float y,bool on){
 float x=W*.5f-320;
 bool hi=over(x,y-33,640,52);
 text(label,x,y,22,hi?orange:snow);
 rect(x+577,y-23,60,26,on?orange:0x47535c);rect(x+(on?611:581),y-19,22,18,on?ink:snow);
 if(hi&&click){click=false;play(CLICK);return true;}return false;
}
void panel(){
#ifdef MOBILE
 if(mode==HOW&&Touch::editing){Touch::editor();return;}
#else
 if(mode==HOW){Bind::editor();return;}
#endif
 float x=W*.5-320;
 rect(0,0,W,H,ink,.68);rect(x-66,47,772,806,0x101b23,.98);
 bool how=mode==HOW;
 badge(x,103,26);text(how?"УПРАВЛЕНИЕ":"НАСТРОЙКИ",x+46,134,54,snow,1);
 rect(x,173,640,2,0x344452);
 if(how){
#ifdef MOBILE
  const char* keys[]={"Стик","Свайп","Огонь","Прицел","Оружие","Граната","Магазин","Точка","Машина","Счёт","Пауза"};
  const char* actions[]={"Движение и бег","Осмотр","Удерживай для очереди",toggleAim?"Нажми для переключения":"Держи для приближения","Выбрать оружие","Огонь и отпускание","Первые 5 секунд","Удерживай в зоне","Войти или выйти","Удерживай для просмотра","Меню матча"};
  for(int i=0;i<11;i++){text(keys[i],x,219+i*42,20,orange);text(actions[i],x+640,219+i*42,20,snow,0,1);}
  if(button("Расположение кнопок",x+245,743,395,1))Touch::begin();
  text("Можно двигаться, прицеливаться и стрелять одновременно.",x,694,18,faded);
#else
  Bind::editor();
#endif
 }else{
  slider("Громкость",214,volume,0,1,100);slider("Чувствительность",269,sens,.15,3,100);slider("Поле зрения",324,fov,56,94,1);
  if(toggle("Динамические тени",379,shadows))shadows=!shadows;
  if(toggle("Мини-карта",434,showMap))showMap=!showMap;
  if(toggle("Счётчик FPS",489,showFPS))showFPS=!showFPS;
  if(toggle(toggleAim?"Прицел по нажатию":"Прицел при удержании",544,toggleAim)){
   toggleAim=!toggleAim;aimLatch=held[2]=false;
#ifdef WIN
   U v=toggleAim;RegSetKeyValueW(Bind::user,Bind::path,L"AimToggle",4,&v,4);
#endif
  }
#ifdef MOBILE
  if(toggle(leftFire?"Огонь слева — кнопка":"Огонь слева — область",599,leftFire))leftFire=!leftFire;
  if(gyroAvailable){
   if(toggle("Гироскоп",654,gyroEnabled))gyroEnabled=!gyroEnabled;
   slider("Чувств. гироскопа",709,gyroGain,.1f,3,100);
  }else text("Гироскоп недоступен",x,654,21,faded);
#else
  if(toggle("Во весь экран",599,full))fullscreen();
#endif
 }
 if(button("Назад",x,743,225,1))mode=backTo;
}
void finishMenu(){
 float x=W*.5f-250;rect(0,0,W,H,ink,.77);badge(x,195,34);
 text(frags==6?"ГОТОВО!":"ВРЕМЯ ВЫШЛО",x,330,78,snow,1);
 text("Уничтожено целей",x,411,26);text(num(frags),x+434,411,29,orange);text("/ 6",x+460,411,26);
 text("Разрушено блоков",x,465,26);text(num(score),x+500,465,29,orange,0,1);
 if(button("Ещё раз",x,537,500,1)||tap[13])beginPlay(true,true);
 if(button("В главное меню",x,623,500,2))home();
}
void minimap(){
 float x=38,y=680,w=179,r=w/384;
 rect(x-3,y-3,w+6,w+6,ink,.91);rect(x,y,w,w,0x26373e,.93);
 if(rooftop){
  r=w/100;
  rect(x+3*r,y+12*r,94*r,76*r,0x69757a);
  for(int z=-37;z<=37;z+=2)for(int a=-46;a<=46;a+=2)if(get(a,DECK+1,z))
    rect(x+(a+50)*r,y+(z+50)*r,2*r,2*r,0x26373e);
 }else{
 for(int i=-160;i<=160;i+=80){
  float j=r*(i+192-9);rect(x+j,y,18*r,w,0x59666e);rect(x,y+j,w,18*r,0x59666e);
 }
 for(int i=-160;i<160;i+=80)for(int j=-160;j<160;j+=80){
  for(int a=0;a<2;a++)for(int b=0;b<2;b++){
   float xx=x+(192+i+16+a*25)*r,yy=y+(192+j+16+b*25)*r;
   rect(xx,yy,21*r,21*r,0x899495,.61);
  }
 }
 rect(x,y+(RAIL+192)*r,w,2,0xdfa64d);
 for(int i=0;i<carN;i++){auto& a=cars[i];if(a.hp>0&&a.parked)rect(x+(a.p.x+192)*r-1.6f,y+(a.p.z+192)*r-1.6f,3.2,3.2,0x60e8d6);}
 if(challenge)for(auto& t:targets)if(!t.gone)rect(x+(t.p.x+192)*r-3,y+(t.p.z+192)*r-3,6,6,orange);
 }
 if(Net::playing)for(int n=0;n<Net::sites();n++){
  if(Net::match.armed>=0&&Net::match.armed!=n)continue;
  float px=x+w*.5f+Net::site(n).x*r,py=y+Net::site(n).z*r;
  rect(px-9,py+79,18,21,ink);
  text(n?"B":"A",px,py+96,16,n?0x56eada:orange,0,.5f);
 }
 float a=x+w*.5f+pl.p.x*r,b=y+w*.5f+pl.p.z*r;
 V d=front(pl.yaw),v=side(pl.yaw);
 for(int i=0;i<2;i++){
  float t=i?1:1.35;
  point3(a+d.x*10*t,b+d.z*10*t,a+(-d.x*6+v.x*6)*t,b+(-d.z*6+v.z*6)*t,a+(-d.x*6-v.x*6)*t,b+(-d.z*6-v.z*6)*t,i?snow:ink);
 }
 text("N",x+8,y+18,13,snow);
}
void objectiveMarks(){
 float f=450/tan(lens*.5);
 for(auto& t:targets)if(!t.gone){
  V d=t.p+up*4-eye;float z=-dot(view.z,d);
  if(z<1)continue;
  float x=W*.5+dot(d,view.x)*f/z,y=450-dot(d,view.y)*f/z;
  if(x<40||x>W-40||y<55||y>821)continue;
  for(int k=-1;k<=1;k+=2){line(x-11,y,x,y+11*k,4,orange);line(x+11,y,x,y+11*k,4,orange);}
  shadeText(num(int(d.len()*.5)),x,y-19,16,snow,0,.5);
 }
}
void hintBox(const char* s,float y){
 float w=width(s,18)+38;
 rect((W-w)*.5,y-29,w,43,ink,.82,4);text(s,W*.5,y,18,snow,0,.5);
}
void hud(){
 if(stun>0)rect(0,0,W,H,0xffad43,stun*.43f);
 grad(0,733,W,167,0x0b121a,0,.36,true);
 if(showMap)minimap();
 if(Net::playing)Net::healthUI(Net::unit[Net::me].hp,Net::unit[Net::me].hurt);
 else Net::healthUI(soloHP,soloFlash);
 if(Net::playing?Net::dead():!soloHP){
  if(!Net::playing)Net::respawnUI(soloSpawn);
  return;
 }
 if(driving<0)Shop::balance();
 float x=W-42;
 if(challenge){
  objectiveMarks();rect(W*.5-136,23,272,58,ink,.9,5);
  text("ЦЕЛИ",W*.5-110,60,17,faded);
  text(num(frags),W*.5-42,62,27,orange);text("/ 6",W*.5-21,61,23);
  int t=int(remain+.99f);
  text(num(t/60),W*.5+43,61,25);text(":",W*.5+62,61,25);text(num(t%60,2),W*.5+73,61,25);
 }
 if(driving<0){
  float gap=6+kick*13+walkAmt*2-aim*3;
  float c=W*.5;
  for(int s=-1;s<=1;s+=2)for(int i=0;i<2;i++){
   float w=i?2:4;U col=i?snow:ink;
   if(aim<.75f){line(c+s*gap,450,c+s*(gap+8),450,w,col,.91);line(c,450+s*gap,c,450+s*(gap+8),w,col,.91);}
   if(hitMark>0){for(int j=-1;j<=1;j+=2)line(c+9*s,450+9*j,c+15*s,450+15*j,w,i?orange:ink);}
  }
  rect(c-2,448,4,4,aim>.65f?0xff542c:snow);
  const char* names[]={"ПИСТОЛЕТ","АВТОМАТ","РПГ","НОЖ"};
  rect(x-285,757,279,104,ink,.78,10);
  rect(x-6,757,6,104,orange,1,10);
  if(throwing.id){
   text(grenadeName[throwing.id-4],x-258,797,23,snow);
   text(throwing.pulled?"Отпусти для броска":"Удерживай огонь",x-258,835,18,orange);
   rect(c-90,498,180,9,ink);rect(c-90,498,180*throwing.power,9,orange);
  }else{
  text(names[weapon],x-258,794,17,snow,0,0,1.3);
  if(weapon==KNIFE)text("∞",x-40,827,49,faded,0,1);
  else{
  text(num(ammo[weapon],2),x-71,829,56,ammo[weapon]?snow:orange,1,1);
  text("/",x-64,828,25,faded);text(num(mags[weapon]),x-24,828,22,faded,0,1);
  }
  for(int i=0;i<4;i++)rect(x-259+i*28,817,21,5,weapon==i?orange:Shop::local().owns(i)?0xd0e0e5:0x415462);
  }
  if(reload>0){
   float t=1-reload/reloadSecs[weapon];rect(c-59,510,118,5,ink);rect(c-59,510,t*118,5,orange);
   shadeText("Перезарядка",c,542,16,snow,0,.5);
  }
  if(pl.crouch>.1f){
   bool blocked=!held[17]&&!held['C']&&body(pl.p,standingHeight);
   const char* status=blocked?"НИЗКИЙ ПОТОЛОК":"ПРИСЕД";
   float w=width(status,15,0,1.3f)+35;
   rect(x-w-3,710,w,34,ink,.87,3);
   text(status,x-19,733,15,orange,0,1,1.3f);
  }
  if(nearCar>=0)hintBox(prompt('E',"Сесть в машину"),620);
 }else{
  shadeText(num(int(ab(cars[driving].speed)*1.8f)),x-85,842,61,snow,1,1);shadeText("км/ч",x,841,24,snow,0,1);
  hintBox(prompt('E',"Выйти из машины"),840);
 }
#ifndef MOBILE
 if(Shop::local().buy<=0&&hint>0&&driving<0){
  if(challenge)hintBox("Уничтожь 6 оранжевых целей. Расстояние указано в метрах.",840);
  else if(Net::playing&&Net::roundMode())hintBox(prompt('F',"Действие на точке"),840);
  else hintBox(prompt('R',"Перезарядка      Esc   Меню и управление"),840);
 }
#endif
 if(score>0&&(!Net::playing||Net::rule==Net::FREE)){
  rect(37,106,214,41,ink,.77,4);badge(52,119,19);
  text("БЛОКИ",83,133,16,snow,0,0,1.6);text(num(score),235,134,21,orange,0,1);
 }
 if(showFPS){shadeText(num(fps),W-82,50,19,snow,0,1);shadeText("FPS",W-40,50,17,snow,0,1);}
}
void pauseGame(){
 if(mode==PLAY){shopping=false;mode=PAUSED;backTo=PAUSED;capture(false);engine=rumble=0;}
}
void stepFrame(float dt){
 W=900.f*sw/sh;tm+=dt;click=tap[1];Net::copyTime-=dt;Net::poll(dt);
 Shop::input(dt);
 if(tap[122])fullscreen();
 if(!shopping&&mode==PLAY&&tap['M'])showMap=!showMap;
 if(tap[27]){
  if(mode==PLAY)pauseGame();else if(mode==PAUSED)beginPlay(false,false);
#ifdef MOBILE
  else if(mode==HOW&&Touch::editing)Touch::cancel();
#endif
  else if(mode==HOW||mode==SETTINGS)mode=backTo;
  else if(mode==FINISHED)home();
  else if(mode==ROOMS||mode==LOBBY_SCREEN)Net::cancel();
 }
 if(toggleAim){
  if(mode!=PLAY||shopping||driving>=0||weapon==KNIFE||(Net::playing?Net::dead():!soloHP)||Shop::local().buy>0)aimLatch=false;
  else if(tap[2])aimLatch=!aimLatch;
  held[2]=aimLatch;
 }
 bool masked=shopping;bool previous[256];
 if(masked){
  memcpy(previous,held,256);memset(held,0,256);memset(tap,0,256);wheel=0;mdx=mdy=0;
 }
 int count=1+int(dt*75);
 for(int i=0;i<count;i++){
  if(Net::playing)Net::tick(dt/count);else if(mode!=LOBBY_SCREEN)update(dt/count);
  mdx=mdy=0;wheel=0;
  if(i==0){for(int j=0;j<256;j++)if(j!=13)tap[j]=false;}
 }
 if(masked){memcpy(held,previous,256);held[1]=held[2]=false;}
 if(shopping&&!Shop::usable())Shop::toggle(false);
 scene();if(!shopping)weaponView();
 if(mode==MENU)menu();else if(mode==ROOMS)Net::roomsUI();else if(mode==LOBBY_SCREEN)Net::lobbyUI();else if(mode==PLAY){if(shopping)Shop::draw();else{hud();if(Net::playing)Net::hudUI();}}else if(mode==PAUSED)pauseMenu();else if(mode==FINISHED)finishMenu();else panel();
 Shop::overlay();
#ifdef MOBILE
 mobileHud();
#endif
 Net::flush();flushUI();memset(tap,0,sizeof(tap));
}
