#pragma once
#include "game.h"
#include "transport.h"
namespace Net{
struct Actor{
 Player player;ThrowState hand;
 int car,gun,rounds[3],nearby;
 float load,zoom,recoil,flame,hit,change,wobble,run,walk,firing,foot,drive,shock,help;
 void save(){
  hand=throwing;player=pl;car=driving;gun=weapon;nearby=nearCar;
  for(int i=0;i<3;i++)rounds[i]=ammo[i];
  load=reload;zoom=aim;recoil=kick;flame=flash;hit=hitMark;change=swapAnim;
  wobble=shake;run=sprint;walk=walkAmt;firing=fireClock;foot=footClock;drive=engine;shock=stun;help=hint;
 }
 void use()const{
  throwing=hand;pl=player;driving=car;weapon=gun;nearCar=nearby;
  for(int i=0;i<3;i++)ammo[i]=rounds[i];
  reload=load;aim=zoom;kick=recoil;flash=flame;hitMark=hit;swapAnim=change;
  shake=wobble;sprint=run;walkAmt=walk;fireClock=firing;footClock=foot;engine=drive;stun=shock;hint=help;
 }
};
struct Input{
 U heldBits,pressed,seq;int scroll,order;float yaw,pitch;
};
struct Peer{
 bool here,bot;int choice;char name[13];Actor actor;Input command;int cursor;U ack;float age;
};
Peer peers[NPLAY];
int me=-1;
bool session,relay,waiting;int localChoice;
Key secret;U ip;
char invite[17],nickname[13],typedCode[17],serverIP[16],notice[140];
const U colors[]={0xffac27,0x56eada,0xff8653,0x87baff,0xb1e871,0xf6a7c7,0xb697ff,0xf5ebbf,0x68beff,0xd1e485};
Sock listener=invalid;
Link links[NPLAY];
float keepTimer,syncClock,connectAge,rateClock;
int deleted[T],deletedCount;
constexpr int keys[]={'W','A','S','D',16,17,'C',32,1,2,'R','E','1','2','3','F','4','5','6','7','8'};
Input toSend;V pendingLook;V totals[256];U seq;
int count(){int n=0;for(auto& a:peers)if(a.here)n++;return n;}
bool occupied(int i){
 for(int j=0;j<NPLAY;j++)if(j!=activeSlot&&peers[j].here&&peers[j].actor.car==i)return true;
 return false;
}
void record(int cell){if(deletedCount<T)deleted[deletedCount++]=cell;}
struct FX {int type,slot;V a,b;};
FX effects[128];int effectN;
void effect(int type,V a,V b){if(!practice&&effectN<128)effects[effectN++]={type,activeSlot,a,b};}
void status(const char* txt){copyStr(notice,txt,139);}
void defaults(int i){
 Peer& p=peers[i];p.command={};p.ack=0;p.cursor=0;
 p.actor={};auto& a=p.actor;a.car=a.nearby=-1;a.gun=0;a.change=.35f;a.help=5;
 for(int k=0;k<3;k++)a.rounds[k]=mags[k];
 V base={4.f-(i%4)*2.65f,1,13.f+(i/4)*3.25f};
 if(!clearFeet(base)){
  V q=base;for(int j=1;j<=16;j++){q=base+side(j*2.39f)*(.7f*j);if(clearFeet(q)){base=q;break;}}
 }
 a.player={base,{},.16f,.101f,0,true};
}
#include "match.h"
#include "bots.h"
void stop(const char* why=nullptr){
 rooftop=practice=false;mapId=rule=0;roomLimit=NPLAY;botChoice=-1;watch=-1;match={};memset(unit,0,sizeof(unit));
 if(listener!=invalid){closeFd(listener);listener=invalid;}
 for(auto& l:links)l.close();
 session=waiting=playing=hosting=false;me=-1;activeSlot=0;relay=false;
 for(auto& p:peers)p={};
 cameraOffset=lookOffset=pendingLook={};deletedCount=effectN=0;toSend={};
 seq=0;secret=0;invite[0]=0;engine=rumble=0;
 if(why){mode=ROOMS;backTo=MENU;capture(false);reset(false);status(why);}
}
void roster();
void sendTo(int i,int kind,const Packet& p){
 if(practice||(i&&peers[i].bot&&kind!=ERRORMSG))return;
 if(hosting&&!relay)links[i].frame(kind,i,p);
 else links[0].frame(kind,hosting?i:0,p);
}
void broadcast(int kind,const Packet& p){
 if(practice)return;
 if(relay){if(count()>1)links[0].frame(kind,255,p);}
 else for(int i=1;i<NPLAY;i++)if(peers[i].here)sendTo(i,kind,p);
}
void roster(){
 if(!playing)assign();
 msg.init();msg.w(rule);msg.w(mapId);msg.w(cap());msg.w(botsOn());
 for(int i=0;i<NPLAY;i++){msg.w(peers[i].here);msg.w(peers[i].bot);msg.w(peers[i].choice);msg.w(unit[i].team);msg.writeName(peers[i].name);}
 broadcast(ROSTER,msg);
}
void changeRule(int next){
 if(!hosting||playing||next==rule)return;
 for(auto& p:peers)p.choice=0;
 rule=next;roomLimit=maxSeats();notice[0]=0;roster();
}
bool pickTeam(int i,int pick){
 if(playing||practice||!roundMode()||U(pick)>2||U(i)>=NPLAY||!peers[i].here||peers[i].bot||(!hosting&&i!=me))return false;
 if(pick&&reserved(pick,i)>=maxSeats()/2){
  if(i==me)status("Команда заполнена. Выбери другую команду или авто.");
  else{msg.init();sendTo(i,TEAM,msg);}
  return false;
 }
 if(i==me)notice[0]=0;
 if(hosting){peers[i].choice=pick;notice[0]=0;roster();}
 else{msg.init();msg.w(rule);msg.w(pick);sendTo(0,TEAM,msg);}
 return true;
}
void playerName(int i,const char* s){
 if(*s)copyStr(peers[i].name,s,12);
 else{copyStr(peers[i].name,"PLAYER",12);if(i==9){peers[i].name[6]='1';peers[i].name[7]='0';}else peers[i].name[6]='1'+i;}
}
void lobby(){
 playing=rooftop=false;dropBots();match={};watch=-1;notice[0]=0;mode=LOBBY_SCREEN;backTo=MENU;capture(false);reset(false);
 cameraOffset=lookOffset=pendingLook={};effectN=deletedCount=0;seq=0;toSend={};
 for(int i=0;i<NPLAY;i++)if(peers[i].here)defaults(i);
 if(hosting){msg.init();broadcast(LOBBY,msg);roster();}
}
void beginRound(){
 memset(bodies,0,sizeof bodies);
 rooftop=mapId==1;watch=-1;gotState=hosting;
 reset(false);playing=true;effectN=deletedCount=0;syncClock=rateClock=0;
 memset(minds,0,sizeof(minds));
 initRound();
 cameraOffset=lookOffset=pendingLook={};seq=0;toSend={};memset(totals,0,sizeof(totals));
 mode=PLAY;backTo=PAUSED;peers[me].actor.use();mdx=mdy=0;wheel=0;
 tap[1]=held[1]=false;capture(focused);
 if(!focused)mode=PAUSED;
 if(hosting){msg.init();broadcast(START,msg);}
}
void startMatch(){
 if(hosting&&!practice&&roundMode()&&!botsOn()&&humans()>=2){
  assign();bool both=false;
  for(int i=1;i<NPLAY;i++)if(peers[i].here&&unit[i].team!=unit[0].team)both=true;
  if(!both){status("Нужен соперник. Смените команду или включите ботов.");return;}
 }
 if(hosting&&!practice&&rule!=FREE&&!botsOn()&&humans()<2){
  status("Без ботов нужно хотя бы два игрока. Пригласи друга или включи ботов.");return;
 }
 match={};
 for(int i=0;i<NPLAY;i++){int team=unit[i].team;unit[i]={};unit[i].team=team;}
 if(hosting){addBots();assign();roster();}
 beginRound();
}
void localLobby(){
 stop();practice=hosting=session=true;me=0;rule=DM;mapId=1;
 peers[0].here=true;playerName(0,nickname);lobby();
}
void hello(int kind){
 msg.init();msg.w4(MAGIC);msg.w8(secret);msg.writeName(nickname);
 links[0].frame(kind,0,msg);
}
bool dial(U address){
 Sock s=openSocket(address,false);
 if(s==invalid){stop("Нет соединения. Проверь адрес и сеть.");return false;}
 links[0].attach(s);waiting=true;connectAge=0;return true;
}
bool create(U address,bool throughServer){
 stop();notice[0]=0;
 if(!readyNet()||!address){status("Проверь адрес сети.");return false;}
 secret=randomKey()&0xffffffffffULL;
 if(!secret){status("Не удалось создать код.");return false;}
 me=0;ip=address;relay=throughServer;hosting=session=true;
 makeCode(invite,ip,secret,relay);peers[0].here=true;playerName(0,nickname);keepTimer=0;
 if(relay){if(!dial(ip))return false;hello(CREATE);return true;}
 listener=openSocket(ip,true);
 if(listener==invalid){stop("Адрес недоступен или порт 38642 занят.");return false;}
 lobby();return true;
}
bool join(const char* code){
 char copy[17];copyStr(copy,code,16);stop();notice[0]=0;
 if(!decode(copy,ip,secret,relay)){status("Проверь все 16 знаков кода.");return false;}
 copyStr(invite,copy,16);
 if(!readyNet()||!dial(ip))return false;
 session=true;keepTimer=0;hello(JOIN);return true;
}
void clearSlot(int i){
 int c=peers[i].actor.car;if(playing&&c>=0&&c<carN){cars[c].speed=0;cars[c].parked=true;}
 for(auto& g:grenades)if(g.owner==i)g.owner=-1;
 for(auto& r:rockets)if(r.life>0&&r.owner==i)r.owner=-1;
 for(int j=0;j<np;j++)if(pendingOwner[j]==i)pendingOwner[j]=-1;
 peers[i]={};unit[i]={};minds[i]={};
 for(auto& u:unit)u.dealt[i]={};
}
void removePeer(int i){
 if(!peers[i].here||peers[i].bot)return;
 clearSlot(i);
 if(playing&&!practice&&rule==DM&&botsOn()&&!match.reason){
  makeBot(i);spawn(i,true);
 }
 roster();
}
void admit(int i,const char* n){
 if((playing&&roundMode())||humans()>=cap()){
  msg.init();msg.w(playing&&roundMode()?2:1);sendTo(i,ERRORMSG,msg);
  if(!relay){links[i].flush();links[i].failed=true;}
  return;
 }
 // A joining friend takes a bot's place, including when slot IDs have gaps.
 if(peers[i].bot)clearSlot(i);
 else if(playing&&rule==DM&&count()>=cap()){
  for(int j=NPLAY-1;j>0;j--)if(peers[j].bot){clearSlot(j);break;}
 }
 peers[i]={};unit[i]={};peers[i].here=true;playerName(i,n);spawn(i,playing);
 msg.init();msg.w(i);sendTo(i,WELCOME,msg);roster();
 if(playing){msg.init();sendTo(i,START,msg);}
}
void gather(Input& c){
 c.heldBits=0;
 if(mode!=PLAY||!focused||match.reason||dead())return;
 for(int i=0;i<21;i++){
  if(held[keys[i]])c.heldBits|=1u<<i;
  if(tap[keys[i]])c.pressed|=1u<<i;
 }
 if(wheel)c.scroll=wheel>0?1:-1;
 c.yaw=cut(c.yaw+mdx*sens,-6000,6000);
 c.pitch=cut(c.pitch+mdy*sens,-6000,6000);
}
void transmit(){
 msg.init();msg.w4(++seq);msg.w2(toSend.heldBits);msg.w2(toSend.pressed);
 msg.w(toSend.scroll+1);msg.w2(int(toSend.yaw*4)+32768);msg.w2(int(toSend.pitch*4)+32768);
 msg.w(toSend.order);msg.w(toSend.pressed>>16);
 sendTo(0,INPUT,msg);
 float k=.00205f*(1-aim*.5f);
 pendingLook+=xyz(toSend.yaw*k,-toSend.pitch*k,0);
 totals[seq%256]=pendingLook;toSend={};
}
void readInput(int i,Packet& p){
 Input& c=peers[i].command;
 c.seq=p.r4();c.heldBits=p.r2();c.pressed|=p.r2();
 int sc=p.r()-1;if(sc)c.scroll=sc>0?1:-1;
 c.yaw=cut(c.yaw+(p.r2()-32768)*.25f,-6000,6000);
 c.pitch=cut(c.pitch+(p.r2()-32768)*.25f,-6000,6000);
 int order=p.r();c.pressed|=U(p.r()&31)<<16;
 if(order>0&&order<=8)c.order=order;
}
void simulate(float dt){
 if(match.reason){
  tickCosmetics(dt);power=mx(0,power-dt*6.2f);advanceRules(dt);return;
 }
 // One authoritative copy of the city. Only controls cross the wire from guests.
 bool held0[256],tap0[256];memcpy(held0,held,256);memcpy(tap0,tap,256);
 float dx=mdx,dy=mdy,s=sens;int wh=wheel;
 float oldVol=volume;gameTime+=dt;power=mx(0,power-dt*6.2f);delay-=dt;
 for(int i=0;i<NPLAY;i++)if(peers[i].here){
  auto& a=peers[i];activeSlot=i;a.actor.use();
  unit[i].action=false;
  if(!unit[i].hp){a.ack=a.command.seq;a.command={};a.command.seq=a.ack;continue;}
  if(i==0){if(mode!=PLAY||!focused){memset(tap,0,256);memset(held,0,256);mdx=mdy=0;wheel=0;}}
  else{
   Input& c=a.command;memset(held,0,256);memset(tap,0,256);
   for(int j=0;j<21;j++){held[keys[j]]=c.heldBits&(1u<<j);tap[keys[j]]=c.pressed&(1u<<j);}
   if(c.order){purchase(c.order-1);c.order=0;}
   wheel=c.scroll;mdx=c.yaw;mdy=c.pitch;sens=1;
   c.pressed=0;c.scroll=0;c.yaw=c.pitch=0;a.ack=c.seq;
   volume=oldVol*cut(21.f/mx(1,(pl.p-peers[0].actor.player.p).len()),.04f,.78f);
  }
  if(a.bot)botKeys(i,dt);
  auto& k=unit[i].kit;
  k.blind=mx(0,k.blind-dt);
  if(k.buy>0){
   updateActor(dt);k.buy=mx(0,k.buy-dt);if(k.buy<.0001f)k.buy=0;
   a.actor.save();continue;
  }
  unit[i].action=held['F'];
  if(unit[i].action&&eligible(i))held[1]=tap[1]=false;
  if(held[1]||tap[1])unit[i].shield=0;
  V before=pl.p;
  updateActor(dt);
  if(a.bot&&driving<0)for(int j=0;j<NPLAY;j++)if(j!=i&&peers[j].here&&unit[j].hp){
   V d=pl.p-peers[j].actor.player.p;
   if(d.len2()<2&&d.len2()<(before-peers[j].actor.player.p).len2()){
    pl.p.x=before.x;pl.p.z=before.z;
   }
  }
  if(rooftop&&pl.p.y<DECK-9){if(rule==FREE){spawn(i,true);continue;}damage(i,1000,-1);}
  if(driving<0){int k=carContact(pl.p,heightNow());if(k>=0)leaveCar(k,true);}
  a.actor.save();
 }
 volume=oldVol;activeSlot=0;peers[0].actor.use();
 tickGrenades(dt);traffic(dt,true);tickBits(dt);peers[0].actor.save();
 advanceRules(dt);
 if(playing)peers[0].actor.use();
 memcpy(held,held0,256);memcpy(tap,tap0,256);mdx=dx;mdy=dy;wheel=wh;sens=s;
}
void putF(Packet& p,float x,float scale=100){p.w2(int(cut(x*scale,-32766,32766))+32768);}
float getF(Packet& p,float scale=100){return (p.r2()-32768)/scale;}
void putV(Packet& p,V v,float scale=100){putF(p,v.x,scale);putF(p,v.y,scale);putF(p,v.z,scale);}
V getV(Packet& p,float scale=100){return {getF(p,scale),getF(p,scale),getF(p,scale)};}
void putA(Packet& p,float a){putF(p,wrap(a),10000);}
float getA(Packet& p){return getF(p,10000);}
void unitF(Packet& p,float n){p.w(int(cut(n)*255+.5f));}
float unitF(Packet& p){return p.r()/255.f;}
void writeMatch(Packet& p){
 auto& m=match;
 p.w(m.wins[0]);p.w(m.wins[1]);p.w(m.attacker);p.w(m.carrier+1);p.w(m.armed+1);p.w(m.working+1);
 p.w(m.winner+1);p.w(m.reason);p.w(m.leader+1);p.w(m.finished);
 putF(p,m.remaining);unitF(p,m.progress);putF(p,m.intermission);
 for(auto& u:unit){
  putF(p,u.kit.buy,1000);putF(p,u.kit.blind);p.w2(u.kit.cash);p.w(u.kit.items);p.w(u.hp);p.w2(u.kills);p.w2(u.losses);p.w(u.team);putF(p,u.respawn);putF(p,u.shield);unitF(p,u.hurt);unitF(p,u.limp*.5f);if(!u.hp)putV(p,u.impulse);
  for(auto& h:u.dealt){p.w(h.hp);if(h.hp)unitF(p,h.time);}
 }
}
bool readMatch(Packet& p){
 auto& m=match;
 int prev=m.reason,armed=m.armed,previous=int(m.remaining*2);
 m.wins[0]=p.r();m.wins[1]=p.r();m.attacker=p.r();m.carrier=p.r()-1;m.armed=p.r()-1;m.working=p.r()-1;
 m.winner=p.r()-1;m.reason=p.r();m.leader=p.r()-1;m.finished=p.r();
 m.remaining=getF(p);m.progress=unitF(p);m.intermission=getF(p);
 if(m.attacker>1||m.carrier>=NPLAY||m.armed>=sites()||m.working>=NPLAY||m.winner>=(roundMode()?2:NPLAY)||m.reason>FORFEIT||m.leader>=NPLAY||m.remaining<0||m.intermission<0)return false;
 for(auto& u:unit){
  u.kit.buy=getF(p,1000);u.kit.blind=getF(p);if(u.kit.buy<0||u.kit.buy>5||u.kit.blind<0||u.kit.blind>3)return false;
  u.kit.cash=p.r2();u.kit.items=p.r();
  if(u.kit.cash>maxCash||(u.kit.items&&(u.kit.items&starter)!=starter))return false;
  u.hp=p.r();u.kills=p.r2();u.losses=p.r2();u.team=p.r();u.respawn=getF(p);u.shield=getF(p);u.hurt=unitF(p);u.limp=unitF(p)*2;if(!u.hp)u.impulse=getV(p).unit();
  for(auto& h:u.dealt){h.hp=p.r();if(h.hp>100)return false;h.time=h.hp?unitF(p):0;}
  if(u.hp>100||u.team>1||u.respawn<0||u.shield<0)return false;
 }
 if((!prev&&m.reason)||(armed<0&&m.armed>=0))play(GLINT);
 else if(!m.reason&&m.armed>=0&&int(m.remaining*2)!=previous&&(m.remaining<6||previous%2))play(CLICK,.62f);
 return !p.bad;
}
void writeState(){
 Packet& p=msg;p.init();p.w4(score);p.w4(U(gameTime*1000));writeMatch(p);
 putF(p,trainX,80);putF(p,trainV);p.w(derailed);p.w(freight);p.w(trainBroken);
 for(int j=0;j<6;j++){putF(p,carDrop[j]);putA(p,carTilt[j]);}
 for(int i=0;i<NPLAY;i++){
  Peer& peer=peers[i];p.w(peer.here);if(!peer.here)continue;
  const Actor& a=peer.actor;const auto& m=a.player;
  p.w4(peer.ack);putV(p,m.p);putV(p,m.v);putA(p,m.yaw);putA(p,m.pitch);putA(p,m.step);unitF(p,m.crouch);
  p.w(m.ground);p.w(a.car+1);p.w(a.nearby+1);p.w(a.gun+8*a.hand.id+128*a.hand.pulled);for(int j=0;j<3;j++)p.w(a.rounds[j]);
  putF(p,a.load);unitF(p,a.zoom);unitF(p,a.recoil);unitF(p,a.flame);unitF(p,a.hit);
  unitF(p,a.hand.id?a.hand.power:a.change);unitF(p,a.wobble);unitF(p,a.run);unitF(p,a.walk);unitF(p,a.shock);putF(p,a.help);
 }
 p.w(carN);for(int i=0;i<carN;i++){
  const auto& c=cars[i];putV(p,c.p);putA(p,c.yaw);putA(p,c.roll);putF(p,c.speed);putF(p,c.hp);p.w(c.parked);
 }
 p.w(peopleN);for(int i=0;i<peopleN;i++){
  const auto& a=people[i];putV(p,a.p);putA(p,a.yaw);putA(p,a.stride);p.w(a.burn>0?2+int(a.burn*100):int(a.panic>0));p.w(a.down);p.w(a.wound);putF(p,a.pain);
  if(a.down){unitF(p,a.fall);putA(p,a.fallYaw);putA(p,a.fallStartYaw);}
 }
 for(auto& g:grenades){
  p.w(g.life>0?g.type:0);
  if(g.life>0){putV(p,g.p);putF(p,g.life);p.w(g.active);}
 }
 for(auto& a:rockets){p.w(a.life>0);if(a.life>0){putV(p,a.p,40);putV(p,a.v);putF(p,a.life);}}
}
V ackLook;
bool readState(Packet& p){
 V old=pl.p+cameraOffset;int oldCar=driving;
 score=int(p.r4());gameTime=p.r4()*.001f;
 if(U(score)>T||!readMatch(p))return false;
 trainX=getF(p,80);trainV=getF(p);derailed=p.r()!=0;freight=p.r()!=0;trainBroken=p.r();
 for(int j=0;j<6;j++){carDrop[j]=getF(p);carTilt[j]=getA(p);}
 for(int i=0;i<NPLAY;i++){
  if(!p.r()){if(i==me)return false;continue;}
  auto& peer=peers[i];Actor& a=peer.actor;Player& m=a.player;
  peer.ack=p.r4();m.p=getV(p);m.v=getV(p);m.yaw=getA(p);m.pitch=getA(p);m.step=getA(p);m.crouch=unitF(p);
  m.ground=p.r()!=0;a.car=p.r()-1;a.nearby=p.r()-1;int packed=p.r();a.gun=packed&7;a.hand={(packed>>3)&15,0,bool(packed&128)};
  if(a.hand.id&&(a.hand.id<4||a.hand.id>7))return false;
  if(a.gun>KNIFE||!unit[i].kit.owns(a.gun)||a.car>=carN||a.nearby>=carN||ab(m.p.x)>216||ab(m.p.z)>216||m.p.y< -4||m.p.y>100)return false;
  for(int j=0;j<3;j++){a.rounds[j]=p.r();if(a.rounds[j]>mags[j])return false;}
  a.load=getF(p);a.zoom=unitF(p);a.recoil=unitF(p);a.flame=unitF(p);a.hit=unitF(p);
  a.change=unitF(p);if(a.hand.id){a.hand.power=a.change;a.change=0;}a.wobble=unitF(p);a.run=unitF(p);a.walk=unitF(p);a.shock=unitF(p);a.help=getF(p);
  if(a.load<0||a.load>2||(a.gun==KNIFE&&a.load>0))return false;
 }
 if(p.r()!=carN)return false;
 for(int i=0;i<carN;i++){
  Car& c=cars[i];c.p=getV(p);c.yaw=getA(p);c.roll=getA(p);c.speed=getF(p);c.hp=getF(p);c.parked=p.r()!=0;
 }
 if(p.r()!=peopleN)return false;
 for(int i=0;i<peopleN;i++){
  auto& a=people[i];a.p=getV(p);a.yaw=getA(p);a.stride=getA(p);int state=p.r();a.panic=state>0;if(state>1&&!a.burn)cryAt(a.p);a.burn=state>1?(state-1)*.01f:0;a.down=p.r()!=0;a.wound=p.r();a.pain=getF(p);if(a.wound>5||a.pain<0||a.pain>5)return false;
  if(a.down){a.fall=unitF(p);a.fallYaw=getA(p);a.fallStartYaw=getA(p);
   if(!fallen[i].started)fallen[i].start(a.p,a.yaw,front(a.fallYaw));
  }else fallen[i].started=false;
 }
 for(auto& g:grenades){
  g={};int id=p.r();if(!id)continue;
  if(id<FRAG||id>SMOKE)return false;
  g.type=id;g.p=getV(p);g.life=getF(p);g.active=p.r()!=0;
  if(g.life<0||g.life>12)return false;
 }
 for(auto& r:rockets){r.life=0;if(p.r()){r.p=getV(p,40);r.v=getV(p);r.life=getF(p);}}
 if(!p.good())return false;
 auto& self=peers[me];
 if(gotState&&self.actor.load>0&&reload<=0)play(LOAD);
 if(gotState&&oldCar!=self.actor.car)play(DOOR);
 self.actor.use();
 if(gotState&&oldCar==driving&&(old-pl.p).len2()<2.5f)cameraOffset=(old-pl.p)*.78f;else cameraOffset={};
 ackLook=seq-self.ack<256?totals[self.ack%256]:pendingLook;
 gotState=true;
 engine=driving<0?0:ab(cars[driving].speed)+1;
 rumble=rooftop?0:cut(1-(ab(pl.p.z-RAIL)+mx(0,ab(pl.p.x-trainX+57)-65))/60)*trainV*.037f;
 return true;
}
void writeFX(){
 msg.init();msg.w(effectN);
 for(int j=0;j<effectN;j++){auto& e=effects[j];msg.w(e.type);msg.w(e.slot);putV(msg,e.a,40);putV(msg,e.b,40);}
 broadcast(EVENT,msg);effectN=0;
}
bool readFX(Packet& p){
 int n=p.r();if(n>128)return false;
 for(int j=0;j<n;j++){
  int kind=p.r(),i=p.r();V a=getV(p,40),b=getV(p,40);
  if(i>=NPLAY||kind>5)return false;
  if(kind==5){hitParticles(a,b);continue;}
  float dist=mx(1,(a-pl.p).len());
  if(kind==4){play(SWISH,cut(12/dist,.04,1));}
  else if(kind==3){
   play(BOOM,cut(44/dist,.14,1));power=4;flare=a;
   for(int k=0;k<93;k++)emit(a+noise(2),noise(14)+up*5,.25f+rf()*.5f,.5f+rf()*1.7f,k%2?0xff771a:0xffdf6c,2);
   for(int k=0;k<48;k++)emit(a+noise(3),noise(5)+up*8,.6f+rf()*1.6f,1.1f+rf()*2,0x847b70,1);
  }else{
   play(kind==0?SHOT:kind==1?RIFLE:ROCKET,cut(26/dist,.08,1));
   if(kind!=2){beams[beamPtr++%12]={a,b,.05f};if((b-a).len()<300)chips(b,0xaea891,4,4);}
  }
 }
 return p.good();
}
void sync(){
 if(effectN)writeFX();
 for(int i=1;i<NPLAY;i++)if(peers[i].here&&!peers[i].bot){
  auto& peer=peers[i];Link& l=links[relay?0:i];if(l.queued()>CAP/2)continue;
  int chunks=0;
  while(peer.cursor<deletedCount&&chunks++<4){
   msg.init();while(peer.cursor<deletedCount&&msg.n<15000){
    int cell=deleted[peer.cursor++];msg.w2(cell);msg.w(cell>>16);
   }
   sendTo(i,BLOCKS,msg);
  }
 }
 writeState();
 for(int i=1;i<NPLAY;i++)if(peers[i].here&&peers[i].cursor==deletedCount&&links[relay?0:i].queued()<CAP/2)sendTo(i,STATE,msg);
}
bool applyBlocks(Packet& p){
 if(p.n%3||p.n>15000)return false;
 int effectsLeft=100;
 while(p.pos<p.n){
  int i=p.r2();i+=p.r()<<16;if(i<L||i>=T)return false;
  if(!cells[i])continue;
  if(gotState&&effectsLeft>0&&(coord(i)-pl.p).len2()<14000&&ri(4)==0){
   emit(coord(i),noise(11)+up*6,1+rf()*2,.27f+rf()*.61f,cells[i]);effectsLeft--;
  }
  cells[i]=0;mark(cx(i),cz(i));deletedCount++;
 }
 return p.good();
}
void reject(Link& l){msg.init();msg.w(1);l.frame(ERRORMSG,0,msg);l.flush();l.failed=true;}
bool process(int idx,int kind,int slot,Packet& p){
 Link& l=links[idx];
 if(kind==ERRORMSG&&!idx){stop(p.n&&p.r()==2?"Матч уже идёт. Дождись возвращения в лобби.":"Комната недоступна. Проверь код и число мест.");return true;}
 if(!l.verified){
  if(idx){
   if(kind!=JOIN||p.n!=24||p.r4()!=MAGIC||p.r8()!=secret){reject(l);return true;}
   char n[13];p.readName(n);if(!p.good())return false;
   l.verified=true;admit(idx,n);return true;
  }
  if(hosting){
   if(kind!=READY||p.n!=0||!relay)return false;
   l.verified=true;waiting=false;lobby();return true;
  }
  if(kind!=WELCOME||p.n!=1)return false;
  int id=p.r();if(id<1||id>=NPLAY)return false;
  me=id;l.verified=true;waiting=false;lobby();return true;
 }
 if(kind==PULSE&&p.n==0)return true;
 if(hosting){
  int i=idx?idx:slot;if(i<1||i>=NPLAY)return false;
  if(!idx&&relay&&kind==ARRIVE&&p.n==12&&(!peers[i].here||peers[i].bot)){
   char n[13];p.readName(n);admit(i,n);return true;
  }
  if(!idx&&relay&&kind==LEFT){removePeer(i);return true;}
  if(kind==TEAM&&p.n==2){
   int modeId=p.r(),pick=p.r();if(modeId==rule)pickTeam(i,pick);return true;
  }
  if(kind==INPUT&&p.n==15){if(playing&&peers[i].here)readInput(i,p);return true;}
  return false;
 }
 if(kind==TEAM&&!p.n){status("Команда заполнена. Выбери другую команду или авто.");return true;}
 if(kind==ROSTER&&p.n==4+16*NPLAY){
  notice[0]=0;
  rule=p.r();mapId=p.r();roomLimit=p.r();botChoice=p.r();
  if(rule>DM||mapId>1||roomLimit<2||roomLimit>maxSeats()||botChoice>1)return false;
  for(int j=0;j<NPLAY;j++){
   peers[j].here=p.r()!=0;peers[j].bot=p.r()!=0;peers[j].choice=p.r();unit[j].team=p.r();
   if(unit[j].team>1||peers[j].choice>2)return false;p.readName(peers[j].name);
  }
  return peers[me].here&&peers[0].here&&p.good();
 }
 if(kind==LOBBY&&!p.n){lobby();return true;}
 if(kind==START&&!p.n&&peers[me].here){startMatch();gotState=false;ackLook={};return true;}
 if(!playing)return false;
 if(kind==STATE)return readState(p);
 if(kind==EVENT)return readFX(p);
 if(kind==BLOCKS)return applyBlocks(p);
 return false;
}
void poll(float dt){
 if(!session)return;
 if(waiting){connectAge+=dt;if(connectAge>9){stop("Нет ответа. Проверь код и доступность сети.");return;}}
 if(listener!=invalid){
  for(int k=0;k<NPLAY;k++){
   Sock s=accept(listener,nullptr,nullptr);if(s==invalid)break;
   int slot=1;while(slot<NPLAY&&links[slot].live)slot++;
   if(!tune(s)){closeFd(s);continue;}
   if(slot==NPLAY){B err[]={1,0,ERRORMSG,0,1};writeFd(s,err,5);closeFd(s);continue;}
   links[slot].attach(s);
  }
 }
 keepTimer-=dt;
 for(int idx=0;idx<NPLAY&&session;idx++){
  Link& l=links[idx];if(!l.live)continue;
  l.idle+=dt;
  if(keepTimer<=0&&l.verified){msg.init();l.frame(PULSE,0,msg);}
  l.flush();int kind,slot;
  for(int k=0;k<96&&l.next(kind,slot,rx);k++){
   if(!process(idx,kind,slot,rx)){l.failed=true;break;}
   if(!session)return;
  }
  if(l.failed||l.idle>(l.verified?18.f:9.f)){
   if(idx){l.close();removePeer(idx);}
   else{stop(waiting?"Не удалось войти. Проверь адрес и код.":"Соединение с комнатой закрыто.");return;}
  }
 }
 if(keepTimer<=0)keepTimer=1;
}
void flush(){for(auto& l:links)if(l.live)l.flush();}
void tick(float dt){
 if(!playing)return;
 if(!practice||mode==PLAY){
  for(int i=0;i<NPLAY;i++){
   auto& d=bodies[i];auto& m=peers[i].actor.player;
   if(!peers[i].here||unit[i].hp){d.started=false;continue;}
   if(!d.started)d.start(m.p,m.yaw,unit[i].impulse.len2()>.1f?unit[i].impulse:-front(m.yaw),m.crouch);
   d.step(dt);
  }
  if(!hosting||match.reason)for(int j=0;j<peopleN;j++)if(people[j].down)fallen[j].step(dt);
 }
 if(hosting){
  if(practice&&mode!=PLAY)return;
  simulate(dt);if(!playing||practice)return;syncClock+=dt;
  if(syncClock>=1.f/30){syncClock-=1.f/30;sync();}
 }else{
  gather(toSend);rateClock+=dt;
  if(rateClock>=1.f/60||toSend.pressed||toSend.order){rateClock=0;transmit();}
  float k=.00205f*(1-aim*.5f);
  lookOffset=(match.reason||dead())?V{}:pendingLook-ackLook+xyz(toSend.yaw*k,-toSend.pitch*k,0);
  cameraOffset*=mx(0,1-26*dt);
  power=mx(0,power-dt*6.2f);
  tickCosmetics(dt);
 }
}
void drawPlayers(){
 for(int i=0;i<NPLAY;i++)if(peers[i].here&&!unit[i].hp)bodies[i].draw(jersey(i),true);
 for(int i=0;i<NPLAY;i++)if(i!=me&&peers[i].here&&unit[i].hp){
  auto& a=peers[i].actor;if(a.car>=0)continue;
  Player& m=a.player;if((m.p+up*2.7f-eye).len2()<1.45f)continue;float low=m.crouch;
  Frame f=frame(m.p,m.yaw);float walk=sn(m.step)*a.walk*(.58f-.28f*low);
  U c=jersey(i);float limp=cut(unit[i].limp*2)*(1-low);
  for(int s=-1;s<=1;s+=2){
   Frame leg=f.local({.295f*s,1.41f-.81f*low,0}).pitch(walk*s*(s>0?1-.6f*limp:1)+.86f*low);
   box(leg,{0,-.335,0},{.46,.75,.49},0x24384b);
   Frame shins=leg.local({0,-.66,0}).pitch(-1.68f*low);
   box(shins,{0,-.24,0},{.43,.56,.45},dark);
   box(shins,{0,-.57,-.08},{.47,.31,.71},rubber);
  }
  Frame torso=f.local({0,1.36f-.81f*low,0}).pitch(-low*.66f-.21f*limp-.24f*unit[i].hurt);
  box(torso,{0,.62,0},{1.15,1.33,.68},c);
  box(torso,{0,.62,.34},{.93,.98,.44},dark);
  box(torso,{0,.77,.57},{.76,.16,.03},c);
  Frame head=f.local({0,3.04f-low*1.41f,-.5f*low}).pitch(m.pitch*.7f);
  box(head,{},{.94,.97,.92},dark);box(head,{0,.28,0},{1.02,.52,.98},c);
  box(head,{0,-.09,-.46},{.79,.25,.1},0x55b4cb);
  Frame gun=f.local({.34f,2.38f-1.11f*low,-.45f-.42f*low}).pitch(m.pitch*.85f);
  for(int s=-1;s<=1;s+=2){
   V shoulder=torso.at({.7f*s,1.06,0}),hand=gun.at({-.11f,.0f,s==1?-.61f:-1.22f});
   if(s==1&&limp>0&&a.flame<=0)hand=mix(hand,f.at({.36f,1.21f,-.21f}),limp);
   V elbow=mix(shoulder,hand,.47f)-up*.32f;
   rod(shoulder,elbow,.42,c);rod(elbow,hand,.33,0x2d3f4a);cube(hand,uni(.37),dark);
  }
  if(a.hand.id){box(gun,{-.11f,0,-.66f},uni(.45f),grenadeColor[a.hand.id-4]);continue;}
  if(a.gun==KNIFE){
   Frame k=gun.local({-.11f,0,-.61f}).pitch(.74f-1.6f*a.recoil);
   box(k,{0,0,-.1},{.12,.14,.53},0x222f3b);
   box(k,{0,0,-.4},{.17,.37,.09},0xf7a02b);
   box(k,{0,0,-.85},{.09,.22,.85},0xd2e1e4);
   box(k,{0,.04,-1.34},{.07,.13,.23},0x93afba);
   continue;
  }
  float len=a.gun==0?1:a.gun==1?2:2.43f;
  box(gun,{0,.13f,-.15f-len*.5f},a.gun==2?xyz(.4,.42,len):xyz(.22,.31,len),a.gun==2?0x637342:dark);
  box(gun,{0,.13f,-.21f-len},uni(a.gun==2?.39f:.18f),0x52636c);
  if(a.flame>0)box(gun,{0,.13f,-.42f-len},{.28,.28,.66},0xffaa32,1);
 }
}
}
