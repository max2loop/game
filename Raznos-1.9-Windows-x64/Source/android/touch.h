#pragma once
namespace Touch {
struct Finger {int action;float x,y,startX,startY;};
Finger fingers[32];
enum {STICK=300,LOOK,UI};
float sx,sy;
void clear(){
 for(auto& f:fingers)f={};
 memset(held,0,sizeof(held));memset(tap,0,sizeof(tap));mdx=mdy=sx=sy=0;
}
void captureState(bool enabled){locked=enabled;clear();}
bool hit(float x,float y,float a,float b,float w,float h){return x>=a&&x<a+w&&y>=b&&y<b+h;}
int buttons(float x,float y,bool paint){
 int key=0;float c=W*.5f;
 auto buttonAt=[&](int k,const char* s,float a,float b,float w,float h,U accent=0xffffff,bool high=false){
  if(hit(x,y,a,b,w,h))key=k;
  if(!paint)return;
  bool lit=held[k]||high;
  rect(a,b,w,h,lit?accent:ink,lit?.92f:.72f,4);
  rect(a,b+h-4,w,4,accent,.9,1);
  text(s,a+w*.5f,b+h*.5f+7,20,lit?ink:snow,0,.5f);
 };
 buttonAt(27,"Пауза",c-332,28,138,63);
 if(Net::playing)buttonAt(9,"Счёт",c+194,28,130,63);
 if(Net::playing?Net::dead():!soloHP)return key;
 auto& kit=Shop::local();
 if(kit.buy>0){
  if(hit(x,y,20,99,260,120)||hit(x,y,c-215,150,430,108))key='B';
  buttonAt('B',"Магазин",W-271,480,214,99,orange,true);
  return key;
 }
 if(driving>=0){
  buttonAt('E',"Выйти",W-269,460,199,82,orange);
  buttonAt(32,"Тормоз",W-269,580,199,114,orange);
  return key;
 }
 buttonAt(1,"Огонь",W-230,459,175,134,orange,true);
 if(leftFire)buttonAt(1,"Огонь",60,359,166,89,orange);
 buttonAt(2,"Прицел",W-389,479,136,97);
 buttonAt('R',"Зарядить",W-228,353,167,84);
 buttonAt('C',"Присесть",W-394,616,154,91);
 buttonAt(32,"Прыжок",W-219,616,157,91);
 if(nearCar>=0)buttonAt('E',"Машина",W-413,353,162,85,orange);
 if(Net::playing&&Net::roundMode()&&Net::eligible(Net::me))
  buttonAt('F',"Точка  F",W-402,233,193,96,orange,true);
 const char* labels[]={"Пистолет","Автомат","РПГ","Нож"};
 for(int i=0;i<4;i++){
  float a=c-269+136*i;
  if(kit.owns(i))buttonAt('1'+i,labels[i],a,779,128,80,orange,weapon==i);
  if(kit.owns(i+4)){
   const char* names[]={"Оскол.","Флешка","Молотов","Дым"};
   buttonAt('5'+i,names[i],a,684,128,74,grenadeColor[i]);
  }
 }
 return key;
}
void event(int action,int id,float x,float y){
 if(action==3){clear();return;}
 if(U(id)>=32)return;
 Finger& f=fingers[id];
 if(action==0){
  int key=UI;
  if(mode==PLAY&&!shopping){
   key=buttons(x,y,false);
   if(!key)key=(x<W*.36f&&y>430)?STICK:LOOK;
  }
  f={key,x,y,x,y};
  if(key==UI){mxUI=x;myUI=y;tap[1]=held[1]=true;}
  else if(key<256){tap[key]=held[key]=true;}
  return;
 }
 if(!f.action)return;
 if(action==1){
  int key=f.action;f={};
  if(key==STICK){sx=sy=0;for(int k=0;k<256;k++)if(k=='W'||k=='A'||k=='S'||k=='D'||k==16)held[k]=false;}
  if(key==UI)key=1;
  if(key<256){held[key]=false;for(auto& t:fingers)if(t.action==key)held[key]=true;}
  return;
 }
 if(f.action==UI){mxUI=x;myUI=y;}
 if(f.action==LOOK||f.action==1||f.action==2){mdx+=(x-f.x)*1.25f;mdy+=(y-f.y)*1.25f;}
 if(f.action==STICK){
  float dx=x-f.startX,dy=y-f.startY,r=root(dx*dx+dy*dy);
  sx=dx/mx(1,r/95);sy=dy/mx(1,r/95);
  held['W']=sy< -24;held['S']=sy>24;held['A']=sx< -24;held['D']=sx>24;held[16]=r>105;
 }
 f.x=x;f.y=y;
}
void disc(float x,float y,float r,U color,float opacity){
 for(int i=0;i<28;i++){
  float a=TAU*i/28,b=TAU*(i+1)/28;
  auto m=uv(x,y,color,opacity);
  quad(m,uv(x+r*cs(a),y+r*sn(a),color,opacity),uv(x+r*cs(b),y+r*sn(b),color,opacity),m);
 }
}
}
void mobileHud(){
 if(mode!=PLAY||shopping)return;
 Touch::buttons(-1,-1,true);
 if(Shop::local().buy<=0&&!(Net::playing?Net::dead():!soloHP)){
  float x=262,y=592;
  Touch::disc(x,y,118,ink,.45f);
  Touch::disc(x+Touch::sx,y+Touch::sy,51,0xd1e4eb,.66f);
  rect(x-12,y-102,24,5,orange);
 }
}
