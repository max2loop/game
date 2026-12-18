#include "ui.h"
#include <cassert>
void capture(bool f){locked=f;}
void fullscreen(){}
void fatal(const char* x){fprintf(stderr,"%s\n",x);exit(1);}
using namespace Net;
void poseAt(int i,V p,float yaw=0,float pitch=0){
 auto& a=peers[i].actor;a.player={p,{},yaw,pitch,0,true};
 if(i==0)a.use();
}
int main(int argc,char** argv){
 setbuf(stdout,nullptr);reset(false);mode=ROOMS;assert(argc==3);
 bool host=!strcmp(argv[1],"host");
 if(host)assert(create(0x7f000001u,atoi(argv[2])!=0));else assert(join(argv[1]));
 for(int j=0;j<800&&waiting;j++){Net::poll(.01f);flush();usleep(2000);}
 assert(session&&!waiting);
 if(host){
  rule=DM;mapId=1;
  assert(!botsOn()&&setLimit(3)&&setBots(true));startMatch();
  assert(count()==3&&humans()==1);
  printf("ROOM %s\n",invite);
 }
 int phase=0,frames=0;
 bool smokeSeen=false,thrown=false,takeover=false,duel=false,smallPlant=false;
 bool bought=false,wing=false,armed=false,disarmed=false,swapped=false,hp=false,down=false,regen=false;
 for(int k=0;k<4400;k++){
  if(!session)break;
  int oldRule=rule;
  Net::poll(.01f);
  if(!session){fprintf(stderr,"Closed host=%d k=%d phase=%d rule=%d notice=%s\n",host,k,phase,oldRule,notice);break;}
  if(host&&phase==0&&humans()==2&&frames>75){
   lobby();changeRule(DUO);assert(setBots(false));assert(pickTeam(0,2));phase=7;
  }
  if(!host&&!playing&&rule==DUO&&!botsOn()&&peers[0].choice==2&&!peers[me].choice){
   assert(!pickTeam(0,1));assert(pickTeam(me,1));
  }
  if(host&&phase==7&&peers[1].choice==1){
   startMatch();phase=5;frames=0;
  }
  if(host&&phase==5&&frames>60){
   lobby();changeRule(PLANT);assert(!botsOn());startMatch();phase=6;frames=0;
  }
  if(host&&phase==6&&frames>60){
   lobby();rule=DUO;assert(setBots(true));startMatch();phase=1;frames=0;
  }
  if(playing){
   if(host&&phase==1&&frames>60){
    lobby();rule=PLANT;mapId=1;assert(setLimit(3));startMatch();phase=2;frames=0;
    assert(count()==10&&humans()==2);
    // Keep the objective check deterministic while the two clients operate the site.
    for(int j=2;j<NPLAY;j++){unit[j].kit.buy=0;damage(j,100,-1);}
    poseAt(0,site(1));poseAt(1,site(1)+east*3);
   }
   if(host&&phase==2&&swapped&&frames>1680){
    lobby();rule=DM;mapId=1;assert(setBots(false));startMatch();phase=3;frames=0;
    poseAt(1,{-30,DECK,6},0,-.11f);poseAt(0,{-30,DECK,-6});
   }
   held['F']=rule==PLANT&&(host?match.armed<0:match.armed>=0);
   if(rule==PLANT&&swapped&&!host&&!bought)toSend.order=AUTO+1;
   if(rule==DM&&!botsOn()&&!host&&gotState){
    if(gameTime<1&&!unit[me].kit.owns(SMOKE))toSend.order=SMOKE+1;
    if(gameTime>5.25f&&!thrown){tap['8']=tap[1]=true;thrown=true;}
   }
   for(auto& g:grenades)if(g.life>0&&g.type==SMOKE)smokeSeen=true;
   held[1]=false;
   if(rule==DM&&!host&&gameTime>6.9f&&gameTime<8.5f&&frames%28==0)tap[1]=true;
   tick(.01f);frames++;
   if(gotState){
    if(rule==DM&&botsOn()&&humans()==2){
     assert(count()==3&&!peers[1].bot&&peers[2].bot&&unit[1].kit.cash==1000);
     takeover=true;
    }
    if(roundMode()&&!botsOn()){
     assert(humans()==2&&count()==2&&unit[0].team!=unit[1].team&&!match.reason);
     if(rule==DUO){assert(unit[0].team==1&&unit[1].team==0);duel=true;}else smallPlant=true;
    }
    if(rule==DUO&&rooftop&&count()==4&&unit[0].team==unit[1].team&&peers[2].bot&&peers[3].bot)wing=true;
    if(rule==PLANT&&match.armed==1){
     int a=0,b=0;for(int j=0;j<NPLAY;j++)if(peers[j].here)(unit[j].team?b:a)++;
     assert(a==5&&b==5&&cap()==3);armed=true;
    }
    if(rule==PLANT&&unit[1].kit.cash==1300&&peers[1].actor.gun==AUTO)bought=true;
    if(rule==PLANT&&match.reason==DISARMED&&match.wins[1]==1)disarmed=true;
    if(rule==PLANT&&match.attacker==1&&match.wins[1]==1&&!match.reason)swapped=true;
    if(rule==DM&&unit[0].hp<100&&unit[0].hp>0)hp=true;
    if(rule==DM&&!unit[0].hp&&unit[1].kills==1&&unit[1].dealt[0].hp==100)down=true;
    if(rule==DM&&down&&unit[0].hp==100&&unit[0].losses==1)regen=true;
   }
   if(host&&phase==3&&frames>1140){phase=4;lobby();frames=0;}
  }else if(phase==4||(!host&&regen)){
   printf("wing %d armed %d defuse %d swap %d damage %d out %d respawn %d\n",wing,armed,disarmed,swapped,hp,down,regen);
   assert(smokeSeen&&takeover&&duel&&smallPlant&&bought&&wing&&armed&&disarmed&&swapped&&hp&&down&&regen);
   puts("Timed buy, guest smoke throw, bot replacement, 1v1 without bots and re-enabling bots passed");
   if(host)usleep(150000);
   stop();puts("PASS");return 0;
  }
  flush();memset(tap,0,256);usleep(9800);
 }
 fprintf(stderr,"Timeout %d %d %d %d %d %d %d\n",wing,armed,disarmed,swapped,hp,down,regen);
 return 1;
}
