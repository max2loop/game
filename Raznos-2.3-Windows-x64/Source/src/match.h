// Included in Net. The host resolves all damage, scoring and objective timers.
struct HitTotal{int hp;float time;};
struct Soldier{
 HitTotal dealt[NPLAY];
 int hp,kills,losses,team;Wallet kit;
 float respawn,shield,hurt,limp;V impulse;
 bool action;
};
Soldier unit[NPLAY];
Doll bodies[NPLAY];
float mobility(){return 1-.32f*cut(unit[activeSlot].limp*2);}
Wallet& bag(int i){return unit[i].kit;}
constexpr U teamColor[2]={0xff9842,0x42d8dc};
struct Match {
 int wins[2],attacker,carrier,armed,working,winner,reason,leader;
 float remaining,progress,intermission;
 bool finished,waitRelease;
};
Match match;
enum Outcome{RUNNING,ELIMINATION,TIMEOUT,DISARMED,DETONATED,FRAG_LIMIT,FORFEIT};
void lobby();
void roster();
void beginRound();
bool gotState;
int watch=-1;
bool dead(){return me>=0&&playing&&unit[me].hp<=0;}
bool enemy(int a,int b){return a!=b&&rule!=FREE&&(rule==DM||unit[a].team!=unit[b].team);}
U jersey(int i){return roundMode()?teamColor[unit[i].team]:colors[i];}
int roomLimit=NPLAY;
// Until the host makes a choice, keep the original defaults for each mode.
int botChoice=-1;
bool botsOn(){return rule!=FREE&&(botChoice<0?(practice||roundMode()):botChoice!=0);}
bool soloTraining(){return practice&&rule!=FREE&&!botsOn()&&count()==1;}
bool setBots(bool on){
 if(!hosting||playing||rule==FREE)return false;
 botChoice=on;notice[0]=0;roster();return true;
}
int maxSeats(){return rule==DUO?4:NPLAY;}
int cap(){return roomLimit<maxSeats()?roomLimit:maxSeats();}
int matchSize(){return practice?count():roundMode()&&botsOn()?maxSeats():cap();}
bool setLimit(int n){
 if(!hosting||playing||practice||n<2||n>maxSeats()||n<count())return false;
 roomLimit=n;notice[0]=0;roster();return true;
}
int humans(){int n=0;for(auto& p:peers)if(p.here&&!p.bot)n++;return n;}
void dropBots(){for(auto& p:peers)if(p.bot)p={};}
// A preference reserves a place. Automatic players take the remaining seats first, then bots.
int reserved(int pick,int except){
 int n=0;
 for(int i=0;i<NPLAY;i++)if(i!=except&&peers[i].here&&peers[i].choice==pick)n++;
 return n;
}
void assign(){
 int sizes[2]={};
 for(int i=0;i<NPLAY;i++)if(peers[i].here&&peers[i].choice){
  int t=peers[i].choice-1;unit[i].team=t;sizes[t]++;
 }
 bool pair=rule==DUO&&botsOn()&&humans()==2&&!sizes[0]&&!sizes[1];
 for(int pass=0;pass<2;pass++)for(int i=0;i<NPLAY;i++){
  auto& p=peers[i];if(!p.here||p.choice||p.bot!=bool(pass))continue;
  int t=pair?pass:int(sizes[0]>sizes[1]);
  unit[i].team=t;sizes[t]++;
 }
}
void makeBot(int i){
 peers[i]={};unit[i]={};peers[i].here=peers[i].bot=true;
 const char* names[]={"","BOT-FOX","BOT-JET","BOT-NEON","BOT-ZERO","BOT-LIME","BOT-ICE","BOT-AXEL","BOT-RAY","BOT-ONYX"};
 copyStr(peers[i].name,names[i],12);
}
void addBots(){
 if(!botsOn())return;
 int total=roundMode()?maxSeats():practice?6:cap();
 for(int i=1;i<NPLAY&&count()<total;i++)if(!peers[i].here)makeBot(i);
}
void spawn(int i,bool revive=false){
 auto& peer=peers[i];auto& u=unit[i];
 int cursor=peer.cursor;U ack=peer.ack;
 defaults(i);
 if(revive){peer.cursor=cursor;peer.ack=ack;}
 if(!u.kit.items||rule==FREE)u.kit={rule==FREE?8000:1000,starter};
 else if(revive&&rule==DM)u.kit.earn(500);
 u.kit.buy=5;u.kit.blind=0;
 if(!u.hp)u.kit.items=starter;
 if(rule==FREE){u.kit.items=255;u.kit.buy=0;}
 if(rule==FREE)peer.actor.gun=SIDEARM;else if(u.kit.owns(AUTO))peer.actor.gun=AUTO;
 else if(u.kit.owns(RPG))peer.actor.gun=RPG;
 bodies[i].started=false;u.hp=100;u.impulse={};u.limp=u.hurt=u.respawn=0;u.action=false;u.shield=rule==DM?1.6f:0;
 V p=peer.actor.player.p;float yaw=.16f,pitch=.101f;
 if(rule==DM){
  // Spread initial positions around the perimeter and respawn away from live opponents.
  const int order[]={0,4,2,6,1,5,3,7,8,9};
  float best=-1;
  for(int j=0;j<NPLAY;j++){
   int k=(order[i]+j)%NPLAY;float a=TAU*k/8.f;
   V v=rooftop?V{sn(a)*42,DECK,cs(a)*32}:V{sn(a)*48,1,cs(a)*48};
   if(rooftop&&k%2)v={sn(a)*48,DECK,cs(a)*42};
   if(!rooftop&&k%2)v={sn(a)*7,1,cs(a)*37};
   if(k>=8){float d=k==8?1.f:-1.f;v=rooftop?V{14*d,DECK,32*d}:V{29*d,1,-5*d};}
   if(!clearFeet(v))continue;
   bool occupiedSpot=false;
   for(int a=0;a<NPLAY;a++)if((a<i||revive)&&i!=a&&peers[a].here&&unit[a].hp&&(v-peers[a].actor.player.p).len2()<5)occupiedSpot=true;
   if(occupiedSpot)continue;
   float dist=1e6;
   if(revive)for(int b=0;b<NPLAY;b++)if(b!=i&&peers[b].here&&unit[b].hp)
    dist=mn(dist,(v-peers[b].actor.player.p).len2());
   if(dist>best){best=dist;p=v;}
  }
  yaw=atan2(-p.x,p.z);pitch=0;
 }else if(roundMode()||rooftop){
  int rank=0;for(int a=0;a<i;a++)if(peers[a].here&&unit[a].team==u.team)rank++;
  bool fromSouth=!roundMode()||u.team==match.attacker;
  float x=rank==4?0.f:(rank%2?1.f:-1.f)*(rank<2?2.f:6.f);
  if(!roundMode())x=(i-4.5f)*3;
  p={x,float(rooftop?DECK:1),(fromSouth?1.f:-1.f)*(rooftop?31.f:36.f)};
  yaw=fromSouth?0:PI;pitch=0;
  if(rooftop&&roundMode()){
   float d=fromSouth?1.f:-1.f;
   p={(x-36)*d,DECK,30*d};yaw=atan2(-p.x,p.z);
  }
 }
 auto available=[&](V q){
  if(!clearFeet(q))return false;
  for(int j=0;j<NPLAY;j++)if(j!=i&&(revive||j<i)&&peers[j].here&&unit[j].hp&&(peers[j].actor.player.p-q).len2()<2.3f)return false;
  return true;
 };
 if(!available(p))for(int j=1;j<=96;j++){
  V q=p+side(j*2.39f)*(.23f*j);
  if(available(q)){p=q;break;}
 }
 peer.actor.player={p,{},yaw,pitch,0,true};
}
void initRound(){
 for(auto& u:unit)for(auto& h:u.dealt)h={};
 match.attacker=soloTraining()?0:(match.wins[0]+match.wins[1])%2;
 match.waitRelease=false;
 match.carrier=match.armed=match.working=match.winner=match.leader=-1;
 match.reason=RUNNING;match.progress=match.intermission=0;match.finished=false;
 match.remaining=rule==DM?300:roundMode()?90:0;
 for(int i=0;i<NPLAY;i++)if(peers[i].here){
  spawn(i);
  if(roundMode()&&unit[i].team==match.attacker&&match.carrier<0)match.carrier=i;
 }
}
void damage(int i,int amount,int owner){
 if(rule==FREE)return;
 auto& u=unit[i];
 if(!peers[i].here||!u.hp||u.kit.buy>0||amount<=0||match.reason)return;
 if(owner>=0&&owner!=i&&(!enemy(owner,i)||u.shield>0))return;
 int lost=amount<u.hp?amount:u.hp;
 u.hp-=lost;u.hurt=.38f;u.impulse={};
 if(owner>=0&&owner!=i&&peers[owner].here){
  auto& h=unit[owner].dealt[i];
  h.hp+=lost;h.time=1.f;
 }
 if(u.hp)return;
 u.losses++;u.respawn=roundMode()?0:2.5f;
 if(owner>=0&&owner!=i&&peers[owner].here){unit[owner].kills++;unit[owner].kit.earn(600);}
 auto& a=peers[i].actor;
 if(a.car>=0){cars[a.car].parked=true;cars[a.car].speed=0;a.car=-1;}
 if(i==activeSlot){driving=-1;engine=0;}
}
void areaEffect(V p,int owner,bool fire){
 for(int i=0;i<NPLAY;i++)if(peers[i].here&&unit[i].hp&&!unit[i].kit.buy){
  auto& m=peers[i].actor.player;
  if(fire){if(inFire(p,m.p))damage(i,9,owner);}
  else{
   auto& b=unit[i].kit.blind;
   b=mx(b,exposure(p,m.p+up*(2.65f-m.crouch),front(m.yaw,m.pitch)));
  }
 }
}
void landing(float v){damage(activeSlot,int((-v-29)*3),-1);}
void blastDamage(V p,float size,int owner){
 for(int i=0;i<NPLAY;i++)if(peers[i].here&&unit[i].hp){
  auto& a=peers[i].actor;
  V offset=(i==activeSlot?pl.p:a.player.p)+up*1.7f-p;
  float dist=offset.len();
  if(dist>=size*1.52f)continue;
  float amount=143*cut(1-dist/(size*1.52f));
  if(dist>2&&ray(p+offset.unit()*.55f,offset.unit(),dist-.65f,false).i>=0)amount*=.23f;
  damage(i,int(amount),owner);
 }
}
void intercept(Ray& result,V p,V dir,int owner){
 if(!hosting||rule==FREE||owner<0||owner>=NPLAY)return;
 for(int i=0;i<NPLAY;i++)if(peers[i].here&&unit[i].hp&&!unit[i].shield&&enemy(owner,i)){
  auto& a=peers[i].actor;auto& m=a.player;
  float h=lerp(standingHeight,lowHeight,m.crouch);
  V base=m.p;
  float head=hitBox(p-base-up*(h-.43f)+front(m.yaw)*(.46f*m.crouch),dir,{.51f,.51f,.51f});
  float body=hitBox(p-base-up*((h-.8f)*.5f),dir,{.69f,(h-.8f)*.5f,.64f});
  float t=mn(head,body);
  if(t<result.d){
   V hit=p+dir*t;
   int zone=head<=body?1:hit.y-base.y<h*.39f?2:0;
   result={t,hit,-dir,-1,-1,-1,-1,i,zone==1,zone};
  }
 }
}
void directHit(const Ray& hit,V dir){
 int i=hit.enemy,before=unit[i].hp;
 damage(i,weapon==KNIFE?55:zoneDamage(weapon==SIDEARM?39:25,hit.zone),activeSlot);
 if(unit[i].hp<before){
  hitParticles(hit.p,dir);unit[i].impulse=dir;
  if(hit.zone==2&&weapon!=KNIFE)unit[i].limp=1.6f;
  if(!unit[i].hp){auto& m=peers[i].actor.player;bodies[i].start(m.p,m.yaw,dir,m.crouch);}
 }
}
int atSite(V p){
 for(int i=0;i<sites();i++){
  V d=p-site(i);
  if(ab(d.y)<1.9f&&ab(d.x)<=7&&ab(d.z)<=7)return i;
 }
 return -1;
}
bool eligible(int i){
 if(!peers[i].here||!unit[i].hp||unit[i].kit.buy>0||match.reason||!roundMode())return false;
 auto& a=peers[i].actor;if(a.car>=0||!a.player.ground)return false;
 int s=atSite(a.player.p);
 return match.armed<0?(i==match.carrier&&s>=0):((unit[i].team!=match.attacker||soloTraining())&&s==match.armed&&!match.waitRelease);
}
void finishRound(int winner,int why){
 if(match.reason)return;
 match.reason=why;match.winner=winner;match.working=-1;match.progress=0;
 if(roundMode()&&winner>=0){
  match.wins[winner]++;
  for(int j=0;j<NPLAY;j++)if(peers[j].here)unit[j].kit.earn(unit[j].team==winner?2000:1200);
 }
 match.finished=rule==DM||why==FORFEIT||match.wins[0]>=3||match.wins[1]>=3;
 match.intermission=match.finished?6:4;
 play(GLINT);
}
void advanceRules(float dt){
 for(auto& u:unit)for(auto& h:u.dealt)if(h.time>0&&(h.time-=dt)<=0)h={};
 if(match.reason){
  if((match.intermission-=dt)<=0){if(match.finished)lobby();else beginRound();}
  return;
 }
 for(int i=0;i<NPLAY;i++)if(peers[i].here){
  auto& u=unit[i];
  u.limp=mx(0,u.limp-dt);u.hurt=mx(0,u.hurt-dt);if(!u.kit.buy)u.shield=mx(0,u.shield-dt);
  if(!u.hp&&!roundMode()&&(u.respawn-=dt)<=0)spawn(i,true);
 }
 if(rule==FREE||(unit[0].kit.buy>0&&(roundMode()||match.remaining==300)))return;
 int previous=int(match.remaining*2);
 match.remaining=mx(0,match.remaining-dt);
 if(match.armed>=0&&int(match.remaining*2)!=previous&&(match.remaining<6||previous%2))play(CLICK,.62f);
 if(rule==DM){
  int best=-1,who=-1;
  for(int i=0;i<NPLAY;i++)if(peers[i].here){
   int score=unit[i].kills;
   if(score>best){best=score;who=i;}else if(score==best)who=-1;
  }
  match.leader=who;
  if(best>=15||!match.remaining)finishRound(who,best>=15?FRAG_LIMIT:TIMEOUT);
  return;
 }
 int atk=match.attacker,def=1-atk;
 int alive[2]={},total[2]={};
 for(int i=0;i<NPLAY;i++)if(peers[i].here){int t=unit[i].team;total[t]++;if(unit[i].hp)alive[t]++;}
 if(soloTraining()){
  if(!alive[atk]){finishRound(def,ELIMINATION);return;}
  if(!unit[0].action)match.waitRelease=false;
 }else{
  if(!total[0]||!total[1]){finishRound(total[0]?0:1,FORFEIT);return;}
  if(!alive[def]){finishRound(atk,ELIMINATION);return;}
  if(!alive[atk]&&match.armed<0){finishRound(def,ELIMINATION);return;}
 }
 if(!match.remaining){
  if(match.armed>=0){finishRound(atk,DETONATED);explode(site(match.armed)+up,10);}
  else finishRound(def,TIMEOUT);
  return;
 }
 if(match.armed<0&&(match.carrier<0||!peers[match.carrier].here||!unit[match.carrier].hp)){
  for(int i=0;i<NPLAY;i++)if(peers[i].here&&unit[i].hp&&unit[i].team==atk){match.carrier=i;break;}
 }
 int use=-1;
 for(int i=0;i<NPLAY;i++)if(unit[i].action&&eligible(i)){use=i;break;}
 if(use!=match.working||use<0)match.progress=0;
 match.working=use;
 if(use>=0){
  match.progress+=dt/(match.armed<0?2.5f:4.f);
  if(match.progress>=1){
   unit[use].kit.earn(300);
   if(match.armed>=0){finishRound(soloTraining()?atk:def,DISARMED);return;}
   match.armed=atSite(peers[use].actor.player.p);match.remaining=30;match.carrier=-1;
   match.waitRelease=soloTraining();
   match.working=-1;match.progress=0;play(GLINT);
  }
 }
}
bool spectator(){
 watch=-1;
 if(!dead())return false;
 if(roundMode())for(int i=0;i<NPLAY;i++)if(peers[i].here&&unit[i].hp&&unit[i].team==unit[me].team){watch=i;break;}
 auto& m=peers[watch>=0?watch:me].actor.player;
 V anchor=m.p+up*2.6f,dir=-front(m.yaw,-.37f);
 float dist=mn(7,ray(anchor,dir,7,false).d-.36f);
 eye=anchor+dir*mx(0,dist);view=frame(eye,m.yaw,-.29f);lens=75*PI/180;return true;
}
void drawObjective(){
 for(int i=0;i<sites();i++){
  if(match.armed>=0&&match.armed!=i)continue;
  U color=match.armed==i?0xff5135:i?0x43dbdf:0xff9d27;
  V p=site(i)+up*.064f;
  for(int s=-1;s<=1;s+=2){
   cube(p+east*(7.f*s),{.21,.1,14.2},color,1);
   cube(p+south*(7.f*s),{14.2,.1,.21},color,1);
  }
  if(match.armed==i){
   cube(p+up*.35f,{1.9,.68,1.4},dark);
   cube(p+up*.73f,{1.5,.1,1.1},0xcf4427);
   cube(p+up*.86f,{.88,.18,.56},sn(tm*13)>0?0xff3322:0xfb9512,1);
  }
 }
}
