#pragma once
#include "physics.h"
float sprint,fireClock,carCam,footClock,resetPrompt;
int mouseTap;
#include "grenades.h"
void reset(bool task){
 throwing={};memset(fallen,0,sizeof fallen);
 if(rooftop)makeRoof();else makeCity();soloHP=100;soloFlash=soloSpawn=0;challenge=task;remain=150;gameTime=0;
 pl={{4,1.02,13},{},.16,.101,0,true};
 for(int i=0;i<3;i++)ammo[i]=mags[i];
 shopping=false;clearGrenades();soloKit={8000,challenge?starter:255,challenge?5.f:0.f};weapon=SIDEARM;frags=score=nf=np=0;nearCar=-1;hint=7;
 for(int i=0;i<6;i++)carDrop[i]=carFall[i]=carTilt[i]=0;
 trainX=5;trainV=16;trainWait=trainHorn=0;trainBroken=0;derailed=freight=false;
 shake=kick=aim=flash=hitMark=reload=stun=power=sprint=engine=rumble=resetPrompt=fireClock=walkAmt=footClock=delay=0;
 swapAnim=.35;memset(dust,0,sizeof(dust));memset(rockets,0,sizeof(rockets));memset(beams,0,sizeof(beams));memset(chunksFall,0,sizeof(chunksFall));
 memset(sounds,0,sizeof(sounds));looseStart=0;
}
bool body(V p,float height=heightNow(),float radius=.47f){
 int x0=fl(p.x-radius),x1=fl(p.x+radius),z0=fl(p.z-radius),z1=fl(p.z+radius);
 for(int y=fl(p.y+.00001f);y<=fl(p.y+height);y++)for(int x=x0;x<=x1;x++)for(int z=z0;z<=z1;z++)if(get(x,y,z))return true;
 return false;
}
bool carAt(V p,int skip=-1){
 for(int i=0;i<carN;i++)if(i!=skip){
  Car& c=cars[i];V d=p-c.p;
  if(d.len2()<39&&d.y<3.36&&d.y>-2.9&&ab(dot(d,side(c.yaw)))<2.35&&ab(dot(d,front(c.yaw)))<4.53)return true;
 }
 return false;
}
// This clearance is larger than the generic centre-point test for traffic.
bool overlapCar(V p,V base,const Car& c,float h){
 V d=p-base;
 if(d.len2()>64||d.y>=(c.van?4.4f:3.55f)||d.y+h<=0)return false;
 return ab(dot(d,side(c.yaw)))<2.77f&&ab(dot(d,front(c.yaw)))<4.96f;
}
int carContact(V p,float h=standingHeight){
 for(int i=0;i<carN;i++)if(overlapCar(p,cars[i].p,cars[i],h))return i;
 return -1;
}
bool clearFeet(V p){
 return ab(p.x)<186.8f&&ab(p.z)<186.8f&&at(p-up*.1f)&&!body(p,standingHeight,.62f)&&carContact(p)<0;
}
bool exitSpace(V q,V& result){
 // Check the actual ground level and require a way to walk out of the spot.
 q.y=1;
 while(q.y<=3&&at(q+up*.1f))q.y++;
 if(q.y>3||!clearFeet(q))return false;
 int open=0;bool passage=false;
 for(int j=0;j<8;j++){
  V v=q,dir=side(PI*.25f*j)*.83f;
  for(int n=0;n<10;n++){
   v+=dir;
   if(!clearFeet(v)){
    if(clearFeet(v+up))v+=up;else if(clearFeet(v-up))v-=up;else break;
   }
   if(n==0)open++;
   if(n==9)passage=true;
  }
 }
 if(open<3||!passage)return false;
 result=q;return true;
}
bool dismountSpot(int index,V& out){
 const Car& a=cars[index];
 V right=side(a.yaw),forward=front(a.yaw),start=a.p+up*2.52f;
 // Prefer the two sides. Test the front, back and corners if doors are blocked.
 for(int j=0;j<12;j++){
  float s=j%2?1.f:-1.f;
  int pair=j/2;
  V q=a.p+(pair==3?forward*(s*5.94f):
     right*(s*3.66f)+forward*(pair==0?0:pair==1?2.45f:pair==2?-2.45f:pair==4?4.95f:-4.95f));
  V delta=flat(q-a.p);
  if(ray(start,delta.unit(),delta.len(),false).i<0&&exitSpace(q,out))return true;
 }
 // Even with the car boxed in, put the player on clear pavement, never the roof.
 for(int r=4;r<=32;r++)for(int i=0;i<32;i++)
  if(exitSpace(a.p+side(a.yaw+TAU*i/32)*r,out))return true;
 for(int r=0;r<=176;r+=8)for(int j=0;j<4;j++)if(exitSpace(side(PI*.5f*j)*r,out))return true;
 return false;
}
void leaveCar(int index,bool emergency){
 V spot;
 if(!dismountSpot(index,spot))return;
 Car& a=cars[index];
 if(driving==index){a.parked=true;a.speed=0;driving=-1;}
 pl.p=spot;pl.v={};pl.ground=true;pl.crouch=0;pl.pitch=0;
 engine=sprint=walkAmt=0;swapAnim=.3;nearCar=-1;
 if(!emergency)play(DOOR);
}
namespace Net {float mobility();}
void movePlayer(float dt){
 bool low=held[17]||held['C'];
 if(low)pl.crouch=mn(1,pl.crouch+dt*7);
 else if(pl.crouch>0&&!body(pl.p,standingHeight))pl.crouch=mx(0,pl.crouch-dt*6);
 float x=held['D']-held['A'],z=held['W']-held['S'];
 V dir=front(pl.yaw)*z+side(pl.yaw)*x;
 bool moving=dir.len2()>.1;
 sprint=lerp(sprint,held[16]&&!pl.crouch&&moving&&!held[1]&&!held[2]?1:0,cut(dt*8));
 walkAmt=lerp(walkAmt,moving&&pl.ground?1:0,cut(dt*10));
 V want=dir.unit()*lerp(9.6f+6.6f*sprint-4*aim,4.6f-1.6f*aim,pl.crouch);
 if(Net::playing)want*=Net::mobility();
 float acc=cut(dt*(pl.ground?13:3));
 pl.v.x=lerp(pl.v.x,want.x,acc);pl.v.z=lerp(pl.v.z,want.z,acc);
 if(tap[32]&&pl.ground&&!pl.crouch){pl.v.y=14;pl.ground=false;play(STEP);}
 pl.v.y-=36*dt;
 for(int k=0;k<2;k++){
  V p=pl.p+(k?east*pl.v.x:south*pl.v.z)*dt;
  if(ab(p.x)>187||ab(p.z)>187)continue;
  if(carContact(p,heightNow())>=0)continue;
  if(!body(p))pl.p=p;
  else if(pl.ground&&!body(p+up*1.03f)){pl.p=p+up*1.03f;pl.v.y=0;}
 }
 V q=pl.p+up*(pl.v.y*dt);pl.ground=false;
 if(body(q)|| (pl.v.y<=0&&body(q-up*.006f))){
  if(pl.v.y<=0){pl.ground=true;if(pl.v.y< -11)play(STEP);if(pl.v.y< -29){if(Net::playing)Net::landing(pl.v.y);else soloDamage(int((-pl.v.y-29)*3));}pl.p.y=fl(pl.p.y+.025f);}
  pl.v.y=0;
 }else pl.p=q;
 if(pl.p.y< -2||body(pl.p)){pl.p.y+=1.02;pl.v.y=0;}
 if(pl.p.y>63)pl.p.y=63;
 float speed=flat(pl.v).len();
 pl.step+=dt*speed*1.08f;
 footClock-=dt;
 if(pl.ground&&moving&&speed>2&&footClock<=0){footClock=.38f-sprint*.13f+pl.crouch*.18f;play(STEP,.46f-.2f*pl.crouch);}
}
void traffic(float dt,bool active){
 if(rooftop){rumble=0;return;}
 trainHorn-=dt;
 for(int i=0;i<6;i++){
  int x=fl(trainX-23*i);
  if(x<=-182||x>=182)continue;
  int intact[2]={};
  for(int s=0;s<2;s++)for(int k=-2;k<=2;k++)
   intact[s]+=!!get(x-7+14*s,11,RAIL+k);
  int lost=(!intact[0])+(!intact[1]);
  if(lost>0){
   if(!derailed){play(FALL,.93);derailed=true;trainBroken=i;}
   float limit=lost==2?11.f:3.1f;
   carFall[i]+=32*dt;
   carDrop[i]=mx(carDrop[i],mn(limit,carDrop[i]+carFall[i]*dt));
   carTilt[i]=cut((!!intact[1]-!!intact[0])*carDrop[i]*.095f,-.37,.37);
  }
 }
 if(derailed){
  trainV=mx(0,trainV-45*dt);if(trainV==0)trainWait+=dt;
  if(trainWait>17){for(int i=0;i<6;i++)carDrop[i]=carFall[i]=carTilt[i]=0;trainX=-213;freight=!freight;trainWait=0;derailed=false;trainV=19;}
 }
 float prevX=trainX;trainX+=dt*trainV;if(trainX>339){trainX=-216;freight=!freight;trainV=freight?21:17;}
 if(active&&prevX< -52&&trainX>=-52&&trainHorn<0){play(HORN,.61);trainHorn=6;}
 rumble=active?cut(1-(ab(pl.p.z-RAIL)+mx(0,ab(pl.p.x-trainX+57)-65))/60)*trainV*.037f:0;
 if(active&&pl.p.y>10&&pl.p.y<19.7&&ab(pl.p.z-RAIL)<3.8&&pl.p.x<trainX+12&&pl.p.x>trainX-127){
  pl.p.z=RAIL+4.4;pl.v.z=11;pl.v.y=5;shake=.35;
 }
 for(int i=0;i<carN;i++){
  Car& a=cars[i];
  if(a.hp<=0){
   if(active&&rf()<4*dt)emit(a.p+up*2,noise(.7f)+up*4,1.23f,.84f,0x4c4946,1);
   if(a.momentum.len2()>.002f||a.p.y>2.05f){
    a.momentum.y-=34*dt;
    V q=a.p+a.momentum*dt;
    float floorH=get(fl(q.x),1,fl(q.z))?2:1;
    if(at(q+up*1.6f)||ab(q.x)>188||ab(q.z)>188){a.momentum.x*=-.37f;a.momentum.z*=-.37f;q.x=a.p.x;q.z=a.p.z;}
    if(q.y<=floorH){
     if(a.momentum.y< -6)play(DOOR,cut(22/(a.p-pl.p).len(),.07,.75));
     q.y=floorH;a.momentum.y=a.momentum.y< -3?-a.momentum.y*.32f:0;
     a.momentum*=1-4*dt;a.spin*=1-6*dt;
    }
    a.p=q;a.roll+=a.spin*dt;
   }
   if(a.p.y<=2.02f)a.roll=lerp(a.roll,PI*fl(a.roll/PI+.5f),cut(5*dt));
   continue;
  }
  if(i==driving||a.parked)continue;
  V d=front(a.yaw);V q=a.p+d*(a.speed*dt);
  if(a.panic>0){a.panic-=dt;V backup=a.p-d*(7*dt);if(!carAt(backup-d*4.3,i)&&!(active&&driving<0&&overlapCar(pl.p,backup,a,heightNow())))a.p=backup;continue;}
  bool wait=false;
  int lane=i/20;float u=lane?a.p.x:a.p.z;
  if(roadGap(fl(u))>=14&&roadGap(fl(u))<=16&&roadGap(fl(u+dot(d,V{1,0,1})*3))<14)
    wait=int(gameTime/7)%2!=lane;
  if(active&&flat(pl.p-a.p).len2()<52&&dot(pl.p-a.p,d)>.1&&ab(dot(pl.p-a.p,side(a.yaw)))<2.75)wait=true;
  if(active&&driving<0&&overlapCar(pl.p,q,a,heightNow()))wait=true;
  if(!wait&&!carAt(q+d*4.38f,i))a.p=q;
  else if(active&&driving>=0&&flat(a.p-pl.p).len2()<100)a.panic=.52f;
  if(a.p.x>194)a.p.x=-194;if(a.p.x< -194)a.p.x=194;
  if(a.p.z>194)a.p.z=-194;if(a.p.z< -194)a.p.z=194;
 }
 for(int i=0;i<peopleN;i++){
  auto& a=people[i];
  if(a.down){updateDown(a,dt);continue;}
  if(a.burn>0){
   a.burn=mx(0,a.burn-dt);a.burnTick-=dt;
   if(a.burnTick<=0){a.burnTick+=.32f;a.hp-=9;
    if(a.hp<=0){a.burn=0;knockDown(i,front(a.yaw));continue;}
   }
  }
  for(int j=0;j<carN;j++)if((a.p-cars[j].p).len2()<34&&a.panic<.1){
   V d=a.p-cars[j].p;a.yaw=atan2(d.x,-d.z);a.panic=1.1;
  }
  float speed=a.panic>0?7.8:2.1f+(i%7)*.15f;a.pain=mx(0,a.pain-dt);
  if(a.pain>0&&(a.wound==2||a.wound==3))speed*=.54f+.2f*sn(a.stride);
  a.stride+=dt*speed*2.67f;
  if(a.panic>0){a.panic-=dt;if(a.panic<=0)a.yaw=a.route*PI/2;}
  V q=a.p+front(a.yaw)*dt*speed;q.y=get(fl(q.x),1,fl(q.z))?2:1;
  if((active&&flat(q-pl.p).len2()<2.3f)||at(q+up*.2f)||at(q+up*1.85f)||ab(q.x)>183||ab(q.z)>183||carAt(q)){a.yaw+=PI*.5f;a.route=(a.route+1)%4;}
  else a.p=q;
 }
}
void vehicle(float dt){
 nearCar=-1;float best=7.6f;
 if(driving<0){
  for(int i=0;i<carN;i++){
   auto& c=cars[i];float l=(pl.p-c.p).len();
   if(c.hp>0&&l<best&&(!Net::playing||!Net::occupied(i))){best=l;nearCar=i;}
  }
  if(tap['E']&&nearCar>=0){
   driving=nearCar;Car& a=cars[driving];a.parked=true;
   pl.yaw=a.yaw;pl.pitch=-.22f;carCam=0;play(DOOR);pl.v={};pl.crouch=reload=aim=sprint=walkAmt=0;
  }
 }else if(tap['E']){
  leaveCar(driving);
 }
 if(driving<0){engine=0;return;}
 Car& a=cars[driving];float gas=held['W']-held['S'],turn=held['D']-held['A'];
 a.speed=cut(a.speed+gas*dt*24,-16,48);a.speed*=1-dt*(held[32]?5.5f:gas?.21f:1.04f);
 float rot=turn*dt*cut(a.speed/8,-1,1)*1.57f;
 a.yaw+=rot;pl.yaw+=rot;
 if(!held[2]){pl.yaw+=wrap(a.yaw-pl.yaw)*cut(4*dt);pl.pitch=lerp(pl.pitch,-.23,cut(dt*4));}
 V d=front(a.yaw),q=a.p+d*(dt*a.speed);q.y=1;
 V lead=q+d*(a.speed>=0?4.18f:-4.18f);
 bool stop=ab(lead.x)>187||ab(lead.z)>187;
 if(carAt(lead,driving)){
  for(int j=0;j<carN;j++)if(j!=driving){
   auto& b=cars[j];V diff=lead-b.p;
   if(ab(dot(diff,side(b.yaw)))>2.36f||ab(dot(diff,front(b.yaw)))>4.54f||ab(diff.y)>3)continue;
   V force=d*(a.speed>=0?1:-1);
   V push=b.p+force*(dt*mx(5,ab(a.speed)*.94f));
   if(!at(push+up*2+force*3)&&!carAt(push+force*3.4f,j)&&ab(push.x)<186&&ab(push.z)<186){
    b.p=push;if(ab(a.speed)>10){
     b.yaw+=rr(.5f);b.parked=true;b.speed=0;play(DOOR);shake=.3;chips(lead+up,chrome,13,7);a.speed*=.46f;
    }
   }else stop=true;
  }
 }
 bool crash=false;
 for(int k=-2;k<=2;k++){
  V p=lead+side(a.yaw)*(.93f*k);
  for(int j=2;j<=4;j++)if(get(fl(p.x),j,fl(p.z))){
   if(ab(a.speed)>9){chips({p.x,float(j),p.z},get(fl(p.x),j,fl(p.z)),3,6);removeBlock(fl(p.x),j,fl(p.z));crash=true;}
   else stop=true;
  }
 }
 if(crash){a.speed*=.84;shake=.21;play(CHIP);lastBlast=lead;}
 if(stop){if(ab(a.speed)>5){shake=.3;play(DOOR);}a.speed*=-.2f;}
 else a.p=q;
 if(get(fl(a.p.x),1,fl(a.p.z)))a.p.y=2;
 pl.p=a.p+up*2;engine=ab(a.speed)+1;
}
void setGun(int k){
 if(k==weapon||!equipment().owns(k))return;weapon=k;swapAnim=.33f;reload=kick=flash=0;fireClock=.2;aim=0;play(LOAD);
}
bool purchase(int id){
 if(equipment().buy<=0||driving>=0||!equipment().acquire(id))return false;
 if(id<4)setGun(id);return true;
}
void swing(){
 if(fireClock>0||(!tap[1]&&!held[1]))return;
 fireClock=.48f;kick=1;flash=aim=reload=0;play(SWISH);
 V p=playerEye(),d=look();Ray a=ray(p,d,4.2f);
 if(Net::playing){
  Net::intercept(a,p,d,Net::activeSlot);
  if(Net::hosting)Net::effect(4,p,a.p);
 }
 if(a.enemy>=0){Net::directHit(a,d);hitMark=.14f;}
 else if(a.person>=0){hurtPerson(a,d);hitMark=.12f;}
 else if(a.i>=0){
  U c=cells[a.i];chips(a.p,c,4,3);
  if((c>>24)==GLASS||(c>>24)==WOOD||(c>>24)==LEAF){
   removeBlock(cx(a.i),cy(a.i),cz(a.i));hitMark=.1f;
  }
 }
}
void shooting(float dt){
 for(int id=4;id<8;id++)if(tap[49+id]&&equipment().owns(id)){
  throwing={id,0,false};reload=aim=flash=kick=0;swapAnim=.18f;play(LOAD,.4f);
 }
 if(wheel)throwing={};
 for(int j=0;j<4;j++)if(tap[49+j]&&equipment().owns(j))throwing={};
 if(throwing.id){
  if(tap[1]&&!throwing.pulled){throwing.pulled=true;play(CLICK);}
  if(throwing.pulled){
   if(held[1])throwing.power=cut(throwing.power+dt/1.2f);
   else if(fireClock<=0){toss(throwing.id,throwing.power);throwing={};}
  }
  return;
 }
 if(wheel)for(int j=1;j<=4;j++){
  int next=(weapon+(wheel>0?3:1)*j)%4;
  if(equipment().owns(next)){setGun(next);break;}
 }
 for(int i=0;i<4;i++)if(tap[49+i])setGun(i);
 if(weapon==KNIFE){swing();return;}
 aim=lerp(aim,held[2]&&reload<=0?1:0,cut(dt*14));
 if(reload>0){
  float prev=reload;reload-=dt;
  if(prev>.32f&&reload<=.32f)play(LOAD,.87);
  if(reload<=0){ammo[weapon]=mags[weapon];reload=0;}
  return;
 }
 if((tap['R']||(!ammo[weapon]&&fireClock<=0))&&ammo[weapon]<mags[weapon]){
  reload=reloadSecs[weapon];play(LOAD,.88);return;
 }
 if(fireClock>0||(!tap[1]&&!(weapon==1&&held[1]))||!ammo[weapon])return;
 ammo[weapon]--;fireClock=weapon==0?.21f:weapon==1?.094f:.45f;
 play(weapon==0?SHOT:weapon==1?RIFLE:ROCKET);
 V p=playerEye(),d=look();
 if(weapon==1)d=(d+noise((1-aim*.8f)*(.0029f+kick*.009f))).unit();
 V right=side(pl.yaw);
 V start=p+d*.94f+right*(.36f-.23f*aim)-up*.32f;
 kick=weapon==1?.57f:1;flash=.074f;shake=weapon==2?.21f:.055f;
 pl.pitch=cut(pl.pitch+(weapon==1?.009f:.024f)*(1-aim*.38f),-1.49,1.49);
 if(weapon==2){
  if(Net::playing&&Net::hosting)Net::effect(2,start,p+d);
  for(auto& a:rockets)if(a.life<=0){a={p,d*93,4.4,Net::activeSlot};break;}
 }else{
  emit(start,right*5+up*3+noise(),1.1,.105,0xeabd55);
  Ray a=ray(p,d,310);if(Net::playing)Net::intercept(a,p,d,Net::activeSlot);if(Net::playing&&Net::hosting)Net::effect(weapon,start,a.p);beams[beamPtr++%12]={start,a.p,.042};
  if(a.enemy>=0){Net::directHit(a,d);hitMark=.14f;}else if(a.person>=0){
   hurtPerson(a,d);hitMark=.1;
  }else if(a.i>=0){
   U col=cells[a.i];V b=a.p+a.n*.13;chips(b,col,7,5);hitMark=.1;
   if(cy(a.i)>0){
    lastBlast=a.p;removeBlock(cx(a.i),cy(a.i),cz(a.i));
    if((col>>24)==BARREL)explode(b,6.45,Net::activeSlot);
    if((col>>24)==GLASS){
     play(CHIP);for(int k:offsets){
      int j=a.i+k;if(U(j)<T&&(cells[j]>>24)==GLASS&&ri(3))removeBlock(cx(j),cy(j),cz(j));
     }
    }
   }
  }else if(a.car>=0){
   auto& c=cars[a.car];chips(a.p,c.paint,7,6);hitMark=.09;
   if(c.hp>0&&(c.hp-=weapon?1:1.5f)<=0){c.hp=1;explode(c.p+up*2,6.2f,Net::activeSlot);}
  }else if(a.train>=0){chips(a.p,amber,9,7);hitMark=.09;}
 }
 alert(p,26);
}
void updateActor(float dt){
 float k=.00205f*sens*(1-aim*.5f);
 pl.yaw+=mdx*k;pl.pitch=cut(pl.pitch-mdy*k,-1.48,1.48);
 hint-=dt;resetPrompt-=dt;shake=mx(0,shake-dt*1.8);kick=mx(0,kick-dt*(weapon==KNIFE?2.45f:5.7f));
 fireClock-=dt;swapAnim=mx(0,swapAnim-dt);flash-=dt;hitMark-=dt;stun-=dt;
 if(equipment().buy>0){for(int j=0;j<4;j++)if(tap[49+j])setGun(j);return;}
 if(driving>=0&&cars[driving].hp<=0)leaveCar(driving,true);
 vehicle(dt);if(driving>=0)throwing={};
 if(driving<0){movePlayer(dt);shooting(dt);}
}
void update(float dt){
 if(mode==MENU||(mode!=PLAY&&backTo==MENU&&mode!=FINISHED&&mode!=PAUSED)){
  gameTime+=dt*.32f;traffic(dt*.32f,false);return;
 }
 if(mode!=PLAY)return;
 gameTime+=dt;
 power=mx(0,power-dt*6.2);delay-=dt;
 soloFlash=mx(0,soloFlash-dt);
 soloKit.blind=mx(0,soloKit.blind-dt);
 if(soloHP>0&&soloKit.buy>0){updateActor(dt);soloKit.buy=mx(0,soloKit.buy-dt);return;}
 tickGrenades(dt);
 if(soloHP>0)updateActor(dt);
 else if((soloSpawn-=dt)<=0){
  if(driving>=0){cars[driving].speed=0;cars[driving].parked=true;}
  driving=nearCar=-1;engine=aim=reload=shake=kick=walkAmt=sprint=0;soloHP=100;throwing={};soloKit={8000,challenge?starter:255,challenge?5.f:0.f};weapon=SIDEARM;
  V spot={4,1,13};if(!clearFeet(spot))for(int j=1;j<100;j++){V q=spot+side(2.4f*j)*(.5f*j);if(clearFeet(q)){spot=q;break;}}
  pl={spot,{},.16f,.101f,0,true};for(int i=0;i<3;i++)ammo[i]=mags[i];
 }
 traffic(dt,true);tickBits(dt);
 if(driving<0){
  int i=carContact(pl.p,heightNow());
  if(i>=0)leaveCar(i,true);
 }
 if(challenge){
  remain=mx(0,remain-dt);
  for(auto& t:targets)if(!t.gone&&!at(t.p)){t.gone=true;frags++;play(GLINT);}
  if(remain<=0||frags==6){mode=FINISHED;capture(false);engine=rumble=0;}
 }
}
void scene(){
 nb=0;
 if(mode==MENU||mode==ROOMS||mode==LOBBY_SCREEN||((mode==SETTINGS||mode==HOW)&&backTo==MENU)){
  if(rooftop){
   eye={46+sn(tm*.1f)*6,65,57};view=frame(eye,-.48f+sn(tm*.1f)*.03f,-.41f);lens=64*PI/180;
  }else{
  eye={6.6f+sn(tm*.15f)*1.5f,10.2f+cs(tm*.23f)*.38f,13};
  view=frame(eye,-.285f+.018f*sn(tm*.19f),.046);lens=64*PI/180;}
 }else if(Net::playing&&Net::spectator()){
 }else if(driving>=0){
  Car& a=cars[driving];V p=a.p+up*5;V dir=-look();
  float dis=mn(17,ray(p,dir,18,false).d-.43f);
  eye=p+dir*mx(1,dis);view=frame(eye,pl.yaw,pl.pitch-.099f);lens=78*PI/180;
 }else{
  eye=playerEye()+noise(shake*.18f)+Net::cameraOffset;
  view=frame(eye,pl.yaw+Net::lookOffset.x+rr(.013)*shake,cut(pl.pitch+Net::lookOffset.y+rr(.017)*shake,-1.48,1.48)).roll(.0037f*sn(pl.step)*walkAmt);
  lens=(fov-aim*24+sprint*4)*PI/180;
 }
 details();drawBits();if(mode==PLAY||mode==PAUSED)drawGrenades();if(Net::playing){Net::drawPlayers();Net::drawObjective();}render();
}
