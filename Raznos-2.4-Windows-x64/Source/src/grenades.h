#pragma once
namespace Net{void areaEffect(V p,int owner,bool fire);}
constexpr U grenadeColor[]={0x95c35e,0x88d5ff,0xff7844,0xb7afda};
constexpr const char* grenadeName[]={"Осколочная","Флешка","Молотов","Дымовая"};
struct Grenade{V p,v;int type,owner;float life,pulse;bool active;};
Grenade grenades[48];
void clearGrenades(){for(auto& g:grenades)g={};}
float smokeRadius(float t){return 6.4f*cut((12-t)*1.6f)*cut(t);}
bool smoked(V a,V b){
 V d=b-a;
 for(auto& g:grenades)if(g.life>0&&g.active&&g.type==SMOKE){
  V q=a+d*cut(dot(g.p-a,d)/mx(.001f,d.len2()));
  if((q-g.p-up*1.6f).len()<smokeRadius(g.life))return true;
 }
 return false;
}
struct ThrowState{int id;float power;bool pulled;};
ThrowState throwing;
bool toss(int id,float strength=1){
 auto& k=equipment();
 if(id<FRAG||id>SMOKE||k.buy>0||!k.owns(id)||fireClock>0||driving>=0)return false;
 for(auto& g:grenades)if(g.life<=0){
  g={playerEye(),look()*(7+27*strength)+up*(2+5*strength)+pl.v*.45f,id,Net::playing?Net::activeSlot:-1,id==FLASHBANG?1.25f:id==FRAG?1.75f:6.f,0,false};
  if(Net::playing?Net::rule!=Net::FREE:challenge)k.items&=~(1<<id);reload=aim=0;fireClock=.55f;swapAnim=.32f;play(SWISH);return true;
 }
 return false;
}
float exposure(V p,V eyes,V forward){
 V d=p-eyes;float dist=d.len();
 if(dist>34||ray(eyes,d.unit(),dist,false).i>=0||smoked(eyes,p))return 0;
 return 2.8f*cut(1-dist/35)*(.22f+.78f*cut(.2f+dot(forward,d.unit())));
}
bool inFire(V p,V feet){
 V d=feet+up-p;
 return ab(d.y)<3.5f&&flat(d).len()<5.2f&&ray(p,d.unit(),d.len(),false).i<0;
}
void tickGrenades(float dt){
 for(auto& g:grenades)if(g.life>0){
  g.life-=dt;
  if(g.active){
   if(g.type==FIRE&&(g.pulse-=dt)<=0){
    g.pulse=.32f;
    for(int j=0;j<peopleN;j++){
     auto& a=people[j];if(a.down||!inFire(g.p,a.p))continue;
     V d=flat(a.p-g.p);
     if(a.burn<=0){cryAt(a.p);a.burnTick=0;}
     if(d.len2()>.01f)a.yaw=atan2(d.x,-d.z);
     a.burn=2.3f;a.panic=4;
    }
    if(Net::playing)Net::areaEffect(g.p,g.owner,true);
    else if(inFire(g.p,pl.p))soloDamage(9);
   }
   continue;
  }
  g.v.y-=28*dt;float dist=g.v.len()*dt;
  Ray h=ray(g.p,g.v.unit(),dist+.13f,false);
  if(h.i>=0){
   g.p=h.p+h.n*.15f;g.v=(g.v-h.n*(1.46f*dot(h.n,g.v)))*.74f;
   if(g.type==FIRE||g.type==SMOKE)g.life=0;
   else if(g.v.len()>4)play(CHIP,.25f);
  }else g.p+=g.v*dt;
  if(g.p.y<0||(rooftop&&g.p.y<DECK-3)){g.life=0;continue;}
  if(g.life>0)continue;
  if(g.type==FRAG){explode(g.p,5.7f,g.owner,true);continue;}
  if(g.type==FLASHBANG){
   if(Net::playing)Net::areaEffect(g.p,g.owner,false);
   else soloKit.blind=mx(soloKit.blind,exposure(g.p,playerEye(),look()));
   play(GLINT);continue;
  }
  Ray floor=ray(g.p,-up,16,false);
  if(floor.i<0)continue;
  g.p=floor.p+up*.18f;g.active=true;g.life=g.type==FIRE?6:12;g.v={};play(CHIP);
 }
}
void drawGrenades(){
 for(auto& g:grenades)if(g.life>0){
  U color=grenadeColor[g.type-FRAG];
  if(!g.active){
   Frame f=frame(g.p,g.life*8,g.life*6);
   box(f,{},{.38,.49,.38},0x36434d);box(f,{},{.4,.16,.4},color,1);
   box(f,{0,.3,0},{.21,.14,.21},0xa7adb5);continue;
  }
  bool fire=g.type==FIRE;
  float r=fire?5.f:smokeRadius(g.life);
  for(int j=0;j<52;j++){
   float a=j*2.4f,t=root(j/52.f);
   V p=g.p+front(a)*r*t;
   if(fire){
    if(!inFire(g.p,p))continue;
    float h=(1.3f+.58f*sn(13*tm+j)+.41f*cs(tm*19+j*11))*cut(g.life*2);
    cube(p+up*h*.5f,{1.14f,h,1.14f},j%3?0xff5523:0xff9f22,.8f);
    cube(p+up*h*.31f,{1.17f,h*.63f,1.17f},0xffbd36,1);
    cube(p+up*(2.5f+sn(tm*4+j)),uni(.11f),0xffbd36,1);
   }else{
    float h=(1-t*t)*r*.83f;
    cube(p+up*(h*.46f+.34f*sn(tm+j)),{r*.48f,h+2,r*.48f},j%3?0x858994:0x9ca1aa);
   }
  }
 }
}
