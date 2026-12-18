#include "ui.h"
#include <cassert>
void capture(bool f){locked=f;}
void fullscreen(){}
void fatal(const char* x){fprintf(stderr,"%s\n",x);exit(1);}
using namespace Net;
void step(int n){
 for(int i=0;i<n;i++){tick(.01f);memset(tap,0,256);mdx=mdy=0;}
}
void skipBuy(){for(auto& u:unit)u.kit.buy=0;}
void setup(int r,int level,int n){
 localLobby();rule=r;mapId=level;
 for(int i=1;i<n;i++){peers[i].here=true;playerName(i,"");}
 startMatch();skipBuy();
 memset(held,0,sizeof(held));memset(tap,0,sizeof(tap));
}
void place(int i,V p,float yaw=0,float pitch=0){
 auto& a=peers[i].actor;
 a.player={p,{},yaw,pitch,0,true};a.change=0;a.firing=0;
 if(!i)a.use();
}
void verifyEquipment(){
 localLobby();rule=PLANT;startMatch();auto p=pl.p;auto q=peers[1].actor.player.p;
 held['W']=held[1]=held['F']=true;
 assert(purchase(FRAG)&&purchase(FLASHBANG)&&purchase(SMOKE));
 assert(!purchase(FIRE)&&unit[0].kit.cash==200);
 step(499);assert((pl.p-p).len()==0&&(peers[1].actor.player.p-q).len()==0&&ammo[0]==12&&match.remaining==90);
 assert(!toss(FRAG));step(1);assert(!unit[0].kit.buy);
 memset(held,0,256);
 unit[0].kit.earn(3000);assert(!purchase(AUTO));
 peers[1].command.order=SMOKE+1;step(1);assert(!unit[1].kit.owns(SMOKE));
 assert(toss(SMOKE)&&!toss(SMOKE));
 for(int id=FIRE;id<=SMOKE;id++){
  setup(FREE,1,1);place(0,{-8,DECK,32},PI*.5f,1.48f);
  assert(toss(id)&&unit[0].kit.owns(id));
  step(190);assert(grenades[0].life>0&&!grenades[0].active);
  step(130);printf("arc id %d t %.2f xyz %.2f %.2f %.2f active %d\n",id,grenades[0].life,grenades[0].p.x,grenades[0].p.y,grenades[0].p.z,grenades[0].active);assert(grenades[0].active&&grenades[0].p.y>DECK&&grenades[0].p.y<DECK+1);
 }
 setup(DM,1,10);for(auto& u:unit)u.shield=0;
 place(0,{0,DECK,32});place(1,{0,DECK,27});
 grenades[0]={{0,DECK+2,29},{},FLASHBANG,0,.001f,0,false};
 step(1);assert(unit[0].kit.blind>1);
 grenades[0]={{0,DECK+.2f,29},{},FIRE,0,6,0,true};
 step(1);assert(unit[1].hp==91);
 grenades[1]={{0,DECK+.2f,29},{},SMOKE,0,10,0,true};
 assert(smoked(pl.p+up,peers[1].actor.player.p+up));
 writeState();clearGrenades();assert(readState(msg)&&grenades[1].active);
 grenades[2]={{0,DECK+1,28},{},FRAG,0,.001f,0,false};step(1);
 assert(unit[1].hp<91);
 puts("Five second buy, lockout, movement, smoke, fire, flash and frag passed");
}
void verifyTeams(){
 localLobby();practice=false;changeRule(DUO);
 admit(3,"ALLY");assert(setBots(false));
 assert(pickTeam(0,2)&&pickTeam(3,2));startMatch();assert(!playing);
 admit(6,"OTHER");assert(!pickTeam(6,2)&&unit[6].team==0);
 assert(setBots(true));startMatch();
 assert(count()==4&&unit[0].team==1&&unit[3].team==1&&unit[6].team==0&&unit[1].team==0);
 assert(!pickTeam(0,1));finishRound(1,ELIMINATION);step(410);
 assert(match.attacker==1&&unit[0].team==1&&unit[3].team==1);
 lobby();assert(peers[3].choice==2);removePeer(3);assert(pickTeam(6,2));
 changeRule(PLANT);assert(!peers[0].choice&&!peers[6].choice);
 for(int i=1;i<=4;i++)admit(i,"PLAYER");
 for(int i=0;i<5;i++)assert(pickTeam(i,1));
 assert(!pickTeam(6,1));assert(pickTeam(0,0)&&pickTeam(6,1));
 startMatch();assert(count()==10&&unit[0].team==1);
 puts("Team choice, capacity, bots, switching sides and lobby reset passed");
}
void verifyBots(){
 for(int r=PLANT;r<=DM;r++){
  localLobby();rule=r;
  assert(botsOn()&&setBots(false));
  startMatch();skipBuy();step(50);
  assert(count()==1&&soloTraining()&&!match.reason&&!setBots(true));
  if(roundMode()){
   place(0,site(0));held['F']=true;step(270);
   assert(match.armed==0&&match.waitRelease&&!match.progress);
   held['F']=false;step(2);assert(eligible(0));
   held['F']=true;step(410);held['F']=false;
   assert(match.reason==DISARMED&&match.winner==0);
   step(410);assert(match.attacker==0&&match.carrier==0&&!match.reason);
  }
  lobby();assert(!botsOn());assert(setBots(true));startMatch();
  assert(count()==(r==DM?6:r==DUO?4:10));lobby();assert(count()==1);
  practice=false;assert(setBots(false));startMatch();
  assert(!playing&&notice[0]);
  // Use peer IDs with gaps to check balancing, late joins, and replacement.
  admit(4,"GUEST");startMatch();step(20);
  assert(count()==2&&humans()==2&&!match.reason&&!botsOn());
  if(roundMode())assert(unit[0].team!=unit[4].team);
  lobby();assert(setLimit(3));assert(setBots(true));startMatch();
  assert(count()==(r==DM?3:r==DUO?4:10));
  if(r==PLANT)assert(unit[0].team!=unit[4].team);
  if(r==DUO)assert(unit[0].team==unit[4].team);
  if(r==DM){
   assert(peers[1].bot);admit(3,"NEW");assert(!peers[1].here&&humans()==3&&count()==3);
   removePeer(4);assert(peers[4].bot&&humans()==2&&count()==3);
   admit(4,"BACK");assert(!peers[4].bot&&humans()==3&&count()==3&&unit[4].kit.cash==1000);
  }
  lobby();assert(count()==humans());
 }
 localLobby();rule=FREE;assert(!botsOn()&&!setBots(true));
 startMatch();assert(count()==1&&!soloTraining());
 puts("Bot toggle, solo training, team balance and replacement passed");
}
void verify(){
 for(int n=0;n<2;n++){
  setup(PLANT,1,10);
  for(int j=0;j<10;j++){
   auto p=peers[j].actor.player.p;
   assert(ab(p.x)>=30&&ab(p.z)>=29&&p.x*p.z<0&&atSite(p)<0);
   if(j>1)damage(j,100,-1);
  }
  assert(site(n).x*site(n).z>0&&clearFeet(site(n)));
  match.wins[0]=n;
  match.carrier=0;peers[0].bot=true;unit[1].shield=90;
  for(int k=0;k<2000&&match.armed<0;k++)step(1);
  printf("Roof bot on site %d at %.1f %.1f armed=%d\n",n,pl.p.x,pl.p.z,match.armed);
  assert(match.armed==n);
 }

 for(int level=0;level<2;level++)for(int r=0;r<=3;r++){
  int n=r==DUO?4:NPLAY;
  setup(r,level,n);
  for(int i=0;i<n;i++){
   V p=peers[i].actor.player.p;
   assert(unit[i].hp==100&&clearFeet(p));
   assert(unit[i].kit.items==(r==FREE?255:starter)&&peers[i].actor.gun==SIDEARM);
   assert(unit[i].kit.cash==(r==FREE?8000:1000));
   for(int j=0;j<i;j++)if((p-peers[j].actor.player.p).len()<1.45f){
    printf("Spawn overlap level %d mode %d slots %d/%d\n",level,r,i,j);assert(false);
   }
  }
  writeState();assert(readState(msg));
  printf("Distinct spawns, map %d rule %d\n",level,r);
 }
 setup(PLANT,1,10);
 assert(!purchase(AUTO)&&unit[0].kit.cash==1000);
 tap['2']=true;step(1);assert(weapon==SIDEARM);
 wheel=-1;step(1);wheel=0;assert(weapon==KNIFE);
 tap['1']=true;step(1);assert(weapon==SIDEARM);
 for(int j=4;j<NPLAY;j++)damage(j,101,-1);
 assert(match.carrier==0&&sites()==2);
 place(0,site(0));held['F']=true;step(100);
 assert(match.progress>.34f&&match.armed<0);
 held['F']=false;step(2);assert(match.progress==0);
 damage(0,101,1);step(2);assert(dead()&&match.carrier==2&&spectator()&&watch==2);
 place(2,site(1));peers[2].command.heldBits=1<<15;step(260);
 assert(match.armed==1&&match.carrier<0&&match.remaining<30);
 damage(2,101,1);step(2);assert(match.reason==0);
 place(1,site(1));peers[1].command.heldBits=1<<15;step(405);
 assert(match.reason==DISARMED&&match.wins[1]==1);
 assert(unit[1].kit.cash==4500&&unit[2].kit.cash==2500&&unit[0].kit.cash==2200);
 step(408);assert(!match.reason&&unit[0].hp==100&&match.attacker==1&&match.wins[1]==1);
 assert(purchase(AUTO)&&unit[0].kit.cash==200);
 assert(purchase(AUTO)&&unit[0].kit.cash==200&&!purchase(RPG));
 peers[0].actor.save();skipBuy();
 place(1,site(0));peers[1].command.heldBits=1<<15;step(260);
 assert(match.armed==0);match.remaining=.03f;step(5);
 assert(match.reason==DETONATED&&match.wins[1]==2);
 step(410);assert(match.attacker==0&&unit[0].kit.owns(AUTO)&&weapon==AUTO);skipBuy();match.remaining=.02f;step(4);
 assert(match.finished&&match.reason==TIMEOUT&&match.wins[1]==3);
 step(610);assert(mode==LOBBY_SCREEN&&!playing);
 puts("Plant, cancellation, handoff, spectate, defuse, timer, detonation, role swap and match result passed");
 setup(DUO,1,2);assert(unit[0].team==unit[1].team&&unit[2].team==unit[3].team&&peers[2].bot&&count()==4);
 assert(sites()==1&&atSite(site(1))<0);
 damage(0,99,1);assert(unit[0].hp==100&&!unit[1].dealt[0].hp);damage(2,100,0);damage(3,120,1);step(1);
 assert(match.reason==ELIMINATION&&match.wins[0]==1);
 setup(DM,1,NPLAY);
 for(auto& u:unit)u.shield=0;
 place(0,{-30,DECK,4});place(1,{-30,DECK,-3});
 tap['4']=true;step(25);tap[1]=true;step(1);
 assert(weapon==KNIFE&&unit[1].hp==100);
 place(1,{-30,DECK,1});step(50);tap[1]=true;step(1);assert(unit[1].hp==45&&unit[0].dealt[1].hp==55);
 step(50);tap[1]=true;step(1);assert(unit[1].hp==0&&unit[0].kit.cash==1600&&unit[0].dealt[1].hp==100);
 step(260);assert(!unit[0].dealt[1].hp&&unit[1].kit.cash==1500&&unit[1].kit.items==starter);
 removePeer(1);admit(1,"NEW");
 assert(unit[1].kit.cash==1000&&unit[1].kit.items==starter&&unit[1].hp==100);
 puts("Starter, economy, purchase validation, knife, rewards and round carry passed");
 setup(DM,1,NPLAY);
 unit[0].kit.buy=5;unit[0].kit.earn(1000);assert(purchase(AUTO));skipBuy();peers[0].actor.save();
 for(auto& u:unit)u.shield=0;
 place(0,{-30,DECK,5},0,-.11f);place(1,{-30,DECK,-5});
 tap[1]=true;step(2);
 assert(unit[1].hp==75);
 step(12);peers[0].actor.player.pitch=0;tap[1]=true;step(2);assert(unit[1].hp==25);
 fill(-31,DECK,0,2,4,1,steel);step(15);tap[1]=true;step(2);assert(unit[1].hp==25&&score>=1);
 fill(-31,DECK,0,2,4,1,0);step(15);tap[1]=true;step(2);
 assert(!unit[1].hp&&unit[0].kills==1&&unit[1].losses==1);step(260);
 assert(unit[1].hp==100&&unit[1].shield>0);damage(0,100,1);step(260);assert(weapon==SIDEARM&&unit[0].kit.items==starter&&unit[0].kit.cash==1100);
 damage(0,100,1);assert(unit[0].hp==100);step(680);
 unit[0].kills=14;damage(1,100,0);step(1);
 assert(match.finished&&match.winner==0&&match.reason==FRAG_LIMIT);
 puts("Wingman, buddy team, friendly fire, body and head hits, occlusion, respawn and 15 points passed");
 setup(FREE,1,1);
 place(0,{48,DECK,0});step(105);assert(!dead());step(265);
 assert(unit[0].hp==100&&pl.p.y>=DECK);
 assert(!unit[0].kit.buy);step(501);explode(pl.p+up,9,0);assert(!dead());assert(get(0,DECK-1,0));
 puts("Fall and explosion damage passed");
}
void limbTest(){
 setup(DM,1,2);unit[0].shield=unit[1].shield=0;
 place(0,{-30,DECK,6});place(1,{-30,DECK,-6});activeSlot=0;weapon=SIDEARM;
 V from=playerEye(),d=(peers[1].actor.player.p+up*.7f-from).unit();
 Ray hit={25};intercept(hit,from,d,0);assert(hit.enemy==1&&hit.zone==2);
 directHit(hit,d);assert(unit[1].hp==77&&unit[1].limp>0);
 d=front(0);hit={25};intercept(hit,from,d,0);assert(hit.head);
 directHit(hit,d);assert(!unit[1].hp&&bodies[1].started);
 step(90);assert(bodies[1].p[2].y<DECK+2);
 step(185);assert(unit[1].hp==100&&!bodies[1].started);
 puts("Player leg hit, limp, head hit, ragdoll and respawn passed");
}
void playBots(){
 for(int level=1;level>=0;level--)for(int r=1;r<=3;r++){
  setup(r,level,1);
  printf("AI map=%d rule=%d\n",level,r);
  int maxKills=0;
  for(int i=1;i<=3600&&playing;i++){
   step(1);
   if(i%600==0){
    int total=0;
    for(int j=0;j<count();j++){
     auto p=peers[j].actor.player.p;total+=unit[j].kills;
     printf(" %d:(%.1f,%.1f) [%d]",j,p.x,p.z,unit[j].hp);
    }
    printf(" K%d armed=%d result=%d\n",total,match.armed,match.reason);
    if(total>maxKills)maxKills=total;
   }
  }
  if(r==DM)assert(maxKills>0);
 }
}
int main(int argc,char** argv){
 setbuf(stdout,nullptr);
 if(argc==1){verifyEquipment();verifyTeams();verifyBots();verify();limbTest();}
 playBots();
 stop();
}
