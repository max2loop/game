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
 if(host)printf("ROOM %s\n",invite);
 int phase=0,frames=0;
 bool wing=false,armed=false,disarmed=false,swapped=false,hp=false,down=false,regen=false;
 for(int k=0;k<2900;k++){
  if(!session)break;
  int oldRule=rule;
  Net::poll(.01f);
  if(!session){fprintf(stderr,"Closed host=%d k=%d phase=%d rule=%d notice=%s\n",host,k,phase,oldRule,notice);break;}
  if(host&&phase==0&&humans()==2){
   rule=DUO;mapId=1;startMatch();phase=1;frames=0;
  }
  if(playing){
   if(host&&phase==1&&frames>60){
    lobby();rule=PLANT;mapId=1;startMatch();phase=2;frames=0;
    poseAt(0,site(1));poseAt(1,site(1)+east*3);
   }
   if(host&&phase==2&&swapped&&frames>1180){
    lobby();rule=DM;mapId=1;startMatch();phase=3;frames=0;
    poseAt(1,{-30,DECK,6},0,-.11f);poseAt(0,{-30,DECK,-6});
   }
   held['F']=rule==PLANT&&(host?match.armed<0:match.armed>=0);
   held[1]=rule==DM&&!host&&gameTime>1.8f&&gameTime<3.45f;
   tick(.01f);frames++;
   if(gotState){
    if(rule==DUO&&rooftop&&count()==4&&unit[0].team==unit[1].team&&peers[2].bot&&peers[3].bot)wing=true;
    if(rule==PLANT&&match.armed==1)armed=true;
    if(rule==PLANT&&match.reason==DISARMED&&match.wins[1]==1)disarmed=true;
    if(rule==PLANT&&match.attacker==1&&match.wins[1]==1&&!match.reason)swapped=true;
    if(rule==DM&&unit[0].hp<100&&unit[0].hp>0)hp=true;
    if(rule==DM&&!unit[0].hp&&unit[1].kills==1)down=true;
    if(rule==DM&&down&&unit[0].hp==100&&unit[0].losses==1)regen=true;
   }
   if(host&&phase==3&&frames>640){phase=4;lobby();frames=0;}
  }else if(phase==4||(!host&&regen)){
   printf("wing %d armed %d defuse %d swap %d damage %d out %d respawn %d\n",wing,armed,disarmed,swapped,hp,down,regen);
   assert(wing&&armed&&disarmed&&swapped&&hp&&down&&regen);
   if(host)usleep(150000);
   stop();puts("PASS");return 0;
  }
  flush();memset(tap,0,256);usleep(9800);
 }
 fprintf(stderr,"Timeout %d %d %d %d %d %d %d\n",wing,armed,disarmed,swapped,hp,down,regen);
 return 1;
}
