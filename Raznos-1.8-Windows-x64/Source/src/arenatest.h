#include "ui.h"
#include <cassert>
void snap(const char* name){stepFrame(.016f);save(name);}
void press(float x,float y){mxUI=x;myUI=y;tap[1]=true;stepFrame(.016f);mxUI=myUI=0;}
int main(){
 initEGL();startRender();initUI();reset(false);
 press(235,390);assert(Net::practice);
 stepFrame(.01f);press(301,372);assert(Net::rule==Net::PLANT&&rooftop);
 snap("build/quick.ppm");press(205,688);assert(!Net::botsOn());
 snap("build/quicksolo.ppm");press(477,763);assert(mode==PLAY&&Net::count()==1&&Net::soloTraining());
 for(int j=0;j<90;j++)Net::tick(.01f);
 assert(!Net::match.reason);Net::lobby();assert(!Net::botsOn());
 press(221,680);assert(Net::botsOn());press(477,763);assert(mode==PLAY&&Net::count()==10);
 for(int j=0;j<90;j++)Net::tick(.01f);
 Net::damage(1,39,0);snap("build/arena.ppm");
 assert(weapon==SIDEARM);
 tap['B']=true;snap("build/shop.ppm");assert(shopping&&!locked);
 press(1000,357);assert(Shop::denied>0&&shopping&&Shop::local().cash==1000);
 tap['4']=true;stepFrame(.016f);assert(weapon==KNIFE&&!shopping&&locked);
 for(int j=0;j<40;j++)Net::tick(.01f);
 snap("build/knife.ppm");
 tap['B']=true;stepFrame(.016f);
 tap[27]=true;stepFrame(.016f);assert(!shopping&&mode==PLAY);
 Shop::local().earn(3000);tap['B']=true;stepFrame(.016f);
 press(1000,357);assert(weapon==AUTO&&!shopping&&locked&&Shop::local().cash==2000);
 assert(ammo[1]==mags[1]);
 tap['B']=true;stepFrame(.016f);
 for(int j=0;j<4;j++)press(470+216*j,670);
 assert(Shop::local().items==251&&Shop::local().cash==700&&shopping);
 for(int j=0;j<85;j++)stepFrame(.05f);
 assert(!shopping&&locked&&Shop::local().buy==0);
 tap['B']=true;stepFrame(.01f);assert(!shopping);
 tap['8']=true;stepFrame(.016f);assert(!Shop::local().owns(SMOKE));
 held[9]=true;snap("build/tab.ppm");held[9]=false;
 auto& a=Net::peers[0].actor;
 a.player.p=Net::site(0);a.player.yaw=1.09;a.player.pitch=.12f;
 held['F']=true;
 for(int j=0;j<126;j++)Net::tick(.01f);
 snap("build/plant.ppm");
 for(int j=0;j<130;j++)Net::tick(.01f);
 held['F']=false;
 snap("build/armed.ppm");
 Net::finishRound(0,Net::DETONATED);
 snap("build/round.ppm");
 Net::lobby();press(310,434);assert(Net::rule==Net::DUO);press(341,251);
 assert(rooftop);press(456,760);assert(Net::count()==4);
 for(int i=0;i<501;i++)Net::tick(.01f);
 Net::damage(0,100,1);snap("build/spec.ppm");
 Net::lobby();press(310,519);assert(Net::rule==Net::DM);press(452,762);
 for(int j=0;j<Net::NPLAY;j++)if(Net::peers[j].here){auto p=Net::peers[j].actor.player.p;printf("spawn %d %.1f %.1f %.1f\n",j,p.x,p.y,p.z);}
 for(int j=0;j<175;j++)Net::tick(.01f);
 snap("build/dm.ppm");
 Net::cancel();Net::openMenu();Net::create(0x7f000001,false);
 press(687,322);press(878,442);assert(!Net::botsOn());press(995,731);
 assert(mode==LOBBY_SCREEN&&!Net::playing&&Net::notice[0]);
 press(878,442);assert(Net::botsOn());Net::admit(1,"HARBOUR");
 press(881,339);press(983,386);assert(Net::rule==Net::DUO&&Net::mapId==1);
 press(1091,492);assert(Net::peers[0].choice==2&&Net::unit[0].team==1);
 press(567,492);assert(Net::peers[0].choice==1&&Net::unit[0].team==0);
 press(795,492);assert(!Net::peers[0].choice);
 snap("build/duo.ppm");
 press(885,442);assert(!Net::botsOn()&&Net::unit[0].team!=Net::unit[1].team);
 snap("build/duooff.ppm");press(991,729);
 assert(Net::playing&&Net::count()==2&&!Net::match.reason);
 Net::lobby();assert(!Net::botsOn());press(886,448);assert(Net::botsOn());
 press(687,322);assert(Net::rule==Net::PLANT&&Net::cap()==10);
 press(604,445);assert(Net::cap()==9);press(721,445);assert(Net::cap()==10);
 for(int i=2;i<10;i++)Net::admit(i,"");
 press(1100,496);assert(Net::peers[0].choice==2);
 snap("build/lobby10.ppm");
 press(604,445);assert(Net::cap()==10&&Net::notice[0]);Net::cancel();
 press(238,546);assert(mode==PLAY&&!Net::playing);
 tap['B']=true;stepFrame(.016f);assert(shopping);
 tap['3']=true;stepFrame(.016f);assert(weapon==RPG&&soloKit.cash==4200&&!shopping);
}
