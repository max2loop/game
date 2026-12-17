#include "ui.h"
#include <cassert>
#include <chrono>
void capture(bool b){locked=b;}
void fullscreen(){full=!full;}
void fatal(const char*t){fprintf(stderr,"ERROR %s\n",t);exit(1);}
namespace net=Net;
U terrainHash(){
 U h=2166136261u;
 for(auto cell:cells)h=(h^cell)*16777619u;
 return h;
}
void frameNet(){
 net::poll(.01f);
 if(net::playing)net::tick(.01f);
 net::flush();memset(tap,0,256);usleep(9500);
}
int main(int argc,char** argv){
 setbuf(stdout,nullptr);reset(false);mode=ROOMS;
 if(argc<2)return 2;
 bool isHost=!strcmp(argv[1],"host");
 int goal=argc>3?atoi(argv[3]):2;
 net::copyStr(net::nickname,isHost?"HOST":"GUEST",12);
 if(isHost){
  assert(net::create(0x7f000001u,argc>2&&atoi(argv[2])));
  for(int j=0;j<800&&net::waiting;j++)frameNet();
  assert(net::session&&!net::waiting);
  printf("ROOM %s\n",net::invite);
 }else{
  assert(net::join(argv[1]));
  for(int j=0;j<800&&net::waiting;j++)frameNet();
  if(!net::session){printf("REJECT %s\n",net::notice);return 3;}
 }
 bool clicked=false,drove=false,fired=false,joined=false,late=argc>2&&!strcmp(argv[2],"late");
 int started=0,top=0;float maxDistance=0;int finalScore=0,applied=0;U digest=0;bool crouched=false,exited=false;
 for(int n=0;n<1150;n++){
  frameNet();
  if(net::count()>top)top=net::count();
  if(!net::session){printf("END %s\n",net::notice);break;}
  if(isHost&&!clicked&&net::count()>=goal){net::startMatch();clicked=true;}
  if(net::playing){
   started++;
   if(!joined){printf("START %d slot %d\n",net::count(),net::me);joined=true;}
   if(isHost){
    if(started==7){pl.yaw=.59;pl.pitch=.21;weapon=2;net::peers[0].actor.save();tap[1]=true;}
    if(started==120)printf("LATE %d\n",score);
    if(started==360){printf("WORLD %d %d %d %d %08x\n",score,net::deletedCount,top,net::peers[1].actor.rounds[1],terrainHash());net::lobby();}
   }else if(!late&&net::me==1){
    if(started==35){held['S']=true;held['D']=true;}
    if(started==68){held['S']=held['D']=false;held[1]=true;}
    if(started==103)held[1]=false;
    if(started==119)tap['E']=true;
    if(started==154&&driving>=0)tap['E']=true;
    if(started==180)held['C']=true;
    if(started==236)held['C']=false;
    if(drove&&driving<0)exited=true;
    if(pl.crouch>.85f)crouched=true;
    maxDistance=mx(maxDistance,ab(pl.p.z-13));
    fired|=ammo[1]<30;drove|=driving>=0;
   }
   if(!isHost&&net::gotState){if(net::deletedCount!=applied)digest=terrainHash();finalScore=score;applied=net::deletedCount;}
  }else if(joined){
   if(!isHost){
    printf("CLIENT %d %d %d %.2f shot %d car %d crouch %d %08x\n",finalScore,applied,top,maxDistance,fired,drove,crouched,digest);
    if(net::me==1&&!late)assert(fired&&maxDistance>1&&drove&&exited&&crouched);
    assert(finalScore>100&&finalScore==applied);
   }
   if(isHost)for(int j=0;j<20;j++)frameNet();
   net::stop();puts("PASS");return 0;
  }
 }
 fprintf(stderr,"unexpected stop me=%d top=%d started=%d score=%d\n",net::me,top,started,score);return 1;
}
