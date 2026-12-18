#pragma once
#include "models.h"
#include "audio.h"
struct Player{V p,v;float yaw,pitch,step;bool ground;float crouch;};
Player pl;
float walkAmt;
V look(){return front(pl.yaw,pl.pitch);}
constexpr float standingHeight=3.46f,lowHeight=1.86f;
float heightNow(){return lerp(standingHeight,lowHeight,pl.crouch);}
V playerEye(){
 float bob=.07f*walkAmt*sn(pl.step*2)*(1-.55f*pl.crouch);
 return pl.p+up*(lerp(3.09f,1.52f,pl.crouch)+bob);
}
void leaveCar(int index,bool emergency=false);
struct Puff{V p,v;float life,maxLife,size,angle,spin;U col;int kind;};
Puff dust[2200];int dustPtr;
float shake,kick,aim,swapAnim,flash,hitMark,hint,delay,trainHorn,stun;
int weapon=SIDEARM,ammo[3],frags,nearCar;
float reload;
constexpr int mags[]={12,30,1};
constexpr float reloadSecs[]={1.04,1.43,1.65};
struct Missile{V p,v;float life;int owner;};Missile rockets[6];
struct Beam{V a,b;float t;};Beam beams[12];int beamPtr;
void emit(V p,V v,float life,float size,U c,int kind=0){
 dust[(dustPtr++)%2200]={p,v,life,life,size,rr(3),rr(6),c&0xffffff,kind};
}
void chips(V p,U c,int n,float speed){
 for(int i=0;i<n;i++)emit(p,noise(speed)+up*(speed*.58f),1+rf()*2,.13f+rf()*.42f,c);
}
struct Cluster{V p,v,ang,spin;float life,extent;int start,n;};
Cluster chunksFall[128];int clusterCursor;
struct Block{V p;U c;};Block loose[35000];int looseStart;
int flagged[11000],nf;
int queueBFS[T];U seen[T],stamp;
V lastBlast;float structuralClock;
void removeBlock(int x,int y,int z){
 int i=id(x,y,z);if(!cells[i]||y<=0||cells[i]>>24==8)return;
 if(Net::playing&&Net::hosting)Net::record(i);cells[i]=0;mark(x,z);score++;
 if(nf<11000)flagged[nf++]=i;
}
bool connectedNeighbor(int i,int j){
 if(j==0)return i%D<D-1;
 if(j==1)return i%D>0;
 if(j==2)return i<T-L;
 if(j==3)return i>=L;
 if(j==4)return (i/L==((i+D)/L))&&i+D<T;
 return (i%L)>=D;
}
void checkSupports(){
 if(!nf)return;
 stamp++;
 for(int a=0;a<nf;a++)for(int k=0;k<6;k++){
  int s=flagged[a]+offsets[k];
  if(!connectedNeighbor(flagged[a],k)||!cells[s]||(seen[s]&0x7fffffffu)==stamp||s<2*L)continue;
  int tail=1;bool supported=false;queueBFS[0]=s;seen[s]=stamp;
  for(int h=0;h<tail&&!supported;h++){
   int u=queueBFS[h];if(u<2*L||cells[u]>>24==8){supported=true;break;}
   for(int j=0;j<6;j++){
    int t=u+offsets[j];if(!connectedNeighbor(u,j)||!cells[t]||seen[t]==stamp)continue;
    if(seen[t]==(stamp|0x80000000u)){supported=true;break;}
    seen[t]=stamp;queueBFS[tail++]=t;
   }
  }
  if(supported){for(int i=0;i<tail;i++)seen[queueBFS[i]]=stamp|0x80000000u;continue;}
  V center={};float minY=Y;
  for(int j=0;j<tail;j++){V p=coord(queueBFS[j]);center+=p;minY=mn(minY,p.y);}
  center*=1.f/tail;
  if(tail>=4&&tail<=30000){
   if(looseStart+tail>=35000)looseStart=0;
   for(auto& c:chunksFall)if(c.life>0&&c.start<looseStart+tail&&looseStart<c.start+c.n)c.life=0;
   auto& g=chunksFall[clusterCursor++%128];
   float force=cut(15.f/root(tail),.2f,1);
   g={center,(center-lastBlast).unit()*(force*5),{},noise(force*1.7f),8,center.y-minY+.5f,looseStart,tail};
   for(int i=0;i<tail;i++){int b=queueBFS[i];loose[looseStart++]={coord(b)-center,cells[b]};}
  }
  if(tail>20)play(FALL,cut(30/(pl.p-center).len(),.1,1));
  for(int j=0;j<tail;j++){
   int i=queueBFS[j];V p=coord(i);
   if(tail<4||(tail>30000&&j%40==0))emit(p,noise(4),4,.89,cells[i]);
   if(Net::playing&&Net::hosting)Net::record(i);cells[i]=0;mark(cx(i),cz(i));score++;
  }
 }
 nf=0;
}
struct Ray{float d;V p,n;int i,car,train;int person=-1,enemy=-1;bool head=false;int zone=0;};
namespace Net{void intercept(Ray&,V,V,int);void directHit(const Ray&,V);}
float hitBox(V a,V d,V e){
 float t0=0,t1=999;
 for(int k=0;k<3;k++){
  float x=k==0?a.x:k==1?a.y:a.z,v=k==0?d.x:k==1?d.y:d.z,w=k==0?e.x:k==1?e.y:e.z;
  if(ab(v)<.00001f){if(ab(x)>w)return 999;continue;}
  float u=(-w-x)/v,t=(w-x)/v;t0=mx(t0,mn(u,t));t1=mn(t1,mx(u,t));
 }
 return t1<t0?999:t0;
}
float partHit(V p,V d,Frame f,V center,V half){
 V q=p-f.at(center);
 return hitBox({dot(q,f.x),dot(q,f.y),dot(q,f.z)},
               {dot(d,f.x),dot(d,f.y),dot(d,f.z)},half);
}
// 0 torso, 1 head, 2/3 legs and 4/5 arms.
int zoneDamage(int base,int zone){return zone==1?base*2:zone==2||zone==3?base*3/5:zone>=4?base*4/5:base;}
float personHit(const Person& a,V p,V d,int& zone){
 Pose r=pose(a);zone=0;
 float t=partHit(p,d,r.torso,{0,2.02,0},{.51,.68,.32});
 auto test=[&](float v,int part){if(v<t){t=v;zone=part;}};
 test(partHit(p,d,r.head,{0,.08,.04},{.475,.55,.49}),1);
 for(int j=0;j<2;j++){
  test(partHit(p,d,r.legs[j],{0,-.685f,-.04f},{.235,.705,.32}),2+j);
  test(partHit(p,d,r.arms[j],{0,-.54f,0},{.18,.66,.245}),4+j);
 }
 return t;
}
void hitParticles(V p,V d){
 for(int i=0;i<18;i++)emit(p+noise(.08f),noise(3.1f)+up*2-d*(rf()*3),.19f+rf()*.37f,.055f+rf()*.09f,i%3?0xab2032:0xe2453a);
 if(Net::playing&&Net::hosting)Net::effect(5,p,d);
}
Ray ray(V p,V d,float length,bool vehicles=true){
 Ray r={length,p+d*length,{},-1,-1,-1};
 int x=fl(p.x),y=fl(p.y),z=fl(p.z),a=d.x<0?-1:1,b=d.y<0?-1:1,c=d.z<0?-1:1;
 float ix=1/mx(.000001,ab(d.x)),iy=1/mx(.000001,ab(d.y)),iz=1/mx(.000001,ab(d.z));
 float tx=(a==1?x+1-p.x:p.x-x)*ix,ty=(b==1?y+1-p.y:p.y-y)*iy,tz=(c==1?z+1-p.z:p.z-z)*iz,t=0;V n={};
 for(int it=0;it<920&&t<length;it++){
  if(get(x,y,z)){r={t,p+d*t,n,id(x,y,z),-1,-1};break;}
  if(tx<ty&&tx<tz){x+=a;t=tx;tx+=ix;n=xyz(-a,0,0);}
  else if(ty<tz){y+=b;t=ty;ty+=iy;n=xyz(0,-b,0);}else{z+=c;t=tz;tz+=iz;n=xyz(0,0,-c);}
 }
 if(vehicles){
  for(int i=0;i<carN;i++)if(i!=driving){
   auto& v=cars[i];V q=p-v.p-up*1.65f,vx=side(v.yaw),vz=front(v.yaw);
   t=hitBox({dot(q,vx),q.y,dot(q,vz)},{dot(d,vx),d.y,dot(d,vz)},{2,1.65,4.2});
   if(t<r.d)r={t,p+d*t,-d,-1,i,-1};
  }
  if(!rooftop)for(int i=0;i<6;i++){
   t=hitBox(p-xyz(trainX-i*23,16.3f-carDrop[i],RAIL+.5f),d,{11.4,3.35,3.1});
   if(t<r.d)r={t,p+d*t,-d,-1,-1,i};
  }
  for(int i=0;i<peopleN;i++){
   const Person& a=people[i];
   V q=a.p-p;
   if((q-d*cut(dot(q,d),0,r.d)).len2()>20)continue;
   if(a.down)continue;int zone;t=personHit(a,p,d,zone);
   if(t<r.d)r={t,p+d*t,-d,-1,-1,-1,i,-1,zone==1,zone};
  }
 }
 return r;
}
void knockDown(int i,V direction){
 if(i<0||i>=peopleN)return;
 Person& a=people[i];if(a.down)return;
 a.down=true;a.panic=0;a.fallStartYaw=a.yaw;a.fall=0;
 a.hp=0;a.pain=0;
 V kick=direction.unit();a.fallYaw=atan2(kick.x,-kick.z);
 fallen[i].start(a.p,a.yaw,kick);
}
void hurtPerson(const Ray& r,V d){
 Person& a=people[r.person];if(a.down)return;
 a.hp-=zoneDamage(weapon==KNIFE?55:weapon==SIDEARM?39:25,r.zone);
 hitParticles(r.p,d);
 if(a.hp<=0){knockDown(r.person,d);return;}
 a.wound=r.zone;a.pain=a.panic=4.2f;
 a.yaw=atan2(d.x,-d.z);
}
void updateDown(Person& a,float dt){
 fallen[&a-people].step(dt);
 float prev=a.fall;
 a.fall=mn(1,a.fall+dt*2.15f);
 if(prev<.97f&&a.fall>=.97f)play(STEP,cut(6.f/mx(1,(pl.p-a.p).len()),0,.48f));
 // A demolished pavement block should not leave the figure suspended.
 float ground=get(fl(a.p.x),1,fl(a.p.z))?2.f:1.f;
 if(a.p.y>ground){a.fallVelocity+=32*dt;a.p.y=mx(ground,a.p.y-dt*a.fallVelocity);}
 else a.fallVelocity=0;
}
void alert(V p,float range){
 for(int i=0;i<peopleN;i++){
  auto& a=people[i];if(a.down)continue;
  V d=a.p-p;if(!a.pain&&d.len2()<range*range){a.panic=2+rf()*3;a.yaw=atan2(d.x,-d.z);}
 }
}
V pending[128];int pendingOwner[128],np;
void soloDamage(int value){
 if(!challenge)return;
 if(!soloHP||value<=0)return;
 soloHP=soloHP<=value?0:soloHP-value;soloFlash=.42f;
 if(!soloHP)soloSpawn=2.5f;
}
void cryAt(V p){play(CRY,cut(11/mx(1,(p-pl.p).len()),0,.85f));}
void explode(V p,float radius,int owner=-1,bool frag=false){
 if(Net::playing&&Net::hosting)Net::blastDamage(p,radius,owner);
 else if(!Net::playing&&mode==PLAY)soloDamage(int(139*cut(1-(pl.p+up*2-p).len()/(radius*1.52f))));
 if(Net::playing&&Net::hosting)Net::effect(3,p,uni(radius));
 float dist=(pl.p-p).len();play(BOOM,cut(44/mx(1,dist),.19,1));
 shake=mx(shake,cut(2.4f/(1+dist*.12f),.08,1.2));flare=p;power=4;lastBlast=p;
 if(dist<18){pl.v+=(pl.p+up*2-p).unit()*(18-dist);pl.v.y+=12-dist*.45f;stun=.44f;}
 for(int i=0;i<peopleN;i++)if(!people[i].down){
  V offset=people[i].p+up*2-p;
  float length=offset.len();
  if(length<radius&&ray(p,offset.unit(),length,false).i<0){
   auto& a=people[i];
   if(!frag||(a.hp-=int(155*(1-length/radius))+1)<=0)knockDown(i,offset);
   else{a.pain=a.panic=4;a.wound=0;a.yaw=atan2(offset.x,-offset.z);}
  }
 }
 alert(p,67);
 for(int i=0;i<carN;i++){
  auto& a=cars[i];float l=(a.p+up-p).len();
  if(l<radius+3&&a.hp>0){
   a.hp=0;a.speed=0;a.parked=true;
   a.momentum=(a.p+up-p).unit()*14.f+up*(14+rf()*5);a.spin=rr(5.5);
   if(i==driving)leaveCar(i,true);
   chips(a.p+up,a.paint,32,14);if(l>4&&np<128){pendingOwner[np]=owner;pending[np++]=a.p+up;}
  }
 }
 if(!rooftop&&ab(p.z-RAIL)<radius&&p.x<trainX+12&&p.x>trainX-128&&ab(p.y-15)<radius){
  trainBroken=int(cut((trainX+11-p.x)/23,0,5));derailed=true;
 }
 int a=fl(p.x),b=fl(p.y),c=fl(p.z),r=radius+1;bool barrel=false;
 for(int y=b-r;y<=b+r;y++)for(int z=c-r;z<=c+r;z++)for(int x=a-r;x<=a+r;x++){
  U col=get(x,y,z);if(y<1||!col)continue;
  V q=pos(x,y,z),dir=q-p;float l=dir.len();
  if(l>radius+rr(.82f))continue;
  if((col>>24)==BARREL&&!barrel&&l>3&&np<128){barrel=true;pendingOwner[np]=owner;pending[np++]=q;}
  if(ri(4)==0)emit(q,dir.unit()*(6+rf()*22)+noise(5)+up*7,1+rf()*3,.25f+rf()*.63f,col);
  removeBlock(x,y,z);
 }
 for(int j=0;j<105;j++){
  V d=noise().unit();emit(p+d*rf()*2,d*(5+rf()*21)+up*5,.22f+rf()*.44f,.67f+rf()*1.8f,j%3?0xff711a:0xffdd52,2);
 }
 for(int j=0;j<60;j++)emit(p+noise(3),noise(5)+up*(4+rf()*9),.61f+rf()*1.61f,1.14f+rf()*1.95f,j%3?0x837a6c:0x57524e,1);
}
void tickCosmetics(float dt);
void tickBits(float dt){
 if(np&&delay<=0){--np;explode(pending[np],6,pendingOwner[np]);delay=.13f;}
 structuralClock-=dt;
 if(structuralClock<=0&&nf){checkSupports();structuralClock=.09;}
 for(auto& r:rockets)if(r.life>0){
  r.life-=dt;V d=r.v.unit();float dist=r.v.len()*dt;Ray a=ray(r.p,d,dist);if(Net::playing)Net::intercept(a,r.p,d,r.owner);
  if(a.d<dist){r.life=0;if(a.person>=0)knockDown(a.person,d);explode(a.p,9.3f,r.owner);}
  else{
   emit(r.p,noise(1),.51,.49,0x9b9792,1);r.p+=r.v*dt;r.v.y-=4*dt;
   if(r.life<=0)explode(r.p,8,r.owner);
  }
 }
 tickCosmetics(dt);
}
void tickCosmetics(float dt){
 for(auto& b:beams)b.t-=dt;
 for(auto& a:dust)if(a.life>0){
  a.life-=dt;a.angle+=a.spin*dt;
  if(!a.kind){
   a.v.y-=36*dt;
   V q=a.p+a.v*dt;
   if(at(q)||q.y<1){
    if(at({q.x,a.p.y,q.z})){a.v.x*=-.4;a.v.z*=-.4;}else{a.v.y*=-.3;a.v.x*=.67;a.v.z*=.67;a.spin*=.48;}
    if(q.y<1)a.p.y=1.03;
   }else a.p=q;
  }else{a.p+=a.v*dt;a.v*=1-dt*(a.kind==2?2.45f:.68f);}
 }
 for(auto& g:chunksFall)if(g.life>0){
  g.life-=dt;g.v.y-=31*dt;g.p+=g.v*dt;g.ang+=g.spin*dt;
  Frame f=frame(g.p,g.ang.y,g.ang.x).roll(g.ang.z);
  bool smash=g.p.y<1+g.extent;
  if(!smash&&g.v.y< -6)for(int j=0;j<g.n;j+=1+g.n/130)if(at(f.at(loose[g.start+j].p))){smash=true;break;}
  if(smash){
   for(int i=0;i<g.n;i+=1+g.n/190){
    auto b=loose[g.start+i];V p=f.at(b.p);p.y=mx(p.y,1.3);
    emit(p,noise(6)+up*5,1.2f+rf()*3,.82,b.c);
    if(!(i%5))emit(p,noise(2)+up*3,.86,1.04,0xb0a28e,1);
   }
   if(g.n>=18)play(FALL,.67);g.life=0;
  }
 }
}
void drawBits(){
 for(auto& a:dust)if(a.life>0){
  float t=a.life/a.maxLife,s=a.size*cut(t*4)*(a.kind==1?1.7f-t:1.f);
  box(frame(a.p,a.angle*.72f,a.angle),{},uni(s),a.col,a.kind==2);
 }
 for(auto& g:chunksFall)if(g.life>0){
  Frame f=frame(g.p,g.ang.y,g.ang.x).roll(g.ang.z);
  for(int i=0;i<g.n;i++){auto a=loose[g.start+i];box(f,a.p,uni(1),a.c);}
 }
 for(auto& r:rockets)if(r.life>0){
  V d=r.v.unit();rod(r.p-d*.95f,r.p,.31,0x677535);rod(r.p-d*1.5f,r.p-d*.94f,.32,0xff9632,1);
 }
 for(auto& a:beams)if(a.t>0)rod(a.a,a.b,.031f,0xffd073,1);
}
